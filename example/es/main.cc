#include"../common/icsearch.hpp"
#include <gflags/gflags.h>
#include"../common/logger.hpp"

DEFINE_bool(run_mode, false, "程序的运行模式，false-调试 ， true-发布");
DEFINE_string(log_file, "", "发布模式下，用于指定日志的输出文件");
DEFINE_int32(log_level, 0, "发布模式下，用于指定日志的输出等级");
int main(int argc , char *argv[])
{
    google::ParseCommandLineFlags(&argc, &argv, true);
    init_logger(FLAGS_run_mode, FLAGS_log_file, FLAGS_log_level);
    std::shared_ptr<elasticlient::Client> client( new elasticlient::Client({"http://127.0.0.1:9200/"}));
    bool ret = ESIndex(client , "test_user" , "_doc")
    .append("nickname")
    .append("phone" , "keyword" , "standard" , true)
    .Create();
    if(ret)
    {
        LOG_DEBUG("创建索引成功");
    }
    else{
        LOG_ERROR("创建索引失败");
    }

    ret = ESInsert(client , "test_user" , "_doc")
    .append("nickname" , "张三")
    .append("phone" , "123456789")
    .insert("00001");
    if(ret == false)
    {
        LOG_ERROR("数据添加失败");
    }
    else
    {
        LOG_DEBUG("数据添加成功");
    }
    // ret = ESInsert(client , "test_user" , "_doc")
    // .append("nickname" , "张三")
    // .append("phone" , "123456788")
    // .insert("00001");
    // if(ret == false)
    // {
    //     LOG_ERROR("数据更新失败"); 
    // }
    // else{
    //     LOG_DEBUG("数据更新成功");
    // }
    sleep(1);
    Json::Value user = ESSearch(client , "test_user" , "_doc")
    .append_should_match("phone" , "123456789")
    .Search();
    std::cout << user.size() << std::endl;
    if(user.empty() || user.isArray() == false)
    {
        LOG_ERROR("结果为空，或者结果不是数组类型");
        return -1;
    }
    else
    {
        LOG_DEBUG("数据检索成功");
    }
    int sz = user.size();
    
    for(int i = 0 ; i < sz ; i++)
    {
        //std::cout << user[i]["_source"]["nickname"].asString() << std::endl;
        LOG_DEBUG("nickname : {}" , user[i]["_source"]["nickname"].asString());
    }
    ret = ESRemove(client , "test_user" , "_doc").remove("00001");
    if(ret == false)
    {
        LOG_ERROR("删除数据失败");
        return -1;
    }
    else
    {
        LOG_DEBUG("删除数据成功");
    }
    return 0;
}