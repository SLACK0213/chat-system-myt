// #include <curl/curl.h>
// #include <iostream>
// #include <sstream>

// size_t callback(char *buffer, size_t size, size_t nitems, void *userdata){
//     std::stringstream *ss = (std::stringstream*)userdata;
//     ss->read(buffer, size * nitems);
//     return ss->gcount();
// }

// int main()
// {
//     const std::string username = "13384989135@163.com";
//     const std::string password = "QDgpv3BrSF9hkfhV";
//     const std::string url = "smtps://smtp.163.com:465";
//     const std::string from = "13384989135@163.com";
//     const std::string to = "3552346378@qq.com";
//     // 1. 初始化全局配置
//     auto ret = curl_global_init(CURL_GLOBAL_DEFAULT);
//     if (ret != CURLE_OK) {
//         std::cout << "curl_global_init failed: " << curl_easy_strerror(ret) << std::endl;
//         return -1;
//     }
//     // 2. 构造操作句柄
//     auto curl = curl_easy_init();
//     if (curl == nullptr) {
//         std::cout << "curl_easy_init failed" << std::endl;
//         return -1;
//     }
//     // 3. 设置请求参数：url，username，password，body, from, to
//     ret = curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
//     if (ret != CURLE_OK) {
//         std::cout << "curl_easy_setopt CURLOPT_URL failed: " << curl_easy_strerror(ret) << std::endl;
//         return -1;
//     }
//     ret = curl_easy_setopt(curl, CURLOPT_USERNAME, username.c_str());
//     if (ret != CURLE_OK) {
//         std::cout << "curl_easy_setopt CURLOPT_USERNAME failed: " << curl_easy_strerror(ret) << std::endl;
//         return -1;
//     }
//     ret = curl_easy_setopt(curl, CURLOPT_PASSWORD, password.c_str());
//     if (ret != CURLE_OK) {
//         std::cout << "curl_easy_setopt CURLOPT_PASSWORD failed: " << curl_easy_strerror(ret) << std::endl;
//         return -1;
//     }
//     ret = curl_easy_setopt(curl, CURLOPT_MAIL_FROM, from.c_str());
//     if (ret != CURLE_OK) {
//         std::cout << "curl_easy_setopt CURLOPT_MAIL_FROM failed: " << curl_easy_strerror(ret) << std::endl;
//         return -1;
//     }
//     struct curl_slist *cs = nullptr;
//     cs = curl_slist_append(cs, to.c_str());
//     ret = curl_easy_setopt(curl, CURLOPT_MAIL_RCPT, cs);
//     if (ret != CURLE_OK) {
//         std::cout << "curl_easy_setopt CURLOPT_MAIL_RCPT failed: " << curl_easy_strerror(ret) << std::endl;
//         return -1;
//     }
//     std::stringstream ss;
//     // ss << "From: " << from << "\r\n";
//     // ss << "To: " << to << "\r\n"; //如果有多个收件人，则收件人之间以,间隔
//     ss << "Subject: 验证码\r\n";
//     ss << "Content-Type: text/html\r\n";
//     ss << "\r\n";
//     ss << "<html><body><p>你的验证码: <b>5678</b></p><p>验证码将在5分钟后失效.</p></body></html>\r\n";
//     ret = curl_easy_setopt(curl, CURLOPT_READDATA, (void*)&ss);
//     if (ret != CURLE_OK) {
//         std::cout << "curl_easy_setopt CURLOPT_READDATA failed: " << curl_easy_strerror(ret) << std::endl;
//         return -1;
//     }
//     ret = curl_easy_setopt(curl, CURLOPT_READFUNCTION, callback);
//     if (ret != CURLE_OK) {
//         std::cout << "curl_easy_setopt CURLOPT_READFUNCTION failed: " << curl_easy_strerror(ret) << std::endl;
//         return -1;
//     }
//     ret = curl_easy_setopt(curl, CURLOPT_UPLOAD, 1L);
//     if (ret != CURLE_OK) {
//         std::cout << "curl_easy_setopt CURLOPT_UPLOAD failed: " << curl_easy_strerror(ret) << std::endl;
//         return -1;
//     }
//     // 4. 执行请求
//     ret = curl_easy_perform(curl);
//     if (ret!= CURLE_OK) {
//         std::cout << "curl_easy_perform failed: " << curl_easy_strerror(ret) << std::endl;
//         return -1;
//     }
//     // 5. 清理资源
//     curl_slist_free_all(cs);
//     curl_easy_cleanup(curl);
//     curl_global_cleanup();
//     return 0;
// }


// smtp_test.cpp
// #include <curl/curl.h>

