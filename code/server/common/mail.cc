#include "mail.hpp"
#include "logger.hpp"

#include <curl/curl.h>
#include <cstdlib>
#include <memory>

namespace {

    // RAII：管理 libcurl 全局环境
    // 整个进程只初始化一次，而不是每个 MailClient 都初始化一次。
    class CurlGlobalGuard {
    public:
        CurlGlobalGuard()
            : _ret(curl_global_init(CURL_GLOBAL_DEFAULT)) {}

        ~CurlGlobalGuard() {
            if (_ret == CURLE_OK) {
                curl_global_cleanup();
            }
        }

        CurlGlobalGuard(const CurlGlobalGuard&) = delete;
        CurlGlobalGuard& operator=(const CurlGlobalGuard&) = delete;

        CURLcode result() const {
            return _ret;
        }

    private:
        CURLcode _ret;
    };

    // C++11 起，局部静态对象的初始化是线程安全的。
    CurlGlobalGuard& get_curl_global_guard() {
        static CurlGlobalGuard guard;
        return guard;
    }

    // RAII：管理一次邮件发送使用的 CURL 操作句柄
    using CurlHandle = std::unique_ptr<
        CURL,
        decltype(&curl_easy_cleanup)
    >;

    // RAII：管理 SMTP 收件人链表
    using CurlRecipientList = std::unique_ptr<
        curl_slist,
        decltype(&curl_slist_free_all)
    >;

} // namespace


namespace bite_im {

    // 构造 MailClient
    MailClient::MailClient(const mail_settings& settings)
        : _settings(settings) {

        auto ret = get_curl_global_guard().result();

        if (ret != CURLE_OK) {
            LOG_ERROR(
                "初始化CURL全局配置失败: {}",
                curl_easy_strerror(ret)
            );
            std::abort();
        }
    }

    // 不负责清理 libcurl 全局环境。
    // 全局环境由 CurlGlobalGuard 在进程退出时清理。
    MailClient::~MailClient() = default;


