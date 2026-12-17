# C++ 微服务即时通讯系统（Chat System）

基于 C++ 和 Linux 开发的分布式即时通讯系统，采用微服务架构，将用户、好友、消息、文件、语音等业务模块拆分为独立服务，通过 BRPC 和 Protobuf 实现服务间 RPC 通信，使用 etcd 实现服务注册与发现，结合 Redis、MySQL、Elasticsearch 和 RabbitMQ 实现在线状态管理、消息存储、全文检索及异步消息处理。

## 1. 项目介绍

本项目是一个基于 C++ 的微服务即时通讯系统，采用网关与业务服务分离的架构设计，实现用户注册登录、好友管理、单聊与群聊、实时消息推送、历史消息查询、文件上传下载以及语音转文字等功能。

系统通过 etcd 实现服务注册发现与节点动态管理，利用 BRPC 完成微服务之间的高性能 RPC 调用，使用 WebSocket 实现客户端与服务端的实时双向通信，并结合多种存储组件满足不同业务场景的数据管理需求。

## 2. 技术栈

| 技术 | 应用场景 |
|---|---|
| C++11 / Linux | 后端业务开发与服务运行 |
| CMake | 项目构建与依赖管理 |
| BRPC | 微服务之间的 RPC 通信 |
| Protobuf | RPC 接口定义与数据序列化 |
| etcd | 服务注册、服务发现、Watch 监听及租约续期 |
| MySQL | 用户、好友、消息及会话等业务数据持久化 |
| ODB | C++ 对象关系映射 |
| Redis | 用户 Session、在线状态及验证码管理 |
| Elasticsearch | 用户信息检索与消息全文搜索 |
| RabbitMQ | 消息队列与异步消息处理 |
| WebSocket | 客户端实时消息通信 |
| cpp-httplib | HTTP 服务接口 |
| spdlog / fmt | 日志记录与格式化 |
| gflags | 命令行参数及服务配置管理 |
| libcurl | 邮件验证码发送 |
| Baidu AI SDK | 语音识别 |

## 3. 系统架构

系统采用微服务架构，将不同业务领域拆分为独立服务，由 Gateway 统一接收客户端请求，并通过服务发现和 RPC 调用将请求转发至对应业务服务。

### 3.1 整体架构

```text
                    Client
                       |
                HTTP / WebSocket
                       |
                +-------------+
                |   Gateway   |
                +-------------+
                       |
              Service Discovery
                       |
                    etcd
                       |
        +--------------+--------------+
        |              |              |
   +---------+    +---------+    +---------+
   |  User   |    | Friend  |    |  File   |
   | Service |    | Service |    | Service |
   +---------+    +---------+    +---------+
        |              |              |
        +--------------+--------------+
                       |
              +--------+--------+
              |        |        |
         +---------+ +------+ +---------+
         | Message | |Speech| |Transmite|
         | Service | |Service| | Service |
         +---------+ +------+ +---------+
              |
       +------+-------+----------------+
       |      |       |                |
     MySQL  Redis  Elasticsearch   RabbitMQ
```

### 3.2 微服务模块

| 服务 | 主要职责 |
|---|---|
| gateway_server | HTTP / WebSocket 接入、连接管理、请求分发及实时消息推送 |
| user_service | 用户注册、登录、验证码校验及用户信息管理 |
| friend_service | 好友申请、好友关系及聊天会话管理 |
| message_service | 消息存储、历史消息查询、最近消息查询及消息搜索 |
| transmite_service | 消息转发及用户在线状态相关处理 |
| file_service | 文件上传、单文件下载及多文件下载 |
| speech_service | 语音识别及语音转文字 |

各服务通过 BRPC 和 Protobuf 进行通信，使用 etcd 管理服务节点信息，实现业务模块之间的解耦。

## 4. 核心功能

### 4.1 用户注册与登录

- 实现用户注册、登录及身份校验。
- 基于邮箱验证码实现注册与登录验证。
- 使用 Redis 管理验证码及登录 Session。
- 使用 MySQL 持久化用户信息。
- 将用户数据同步至 Elasticsearch，支持用户信息检索。

### 4.2 好友与会话管理

- 实现好友申请及好友关系管理。
- 支持好友关系查询。
- 实现聊天会话及群聊成员管理。
- 使用 MySQL 持久化好友关系与会话信息。

### 4.3 实时消息通信

- 基于 WebSocket 实现客户端与服务端的双向实时通信。
- 通过 Gateway 管理客户端连接。
- 基于消息转发服务实现在线消息转发。
- 使用 Redis 管理用户在线状态。
- 使用 MySQL 持久化聊天消息。
- 支持历史消息、最近消息及消息全文检索。

### 4.4 文件管理

- 实现文件上传接口。
- 支持单文件下载。
- 支持多文件批量下载。
- 通过文件服务独立处理文件相关业务。