// #include <algorithm>
// #include <cstdlib>
// #include <cstring>
// #include <iostream>
// #include <limits>
// #include <memory>
// #include <string>

// // ==================== CURL 全局环境管理 ====================

// class CurlGlobal {
// public:
//     CurlGlobal()
//         : result_(curl_global_init(CURL_GLOBAL_DEFAULT)) {}

//     ~CurlGlobal() {
//         if (result_ == CURLE_OK) {
//             curl_global_cleanup();
//         }
//     }

//     CURLcode result() const {
//         return result_;
//     }

//     CurlGlobal(const CurlGlobal&) = delete;
//     CurlGlobal& operator=(const CurlGlobal&) = delete;

// private:
//     CURLcode result_;
// };

// // ==================== CURL 句柄自动释放 ====================

// using CurlPtr =
//     std::unique_ptr<CURL, decltype(&curl_easy_cleanup)>;

// struct CurlSlistDeleter {
//     void operator()(curl_slist* p) const {
//         curl_slist_free_all(p);
//     }
// };

// using CurlSlistPtr =
//     std::unique_ptr<curl_slist, CurlSlistDeleter>;

// // ==================== 邮件正文及读取位置 ====================

// struct UploadData {
//     std::string content;
//     std::size_t offset = 0;
// };

// // libcurl 从这个回调函数中读取邮件正文
// static std::size_t read_callback(
//     char* buffer,
//     std::size_t size,
//     std::size_t nmemb,
//     void* userdata
// ) {
//     auto* upload = static_cast<UploadData*>(userdata);

//     if (upload == nullptr) {
//         return CURL_READFUNC_ABORT;
//     }

//     if (size == 0 || nmemb == 0) {
//         return 0;
//     }

//     // 防止 size * nmemb 发生整数溢出
//     if (nmemb > std::numeric_limits<std::size_t>::max() / size) {
//         return CURL_READFUNC_ABORT;
//     }

//     const std::size_t capacity = size * nmemb;
//     const std::size_t remaining =
//         upload->content.size() - upload->offset;

//     const std::size_t bytes_to_copy =
//         std::min(capacity, remaining);

//     if (bytes_to_copy > 0) {
//         std::memcpy(
//             buffer,
//             upload->content.data() + upload->offset,
//             bytes_to_copy
//         );

//         upload->offset += bytes_to_copy;
//     }

//     return bytes_to_copy;
// }

// // ==================== 读取环境变量 ====================


// // ==================== 主程序 ====================

// int main() {
//     // 1. 从环境变量读取账号信息，避免把授权码写进源码
//     const std::string username = "13384989135@163.com";
//     const std::string password = "QDgpv3BrSF9hkfhV";//Vhfk;
//     const std::string to = "3552346378@qq.com";

//     // 发件人默认使用 SMTP 登录邮箱
//     const std::string env_from = "13384989135@163.com";
//     const std::string from =
//         env_from.empty() ? username : env_from;

//     // 163 邮箱：465 端口采用隐式 TLS
//     const std::string url = "smtps://smtp.163.com:465";

//     if (username.empty() || password.empty() || to.empty()) {
//         std::cerr
//             << "缺少环境变量，请设置：\n"
//             << "SMTP_USERNAME\n"
//             << "SMTP_PASSWORD\n"
//             << "SMTP_TO\n"
//             << "SMTP_FROM（可选，默认等于 SMTP_USERNAME）\n";
//         return 1;
//     }

//     std::cout << "SMTP 用户名: " << username << '\n';
//     std::cout << "SMTP 服务器: " << url << '\n';
//     std::cout << "收件人: " << to << '\n';
//     std::cout << "开始测试邮件发送...\n";

//     // 2. 初始化 libcurl 全局环境
//     CurlGlobal global;

//     if (global.result() != CURLE_OK) {
//         std::cerr << "curl_global_init 失败: "
//                   << curl_easy_strerror(global.result()) << '\n';
//         return 1;
//     }

//     // 3. 创建 CURL 句柄
//     CurlPtr curl(curl_easy_init(), &curl_easy_cleanup);

//     if (!curl) {
//         std::cerr << "curl_easy_init 失败\n";
//         return 1;
//     }

//     char error_buffer[CURL_ERROR_SIZE] = {};

//     // 4. 配置邮件正文
//     UploadData upload;

//     upload.content =
//         "From: " + from + "\r\n"
//         "To: " + to + "\r\n"
//         "Subject: SMTP test from libcurl\r\n"
//         "MIME-Version: 1.0\r\n"
//         "Content-Type: text/plain; charset=UTF-8\r\n"
//         "\r\n"
//         "Hello! This is a test email sent by libcurl.\r\n";