    // 发送邮件
    bool MailClient::send(
        const std::string& to,
        const std::string& code
    ) {
        // 1. 构造邮件正文
        // 先创建正文，使它的生命周期长于 CURL 操作句柄。
        auto body = codeBody(to, code);

        // 2. 构造收件人链表，并使用 RAII 管理
        CurlRecipientList recipients(
            curl_slist_append(nullptr, to.c_str()),
            &curl_slist_free_all
        );

        if (!recipients) {
            LOG_ERROR("构造CURL收件人列表失败!");
            return false;
        }

        // 3. 创建 CURL 操作句柄，并使用 RAII 管理
        CurlHandle curl(
            curl_easy_init(),
            &curl_easy_cleanup
        );

        if (!curl) {
            LOG_ERROR("构造CURL操作句柄失败!");
            return false;
        }

        CURLcode ret;

        // 4. 设置连接超时
        ret = curl_easy_setopt(
            curl.get(),
            CURLOPT_CONNECTTIMEOUT,
            15L
        );

        if (ret != CURLE_OK) {
            LOG_ERROR(
                "设置CURL的CURLOPT_CONNECTTIMEOUT参数失败: {}",
                curl_easy_strerror(ret)
            );
            return false;
        }

        // 5. 设置总超时时间
        ret = curl_easy_setopt(
            curl.get(),
            CURLOPT_TIMEOUT,
            30L
        );

        if (ret != CURLE_OK) {
            LOG_ERROR(
                "设置CURL的CURLOPT_TIMEOUT参数失败: {}",
                curl_easy_strerror(ret)
            );
            return false;
        }

        // 6. 设置 SMTP 服务器地址
        ret = curl_easy_setopt(
            curl.get(),
            CURLOPT_URL,
            _settings.url.c_str()
        );

        if (ret != CURLE_OK) {
            LOG_ERROR(
                "设置CURL的CURLOPT_URL参数失败: {}",
                curl_easy_strerror(ret)
            );
            return false;
        }

        // 7. 设置 SMTP 用户名
        ret = curl_easy_setopt(
            curl.get(),
            CURLOPT_USERNAME,
            _settings.username.c_str()
        );

        if (ret != CURLE_OK) {
            LOG_ERROR(
                "设置CURL的CURLOPT_USERNAME参数失败: {}",
                curl_easy_strerror(ret)
            );
            return false;
        }

        // 8. 设置 SMTP 授权码
        ret = curl_easy_setopt(
            curl.get(),
            CURLOPT_PASSWORD,
            _settings.password.c_str()
        );

        if (ret != CURLE_OK) {
            LOG_ERROR(
                "设置CURL的CURLOPT_PASSWORD参数失败: {}",
                curl_easy_strerror(ret)
            );
            return false;
        }

        // 9. 设置发件人
        ret = curl_easy_setopt(
            curl.get(),
            CURLOPT_MAIL_FROM,
            _settings.from.c_str()
        );

        if (ret != CURLE_OK) {
            LOG_ERROR(
                "设置CURL的CURLOPT_MAIL_FROM参数失败: {}",
                curl_easy_strerror(ret)
            );
            return false;
        }

        // 10. 设置收件人列表
        ret = curl_easy_setopt(
            curl.get(),
            CURLOPT_MAIL_RCPT,
            recipients.get()
        );

        if (ret != CURLE_OK) {
            LOG_ERROR(
                "设置CURL的CURLOPT_MAIL_RCPT参数失败: {}",
                curl_easy_strerror(ret)
            );
            return false;
        }

        // 11. 设置邮件正文数据
        ret = curl_easy_setopt(
            curl.get(),
            CURLOPT_READDATA,
            static_cast<void*>(&body)
        );

        if (ret != CURLE_OK) {
            LOG_ERROR(
                "设置CURL的CURLOPT_READDATA参数失败: {}",
                curl_easy_strerror(ret)
            );
            return false;
        }

        // 12. 设置正文读取回调
        ret = curl_easy_setopt(
            curl.get(),
            CURLOPT_READFUNCTION,
            &MailClient::callback
        );

        if (ret != CURLE_OK) {
            LOG_ERROR(
                "设置CURL的CURLOPT_READFUNCTION参数失败: {}",
                curl_easy_strerror(ret)
            );
            return false;
        }

        // 13. 启用上传模式
        ret = curl_easy_setopt(
            curl.get(),
            CURLOPT_UPLOAD,
            1L
        );

        if (ret != CURLE_OK) {
            LOG_ERROR(
                "设置CURL的CURLOPT_UPLOAD参数失败: {}",
                curl_easy_strerror(ret)
            );
            return false;
        }
        
        ret = curl_easy_setopt(
            curl.get(),
            CURLOPT_LOGIN_OPTIONS,
            "AUTH=LOGIN"
        );

        // 14. 执行 SMTP 请求
        //curl_easy_setopt(curl.get(), CURLOPT_VERBOSE, 1L);
        ret = curl_easy_perform(curl.get());

        if (ret != CURLE_OK) {
            LOG_ERROR(
                "请求邮件服务器失败: {}",
                curl_easy_strerror(ret)
            );
            return false;
        }

        // 不记录验证码，防止敏感信息进入日志。
        LOG_DEBUG("发送邮件成功: {}", to);

        // 不需要手动清理资源。
        // 函数退出时由 RAII 自动释放。
        return true;
    }


    // 构造邮件正文
    std::stringstream MailClient::codeBody(
        const std::string& to,
        const std::string& code
    ) {
        // 保留原来的函数参数和邮件正文格式。
        (void)to;

        std::stringstream ss;
        //LOG_DEBUG("验证码发送的是{}" , code);
        ss << "Subject: " << _title << "\r\n";
        ss << "Content-Type: text/html\r\n";
        ss << "\r\n";

        ss << "<html><body>"
           << "<p>你的验证码: <b>" << code << "</b></p>"
           << "<p>验证码将在5分钟后失效.</p>"
           << "</body></html>\r\n";

        return ss;
    }


    // libcurl 正文读取回调
    std::size_t MailClient::callback(
        char* buffer,
        std::size_t size,
        std::size_t nitems,
        void* userdata
    ) {
        auto* ss = static_cast<std::stringstream*>(userdata);

        if (ss == nullptr) {
            return CURL_READFUNC_ABORT;
        }

        ss->read(
            buffer,
            static_cast<std::streamsize>(size * nitems)
        );

        return static_cast<std::size_t>(ss->gcount());
    }

} // namespace bite_im