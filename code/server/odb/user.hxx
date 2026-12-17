    #pragma once
    #include <string>
    #include <cstddef> // std::size_t
    #include<odb/nullable.hxx>
    #include<odb/core.hxx>


    #pragma db object table("user")
    namespace bite_im
    {
        class User
    {
    public:
        User(){}
        //用户名 --新增用户   用户ID,昵称,密码
        User(const std::string &uid , const std::string &nickname , const std::string &passwd):
        _user_id(uid) , _nickname(nickname),_password(passwd)
        {}
        //手机号 --新增用户   用户ID,手机号,随机昵称
        User(const std::string &uid , const std::string &phone):
        _user_id(uid) , _phone(phone) , _nickname(uid)
        {}
        void user_id(const std::string &uid){_user_id = uid;}
        std::string user_id(){return _user_id;}

        void nickname(const std::string &val){_nickname = val;}
        std::string nickname() { 
                if (_nickname) return *_nickname; 
                return std::string();
            }

        void description(const std::string &val){_description = val;}
        std::string description() { 
                if (!_description) return std::string();
                return *_description; 
            }

        void password(const std::string &val){_password = val;}
        std::string password() { 
                if (!_password) return std::string();
                return *_password; 
            }

        void phone(const std::string &val){_phone = val;}
        std::string phone() { 
                if (!_phone) return std::string();
                return *_phone; 
            }

        void avatar_id(const std::string &val){_avatar_id = val;}
        std::string avatar_id() { 
                if (!_avatar_id) return std::string();
                return *_avatar_id; 
            }
    private:
        friend class odb::access;
        #pragma db id auto
        unsigned long _id;
        #pragma db type("varchar(64)") index unique
        std::string _user_id;
        #pragma db type("varchar(64)") unique
        odb::nullable<std::string> _nickname;
        odb::nullable<std::string> _description;    //用户签名
        #pragma db type("varchar(64)")
        odb::nullable<std::string> _password;       //用户密码
        #pragma db type("varchar(64)") index unique
        odb::nullable<std::string> _phone;      //用户手机号
        #pragma db type("varchar(64)")
        odb::nullable<std::string> _avatar_id;  //用户头像id
    };
    }