//     // 5. 设置 SMTP 参数
//     // 任意设置失败都会直接返回，智能指针自动释放已创建的资源

// #define SETOPT(option, value)                                      \
//     do {                                                           \
//         CURLcode option_result =                                   \
//             curl_easy_setopt(curl.get(), option, value);           \
//         if (option_result != CURLE_OK) {                           \
//             std::cerr << #option << " 设置失败: "                  \
//                       << curl_easy_strerror(option_result) << '\n';\
//             return 1;                                              \
//         }                                                          \
//     } while (false)

//     SETOPT(CURLOPT_ERRORBUFFER, error_buffer);
//     SETOPT(CURLOPT_URL, url.c_str());

//     // SMTP 认证信息
//     SETOPT(CURLOPT_USERNAME, username.c_str());
//     SETOPT(CURLOPT_PASSWORD, password.c_str());

//     // 设置连接和总超时时间
//     SETOPT(CURLOPT_CONNECTTIMEOUT, 15L);
//     SETOPT(CURLOPT_TIMEOUT, 30L);

//     // 保持 TLS 证书和主机名验证开启，不要设置为 0
//     SETOPT(CURLOPT_SSL_VERIFYPEER, 1L);
//     SETOPT(CURLOPT_SSL_VERIFYHOST, 2L);

//     // 6. 设置发件人和收件人
//     const std::string envelope_from = "<" + from + ">";
//     const std::string envelope_to = "<" + to + ">";

//     SETOPT(CURLOPT_MAIL_FROM, envelope_from.c_str());

//     CurlSlistPtr recipients(nullptr);

//     curl_slist* new_list =
//         curl_slist_append(nullptr, envelope_to.c_str());

//     if (new_list == nullptr) {
//         std::cerr << "创建收件人列表失败\n";
//         return 1;
//     }

//     recipients.reset(new_list);

//     SETOPT(CURLOPT_MAIL_RCPT, recipients.get());

//     // 7. 设置邮件正文读取回调
//     SETOPT(CURLOPT_READFUNCTION, read_callback);
//     SETOPT(CURLOPT_READDATA, &upload);
//     SETOPT(CURLOPT_INFILESIZE_LARGE,
//            static_cast<curl_off_t>(upload.content.size()));

//     // SMTP 发送正文
//     SETOPT(CURLOPT_UPLOAD, 1L);

// #undef SETOPT

//     // 8. 执行 SMTP 请求
//     const CURLcode result = curl_easy_perform(curl.get());

//     // 尽可能读取服务器最后返回的 SMTP 响应码
//     long smtp_code = 0;

//     curl_easy_getinfo(
//         curl.get(),
//         CURLINFO_RESPONSE_CODE,
//         &smtp_code
//     );

//     std::cout << "libcurl 错误码: " << result << '\n';
//     std::cout << "SMTP 响应码: " << smtp_code << '\n';

//     if (result != CURLE_OK) {
//         std::cerr << "邮件发送失败: ";

//         if (error_buffer[0] != '\0') {
//             std::cerr << error_buffer << '\n';
//         } else {
//             std::cerr << curl_easy_strerror(result) << '\n';
//         }

//         return 1;
//     }

//     std::cout << "邮件发送成功！请检查收件箱及垃圾邮件箱。\n";

//     // curl_easy_cleanup、curl_slist_free_all、
//     // curl_global_cleanup 都会在作用域退出时自动执行
//     return 0;
// }


#include <curl/curl.h>
#include <iostream>
#include <sstream>
#include <memory>

// RAII：管理 libcurl 全局环境
class CurlGlobalGuard {
public:
    CurlGlobalGuard()
        : _ret(curl_global_init(CURL_GLOBAL_DEFAULT)) {}

    ~CurlGlobalGuard() {
        if (_ret == CURLE_OK) {
            curl_global_cleanup();
        }
    }

    // 获取初始化结果
    CURLcode result() const {
        return _ret;
    }

    // 禁止拷贝，防止重复清理全局环境
    CurlGlobalGuard(const CurlGlobalGuard&) = delete;
    CurlGlobalGuard& operator=(const CurlGlobalGuard&) = delete;

private:
    CURLcode _ret;
};

// RAII：管理 CURL 操作句柄
using CurlPtr =
    std::unique_ptr<CURL, decltype(&curl_easy_cleanup)>;

// RAII：管理收件人链表
using CurlSlistPtr =
    std::unique_ptr<curl_slist, decltype(&curl_slist_free_all)>;

// CURL 读取回调
size_t callback(char* buffer, size_t size,
                size_t nitems, void* userdata) {
    std::stringstream* ss =
        static_cast<std::stringstream*>(userdata);

    ss->read(buffer, size * nitems);
    return static_cast<size_t>(ss->gcount());
}