### 4.5 语音识别

- 集成百度语音识别 SDK。
- 实现语音识别服务。
- 支持语音内容转换为文本。

### 4.6 服务注册与发现

- 基于 etcd 实现服务注册。
- 使用租约机制实现服务节点存活管理。
- 通过 Watch 机制监听服务节点变化。
- 支持服务节点动态更新。
- 基于 BRPC Channel 实现服务间 RPC 调用。

## 5. 核心技术实现

### 5.1 微服务 RPC 通信

使用 BRPC 和 Protobuf 构建微服务之间的 RPC 通信机制。

通过 Protobuf 定义服务接口和消息结构，利用 BRPC Channel 建立服务调用通道，实现不同业务服务之间的通信。

### 5.2 服务注册与发现

使用 etcd 作为服务注册中心。

- 服务启动时向 etcd 注册节点信息。
- 使用 Lease 租约机制管理服务节点生命周期。
- 通过 KeepAlive 维持服务租约。
- 使用 Watch 监听服务节点的新增、删除及变更。
- 根据最新的服务节点信息更新 RPC 调用目标。

### 5.3 网关与连接管理

Gateway 作为客户端请求的统一入口。

- 使用 HTTP 处理普通业务请求。
- 使用 WebSocket 维持客户端长连接。
- 管理客户端连接生命周期。
- 根据业务类型调用相应的微服务。
- 处理服务端向客户端推送的实时消息。

### 5.4 消息存储与检索

采用 MySQL、Redis 和 Elasticsearch 组合实现消息及用户数据管理。

- MySQL：负责持久化用户、好友、会话和消息等业务数据。
- Redis：负责 Session、在线状态及验证码等高频访问数据。
- Elasticsearch：负责用户信息检索和消息全文搜索。

### 5.5 消息队列

使用 RabbitMQ 实现消息队列相关处理，结合异步消息处理机制降低业务模块之间的直接依赖。

## 6. 项目目录

```text
chat-system/
├── code/
│   └── server/
│       ├── CMakeLists.txt
│       ├── common/             # 公共组件及基础设施封装
│       ├── file/               # 文件服务
│       ├── friend/             # 好友服务
│       ├── gateway/            # 网关服务
│       ├── message/             # 消息服务
│       ├── odb/                 # ODB 数据模型
│       ├── proto/               # Protobuf 接口定义
│       ├── speech/              # 语音识别服务
│       ├── third/               # 第三方依赖
│       ├── transmite/           # 消息转发服务
│       └── user/                # 用户服务
├── example/                     # 示例代码
├── notes/                       # 项目笔记
├── tool/                        # 辅助工具
├── .gitignore
└── README.md
```

## 7. 环境依赖

项目主要基于 Linux 环境开发，核心环境及依赖包括：

- 操作系统：Ubuntu 24.04 LTS
- 编译器：GCC / G++
- 构建工具：CMake
- RPC 框架：BRPC
- 序列化：Protobuf
- 服务注册中心：etcd
- 数据库：MySQL
- 缓存：Redis
- 搜索引擎：Elasticsearch
- 消息队列：RabbitMQ

此外，还需要根据各模块的构建配置安装对应的第三方依赖，包括 ODB、spdlog、gflags、cpp-httplib、WebSocket++、AMQP-CPP、libev、libcurl 和百度 AI SDK 等。

## 8. 编译与运行

项目使用 CMake 组织构建，各微服务包含独立的 CMakeLists.txt。

在安装好相关依赖并完成服务配置后，可以从服务端项目目录开始构建：

```bash
cd code/server

cmake -S . -B build

cmake --build build -j$(nproc)
```

注意：实际构建方式以项目当前 CMakeLists.txt 中的目标配置和依赖路径为准。

运行前需要确保 etcd、MySQL、Redis、Elasticsearch 和 RabbitMQ 等基础设施已经启动，并完成各微服务的连接参数、监听端口及相关配置。

## 9. 项目特点

- **微服务架构：** 按照业务领域拆分服务，降低模块之间的耦合。
- **服务治理：** 基于 etcd 实现服务注册发现、租约续期及节点动态监听。
- **高效通信：** 使用 BRPC 和 Protobuf 实现服务间 RPC 通信。
- **实时通信：** 基于 WebSocket 实现客户端实时消息收发。
- **多存储协同：** 结合 MySQL、Redis 和 Elasticsearch 满足不同业务的数据访问需求。
- **异步处理：** 引入 RabbitMQ 实现消息队列处理。
- **模块化开发：** 使用 CMake 组织多服务构建，公共组件统一封装。

## 10. 后续完善

- 完善服务异常处理及故障恢复机制。
- 增加服务监控与运行状态统计。
- 优化消息投递可靠性及服务间通信机制。
