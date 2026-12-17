#pragma once

#include <cstddef>
#include <memory>
#include <sstream>
#include <string>

namespace bite_im {

    // 邮件服务器配置
    struct mail_settings {
        std::string username;
        std::string password;
        std::string url;
        std::string from;
    };

    // 验证码发送客户端基类
    class CodeClient {
    public:
        CodeClient() = default;
        virtual ~CodeClient() = default;

        virtual bool send(
            const std::string& to,
            const std::string& code
        ) = 0;
    };

    // 邮件发送客户端
    class MailClient : public CodeClient {
    public:
        using ptr = std::shared_ptr<MailClient>;

        // 保存邮件服务器配置
        MailClient(const mail_settings& settings);

        // 释放 MailClient 自身资源
        ~MailClient() override;

        // 发送验证码邮件
        bool send(
            const std::string& to,
            const std::string& code
        ) override;

    private:
        // 构造邮件正文
        std::stringstream codeBody(
            const std::string& to,
            const std::string& code
        );

        // libcurl 读取回调
        static std::size_t callback(
            char* buffer,
            std::size_t size,
            std::size_t nitems,
            void* userdata
        );

    private:
        const std::string _title = "验证码";
        mail_settings _settings;
    };

    // 邮件客户端工厂
    class MailClientFactory {
    public:
        static std::shared_ptr<bite_im::MailClient> create(
            bite_im::mail_settings settings
        ) {
            return std::make_shared<bite_im::MailClient>(settings);
        }
    };

}