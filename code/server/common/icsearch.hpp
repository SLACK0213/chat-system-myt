#pragma once
#include <elasticlient/client.h>
#include <cpr/cpr.h>
#include <json/json.h>
#include <iostream>
#include <memory>
#include "logger.hpp"
namespace bite_im{
bool Serialize(Json::Value &val, std::string &dst)
{
    // 先定义Json::StreamWriter工厂类 Json::StreamWriterBuilder
    Json::StreamWriterBuilder swb;
    swb.settings_["emitUTF8"] = true;
    std::unique_ptr<Json::StreamWriter> sw(swb.newStreamWriter());
    // 通过Json::StreamWriter中的write接口进行序列化
    std::stringstream ss;
    int ret = sw->write(val, &ss);
    if (ret != 0)
    {
        std::cout << "Json反序列化失败\n";
        return false;
    }
    dst = ss.str();
    return true;
}

bool UnSerialize(std::string &str, Json::Value &val)
{
    // 先定义Json::StreamWriter工厂类 Json::StreamWriterBuilder
    Json::CharReaderBuilder crb;
    std::unique_ptr<Json::CharReader> cr(crb.newCharReader());
    // 通过Json::StreamWriter中的parse接口进行序列化
    std::string err;
    bool ret = cr->parse(str.c_str(), str.c_str() + str.size(), &val, &err);
    if (ret == false)
    {
        std::cout << "json反序列化失败：" << err << std::endl;
        return false;
    }
    return true;
}
class ESIndex
{
public:
    ESIndex(std::shared_ptr<elasticlient::Client> &client, const std::string &name, const std::string &type)
        : _client(client), _name(name), _type(type)
    {
        Json::Value analysis;
        Json::Value analyzer;
        Json::Value ik;
        Json::Value tokenizer;
        tokenizer["tokenizer"] = "ik_max_word";
        ik["ik"] = tokenizer;
        analyzer["analyzer"] = ik;
        analysis["analysis"] = analyzer;
        _index["settings"] = analysis;
        std::string str;
        int ret = Serialize(_index, str);
        std::cout << str << std::endl;
    }
    ESIndex& append(const std::string &key, const std::string &type = "text",
                const std::string &analyzer = "ik_max_word", bool enabled = true)
    {
        Json::Value fields;
        fields["type"] = type;
        fields["analyzer"] = analyzer;
        if (enabled == false)
            fields["enabled"] = enabled;
        _properties[key] = fields;
        return *this;
    }
    bool Create(const std::string &id = "default_index_id")
    {
        Json::Value mappings;
        mappings["dynamic"] = true;
        mappings["properties"] = _properties;
        _index["mappings"] = mappings;

        std::string body;
        bool ret = Serialize(_index, body);
        LOG_DEBUG("索引数据：[{}]" , body);
        if (ret == false)
        {
            LOG_ERROR("索引序列化失败");
            return false;
        }
        // 2.发起搜索请求
        try
        {
            auto rsp = _client->index(_name, _type, id, body);
            if (rsp.status_code < 200 || rsp.status_code >= 300)
            {
                LOG_ERROR("创建ES索引{}, 响应状态码异常：{}", _name, rsp.status_code);
                return false;
            }
        }
        catch (std::exception &e)
        {
            LOG_ERROR("创建ES索引{}索引失败: {}", _name, e.what());
            return false;
        }

        return true;
    }

private:
    std::string _name;
    std::string _type;
    Json::Value _properties;
    Json::Value _index;
    std::shared_ptr<elasticlient::Client> _client;
};

class ESInsert
{
public:
    ESInsert(std::shared_ptr<elasticlient::Client> client, const std::string &name, const std::string &type)
        : _client(client), _name(name), _type(type)
    {
    }
    ESInsert &append(const std::string &key, const std::string &val)
    {
        _item[key] = val;
        return *this;
    }
    bool insert(const std::string &id = "")
    {
        std::string body;
        bool ret = Serialize(_item, body);
        if (ret == false)
        {
            LOG_ERROR("索引序列化失败");
            return false;
        }
        // 2.发起搜索请求
        try
        {
            auto rsp = _client->index(_name, _type, id, body);
            if (rsp.status_code < 200 || rsp.status_code >= 300)
            {
                LOG_ERROR("添加数据{}失败, 响应状态码异常：{}", body, rsp.status_code);
                return false;
            }
        }
        catch (std::exception &e)
        {
            LOG_ERROR("添加数据{}失败: {}", body, e.what());
            return false;
        }
        return true;
    }

private:
    std::string _name;
    std::string _type;
    Json::Value _item;
    std::shared_ptr<elasticlient::Client> _client;
};
class ESRemove
{
public:
    ESRemove(std::shared_ptr<elasticlient::Client> client, const std::string &name, const std::string &type)
        : _client(client), _name(name), _type(type)
    {
    }
    bool remove(const std::string &id)
    {
        try
        {
            auto rsp = _client->remove(_name, _type, id);
            if (rsp.status_code < 200 || rsp.status_code >= 300)
            {
                LOG_ERROR("创建ES索引{}, 响应状态码异常：{}", _name, rsp.status_code);
                return false;
            }
        }
        catch (std::exception &e)
        {
            LOG_ERROR("创建ES索引{}索引失败: {}", _name, e.what());
            return false;
        }
        return true;
    }

private:
    std::string _name;
    std::string _type;
    std::shared_ptr<elasticlient::Client> _client;
};

class ESSearch
{
public:
    ESSearch(std::shared_ptr<elasticlient::Client> client, const std::string &name, const std::string &type)
        : _client(client), _name(name), _type(type)
    {
    }
    ESSearch &append_must_not_terms(const std::string &key , const std::vector<std::string> &vals)
    {
        Json::Value fields;
        for(auto &val : vals)
        {
            fields[key].append(val);
        }
        Json::Value terms;
        terms["terms"] = fields; 
        _must_not["must_not"].append(terms);
        return *this; 
    }
    ESSearch &append_should_match(const std::string &key ,const std::string &vals)
    {
        Json::Value field;
        field[key] = vals;
        Json::Value match;
        match["match"] = field;
        _should.append(match);
        return *this;
    }
    Json::Value Search()
    {
        Json::Value cond;
        if(_must_not.empty() != true) cond["must_not"] = _must_not;
        if(_should.empty() != true) cond["should"] = _should;
        std::string body;
        Json::Value query;
        query["bool"] = cond;
        Json::Value root;
        root["query"] = query;
        bool ret = Serialize(root , body);
        LOG_DEBUG("正文数据[{}]" , body);
        if (ret == false)
        {
            LOG_ERROR("索引序列化失败");
            return Json::Value();
        }
        cpr::Response rsp;
        try
        {
            rsp = _client->search(_name, _type, body);
            LOG_DEBUG("正文响应[{}]" , rsp.text);
            if (rsp.status_code < 200 || rsp.status_code >= 300)
            {
                LOG_ERROR("检索数据{}失败, 响应状态码异常：{}", body, rsp.status_code);
                return Json::Value();
            }
        }
        catch (std::exception &e)
        {
            LOG_ERROR("检索数据{}索引失败: {}", body, e.what());
            return Json::Value();
        }
        //3.需要对响应正文进行反序列化
        Json::Value json_res;
        ret = UnSerialize(rsp.text , json_res);
        if(ret == false)
        {
            LOG_ERROR("检索数据{}结果失败反序列化失败" , rsp.text);
        }
        LOG_DEBUG("数据检索成功正在返回数据");
        return json_res["hits"]["hits"];
    }
private:
    std::string _name;
    std::string _type;
    Json::Value _must_not;
    Json::Value _should;
    std::shared_ptr<elasticlient::Client> _client;
};
}