int main() {
    // 1. 初始化全局配置
    // 程序退出时，CurlGlobalGuard 自动清理
    CurlGlobalGuard global;

    auto ret = global.result();
    if (ret != CURLE_OK) {
        std::cout << "curl_global_init failed: "
                  << curl_easy_strerror(ret) << std::endl;
        return -1;
    }

    // 保持账号和授权码原来的硬编码格式
    const std::string username = "13384989135@163.com";
    const std::string password = "QDgpv3BrSF9hkfhV";
    const std::string url = "smtps://smtp.163.com:465";
    const std::string from = username;
    const std::string to = "3552346378@qq.com";

    // 2. 邮件正文
    // 先声明正文，确保它的生命周期覆盖 CURL 句柄
    std::stringstream ss;

    ss << "Subject: 验证码\r\n";
    ss << "Content-Type: text/html\r\n";
    ss << "\r\n";
    ss << "<html><body><p>你的验证码: <b>5678</b></p>"
          "<p>验证码将在5分钟后失效.</p></body></html>\r\n";

    // 3. 构造 CURL 操作句柄
    // 函数退出时自动调用 curl_easy_cleanup()
    CurlPtr curl(curl_easy_init(), &curl_easy_cleanup);

    if (!curl) {
        std::cout << "curl_easy_init failed" << std::endl;
        return -1;
    }

    // 4. 设置请求参数
    ret = curl_easy_setopt(curl.get(), CURLOPT_URL, url.c_str());
    if (ret != CURLE_OK) {
        std::cout << "curl_easy_setopt CURLOPT_URL failed: "
                  << curl_easy_strerror(ret) << std::endl;
        return -1;
    }

    ret = curl_easy_setopt(
        curl.get(), CURLOPT_USERNAME, username.c_str());

    if (ret != CURLE_OK) {
        std::cout << "curl_easy_setopt CURLOPT_USERNAME failed: "
                  << curl_easy_strerror(ret) << std::endl;
        return -1;
    }

    ret = curl_easy_setopt(
        curl.get(), CURLOPT_PASSWORD, password.c_str());

    if (ret != CURLE_OK) {
        std::cout << "curl_easy_setopt CURLOPT_PASSWORD failed: "
                  << curl_easy_strerror(ret) << std::endl;
        return -1;
    }

    ret = curl_easy_setopt(
        curl.get(), CURLOPT_MAIL_FROM, from.c_str());

    if (ret != CURLE_OK) {
        std::cout << "curl_easy_setopt CURLOPT_MAIL_FROM failed: "
                  << curl_easy_strerror(ret) << std::endl;
        return -1;
    }

    // 创建收件人列表，并交由 RAII 管理
    CurlSlistPtr cs(
        curl_slist_append(nullptr, to.c_str()),
        &curl_slist_free_all
    );

    if (!cs) {
        std::cout << "curl_slist_append failed" << std::endl;
        return -1;
    }

    ret = curl_easy_setopt(
        curl.get(), CURLOPT_MAIL_RCPT, cs.get());

    if (ret != CURLE_OK) {
        std::cout << "curl_easy_setopt CURLOPT_MAIL_RCPT failed: "
                  << curl_easy_strerror(ret) << std::endl;
        return -1;
    }

    ret = curl_easy_setopt(
        curl.get(), CURLOPT_READDATA, &ss);

    if (ret != CURLE_OK) {
        std::cout << "curl_easy_setopt CURLOPT_READDATA failed: "
                  << curl_easy_strerror(ret) << std::endl;
        return -1;
    }

    ret = curl_easy_setopt(
        curl.get(), CURLOPT_READFUNCTION, callback);

    if (ret != CURLE_OK) {
        std::cout << "curl_easy_setopt CURLOPT_READFUNCTION failed: "
                  << curl_easy_strerror(ret) << std::endl;
        return -1;
    }

    ret = curl_easy_setopt(
        curl.get(), CURLOPT_UPLOAD, 1L);

    if (ret != CURLE_OK) {
        std::cout << "curl_easy_setopt CURLOPT_UPLOAD failed: "
                  << curl_easy_strerror(ret) << std::endl;
        return -1;
    }

    // 5. 执行请求
    ret = curl_easy_perform(curl.get());

    if (ret != CURLE_OK) {
        std::cout << "curl_easy_perform failed: "
                  << curl_easy_strerror(ret) << std::endl;
        return -1;
    }

    std::cout << "邮件发送成功！" << std::endl;

    // 不需要手动清理资源。
    // 函数退出时会按照对象创建顺序的逆序自动析构。
    return 0;
}