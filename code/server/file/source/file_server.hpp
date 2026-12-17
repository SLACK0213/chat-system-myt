//实现文件存储子服务
//1. 实现文件rpc服务类 --实现rpc调用的业务处理接口
//2. 实现文件存储子服务的服务器类
//3. 实现文件存储子服务类的构造者
#include <brpc/server.h>
#include <butil/logging.h>

#include"asr.hpp"       //语音识别模块封装
#include"etcd.hpp"      //服务注册模块封装
#include"logger.hpp"   //日志模块封装
#include"base.pb.h"
#include"file.pb.h"
#include"utils.hpp"


namespace bite_im
{
    //业务处理函数
    class FileServiceImpl : public bite_im::FileService
    {
    public:
        FileServiceImpl(const std::string &storage_path):
            _storage_path(storage_path)
        {
            umask(0);
            mkdir(storage_path.c_str(), 0775);
            if (_storage_path.back() != '/') _storage_path.push_back('/');
        }
        ~FileServiceImpl(){}
        void GetSingleFile(google::protobuf::RpcController* controller,
            const ::bite_im::GetSingleFileReq *request,
            ::bite_im::GetSingleFileRsp* response,
            ::google::protobuf::Closure* done)
        {
            brpc::ClosureGuard rpc_guard(done);
            response->set_request_id(request->request_id());
            // 1.取出请求中的文件ID（其实就是文件名）
            std::string fid = request->file_id();
            std::string filename = _storage_path + fid;
            // 2.将文件ID作为文件名，读取文件数据
            std::string body;
            bool ret = readFile(filename , body);
            if(ret == false)
            {
                response->set_success(false);
                response->set_errmsg("读取文件数据失败");
                return ;
            }
            //组织响应
            response->set_success(true);
            response->mutable_file_data()->set_file_id(fid);
            response->mutable_file_data()->set_file_content(body);
        }
        void GetMultiFile(google::protobuf::RpcController* controller,
            const ::bite_im::GetMultiFileReq *request,
            ::bite_im::GetMultiFileRsp* response,
            ::google::protobuf::Closure* done)
        {
            brpc::ClosureGuard rpc_guard(done);
            response->set_request_id(request->request_id());
            //循环取出请求中的文件ID，读取文件数据进行填充
            for(int i = 0 ; i < request->file_id_list_size() ; i++)
            {
                // 1.取出请求中的文件ID（其实就是文件名）
                std::string fid = request->file_id_list(i);
                // 2.将文件ID作为文件名，读取文件数据
                std::string body;
                std::string filename = _storage_path + fid;
                bool ret = readFile(filename , body);
                if(ret == false)
                {
                    response->set_success(false);
                    response->set_errmsg("读取文件数据失败");
                    return ;
                }
                FileDownloadData data;
                data.set_file_id(fid);
                data.set_file_content(body);
                response->mutable_file_data()->insert({fid , data});
            }
            response->set_success(true);
        }
        void PutSingleFile(google::protobuf::RpcController* controller,
            const ::bite_im::PutSingleFileReq *request,
            ::bite_im::PutSingleFileRsp* response,
            ::google::protobuf::Closure* done)
        {
            brpc::ClosureGuard rpc_guard(done);
            response->set_request_id(request->request_id());
            // 1.为文件生成一个uuid作为文件名
            std::string fid = uuid();
            std::string filename = _storage_path + fid;
            //2. 取出请求中的文件数据，进行文件数据写入
            bool ret = writeFile(filename , request->file_data().file_content());
            if(ret == false)
            {
                response->set_success(false);
                response->set_errmsg("写入文件数据失败");
                LOG_ERROR("{}写入文件数据失败" , request->request_id());
                return ;
            }
            //3. 组织响应
            response->set_success(true);
            //mutable_file_info()是一个在protobuf指向FileMessageInfo对象的指针，然后通过该指针进行其中对象的赋值
            response->mutable_file_info()->set_file_id(fid);
            response->mutable_file_info()->set_file_size(request->file_data().file_size());
            response->mutable_file_info()->set_file_name(request->file_data().file_name());
        }
        void PutMultiFile(google::protobuf::RpcController* controller,
            const ::bite_im::PutMultiFileReq *request,
            ::bite_im::PutMultiFileRsp* response,
            ::google::protobuf::Closure* done)
        {
            brpc::ClosureGuard rpc_guard(done);
            response->set_request_id(request->request_id());
            for(int i = 0; i < request->file_data_size() ; i++)
            {
                std::string fid = uuid();
                std::string filename = _storage_path + fid;
                bool ret = writeFile(filename , request->file_data(i).file_content());
                if(ret == false)
                {
                    response->set_success(false);
                    response->set_errmsg("写入文件数据失败");
                    LOG_ERROR("{}写入文件数据失败" , request->request_id());
                    return ;
                }
                bite_im::FileMessageInfo *info = response->add_file_info();
                info->set_file_id(fid);
                //request->file_data(i).file_size()，这样使用 
                //主要是由于proto中这里使用了repeated FileMessageInfo，repeated代表有多个FileMessageInfo对象
                //这里的request->file_data(i)代表的就是第i个FileMessageInfo，因为这里是实例对象所以我们使用.的方式去访问
                info->set_file_size(request->file_data(i).file_size());
                info->set_file_name(request->file_data(i).file_name());
            }
            response->set_success(true);
        }
    private:
        std::string _storage_path;
    };

    class FileServer
    {
    public:
        using ptr = std::shared_ptr<FileServer>;
        FileServer(const Registry::ptr &reg_client,
        const std::shared_ptr<brpc::Server> &server):
        _reg_client(reg_client),
        _rpc_server(server)
        {}
        ~FileServer(){}
        void start()
        {
            _rpc_server->RunUntilAskedToQuit();
        }
    private:
        Registry::ptr _reg_client;
        std::shared_ptr<brpc::Server> _rpc_server;

    };

    //使用建造者模式---简化构造流程，方便阅读
    class FileServerBuilder
    {
    public:
        //构造服务注册客户端对象
        void make_reg_object(const std::string &reg_host ,
            const std::string &service_name, 
            const std::string &access_host)
        {
            _reg_client = std::make_shared<Registry>(reg_host);
            _reg_client->registry(service_name , access_host);
        }
        //构造RPC服务器对象
        void make_rpc_object(uint16_t port , uint32_t timeout , uint8_t num_threads ,
            const std::string &path = "./data/")
        {
            _rpc_server = std::make_shared<brpc::Server>();
            FileServiceImpl *file_service = new FileServiceImpl(path);
            int ret = _rpc_server->AddService(file_service , 
                brpc::ServiceOwnership::SERVER_OWNS_SERVICE);
            if(ret == -1)
            {
                LOG_ERROR("添加rpc服务失败!");
                abort();
            }
            brpc::ServerOptions options;
            options.idle_timeout_sec = timeout;
            options.num_threads = num_threads;
            ret = _rpc_server->Start(port , &options);
            if(ret == -1)
            {
                LOG_ERROR("启动一个程序失败!") ;
                abort();
            }
        }
        FileServer::ptr build()
        {
            if(!_reg_client)
            {
                LOG_ERROR("还未初始化服务注册模块");
                abort();
            }
            if(!_rpc_server)
            {
                LOG_ERROR("还未初始化RPC服务器模块");
                abort();
            }
            FileServer::ptr server = std::make_shared<FileServer>(_reg_client,_rpc_server);
            return server;
        }
    private:
        Registry::ptr _reg_client;
        std::shared_ptr<brpc::Server> _rpc_server;
};
}