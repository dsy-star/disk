# 跨平台网盘系统

基于 Qt、C++17 和 MySQL 的 C/S 架构文件存储与分享系统，包含 Windows Qt 客户端和 Linux 服务端。

---

## 项目结构

```
Project/
├── server/                     # Linux 服务端
│   ├── main.cpp
│   ├── Makefile
│   ├── packdef.h/.cpp           # 跨平台通信协议与编解码
│   ├── kernel.cpp/.h            # 业务逻辑核心
│   ├── tcpnet.cpp/.h            # POSIX Socket + select 网络层
│   └── init_database.sql        # 9-19disk 初始化脚本
│
└── client/                     # Windows Qt 客户端
    ├── main.cpp
    ├── mainwindow.cpp/.h/.ui   # 主窗口（文件管理）
    ├── login.cpp/.h/.ui        # 登录窗口
    ├── register.cpp/.h/.ui     # 注册窗口
    ├── dialog.cpp/.h/.ui       # 分享码输入对话框
    ├── packdef.h               # 通信协议定义
    ├── Kernel/                 # 业务逻辑核心
    ├── TcpNet/                 # TCP 网络通信模块
    └── MD5/                    # MD5 文件校验模块
```

---

## 技术栈

- **开发框架**: Qt 5.15 (Widgets / QCoreApplication)
- **编程语言**: C++17
- **数据库**: MySQL
- **网络通信**: 自定义 TCP 协议（Linux POSIX Socket / Qt QTcpSocket）
- **文件校验**: MD5

---

## 功能特性

### 用户系统
- 用户注册（用户名、密码、手机号）
- 用户登录（支持密码强度校验）
- 密码需包含大小写字母和数字

### 文件管理
- **上传文件**：支持普通上传、秒传、断点续传
- **下载文件**：选择保存路径进行下载
- **文件列表**：查看已上传文件的名称、大小、上传时间
- **搜索文件**：根据关键字模糊查询文件
- **删除文件**：支持引用计数管理，安全删除

### 分享功能
- **生成分享链接**：选中文件生成 4 位随机提取码
- **提取文件**：输入提取码获取他人分享的文件

### 高级特性
- **秒传机制**：基于 MD5 校验，相同文件无需重复上传
- **断点续传**：支持上传中断后继续传输
- **引用计数**：文件多用户共享时自动管理引用次数

---

## 通信协议

| 协议类型 | 说明 |
|---------|------|
| REGISTER_RQ/RS | 注册请求/响应 |
| LOGIN_RQ/RS | 登录请求/响应 |
| GETFILELIST_RQ/RS | 获取文件列表 |
| UPLOADFILEINFO_RQ/RS | 上传文件信息 |
| UPLOADFILECONTENT_RQ/RS | 上传文件内容 |
| DELETEFILE_RQ/RS | 删除文件 |
| SELECTFILE_RQ/RS | 搜索文件 |
| SHARELINK_RQ/RS | 分享链接 |
| GETLINK_RQ/RS | 提取链接 |
| DOWNLOADFILE_RQ/RS | 下载文件 |

---

## 数据库设计

### 数据表

- **user**: 用户信息表 (`u_id`, `u_name`, `u_password`, `u_tel`)
- **file**: 文件信息表 (`f_id`, `f_name`, `f_size`, `f_uploadtime`, `f_path`, `f_count`, `f_md5`)
- **user_file**: 用户与文件映射表 (`u_id`, `f_id`, `time`)
- **user_shared**: 分享记录表 (`uid`, `fid`, `code`)

---

## 运行环境

- **服务端**: Linux、g++、C++17、MySQL Client、pthread
- **客户端**: Windows、Qt 5.15.2、MinGW 64-bit
- **数据库**: MySQL 5.7 或更高版本

---

## 使用说明

### Linux 服务端

1. 在 Linux 上启动 MySQL，并确认 `root` 账号密码与 `server/kernel.cpp` 中的配置一致。
2. 初始化数据库：

   ```bash
   cd server
   mysql -u root -p < init_database.sql
   ```

   服务端默认连接数据库 `9-19disk`，监听 `0.0.0.0:8899`。
3. 编译并启动：

   ```bash
   make
   ./myserver
   ```

4. 服务端文件默认保存到 `server/data/user-files`，可通过 `NETDISK_STORAGE_PATH` 修改。

### Windows Qt 客户端

1. 用 Qt Creator 打开 `client/3-29client.pro`，执行 **Run qmake** 后重新构建。
2. 默认连接 `127.0.0.1:8899`。连接远程 Linux 服务端时，在 Qt Creator 的运行环境中设置：

   ```text
   NETDISK_SERVER_IP=Linux服务器IP
   NETDISK_SERVER_PORT=8899
   ```

3. 在登录界面输入账号密码，或注册新账号。

---

## 模块说明

### 服务端模块
- **Kernel**: 单例模式业务核心，处理所有客户端请求
- **TCPNet**: 服务端使用 POSIX Socket、`select` 和线程；客户端使用 Qt `QTcpSocket`
- **CMysql**: MySQL 数据库连接与操作封装

### 客户端模块
- **Kernel**: 封装网络通信，通过 Qt 信号槽与界面交互
- **TCPNet**: 客户端 TCP 网络连接管理
- **MD5**: 文件 MD5 值计算，用于秒传校验

---

## 作者

本项目为 Qt 课程学习项目，已完成 Windows 客户端与 Linux 服务端的跨平台迁移。
