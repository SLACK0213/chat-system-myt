#include "../aip-cpp-sdk/speech.h"

void ASR(aip::Speech *client)
{
    //std::map<std::string, std::string> options;
    // options["dev_pid"] = "1537"; // 普通话识别
    std::string file_content;
    aip::get_file_content("./16k.pcm", &file_content);
    Json::Value result = client->recognize(file_content, "pcm",16000, aip::null);
    std::cout << "语音识别本地文件结果:" << std::endl
              << result.toStyledString();

    if (result["err_no"].asInt() != 0)
    {
        std::cout << result["err_msg"].asString() << std::endl;
        return;
    }
    std::string message = result["result"][0].asString();
    std::cout << "message :" << message << std::endl;
}
int main()
{
    // 务必替换百度云控制台中新建百度语音应用的 Api Key 和 Secret Key
    aip::Speech *client = new aip::Speech("124430228", "21jHvY9mDKCUwz60ELy1P6hA",
                                          "Qq2znZtpu2PbXJs7Ev00EyE1nSEDZpvD");

    // 语音识别调用
    ASR(client);

    return 0;
}