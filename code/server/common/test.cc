#include <memory>
#include "mail.cc"
int main(int argc , char *argv[])
{
    //google::ParseCommandLineFlags(&argc, &argv, true);
    bite_im::init_logger(false, "", 0);
    // 1. 构造邮件服务配置
    bite_im::mail_settings settings = {
        .username = "13384989135@163.com",
        .password = "QDgpv3BrSF9hkfhV",
        .url = "smtps://smtp.163.com:465",
        .from = "13384989135@163.com",
    };
    // 2. 实例化邮件客户端对象
    auto mail = std::make_unique<bite_im::MailClient>(settings);
    // 3. 发送邮件
    bool ret = mail->send("3552346378@qq.com", "6789");
    if (!ret) {
        std::cout << "发送邮件失败！" << std::endl;
    }
    return 0;
}