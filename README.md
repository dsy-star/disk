# 仿百度网盘系统

基于 Qt 和 MySQL 的 C/S 架构文件存储与分享系统，包含服务端和客户端两部分。

---

## 项目结构

```
Project/
├── 2026-3-21-server/          # 服务端
│   ├── main.cpp
│   ├── packdef.h               # 通信协议定义
│   ├── Kernel/                 # 业务逻辑核心
│   ├── netWork/                # TCP 网络通信模块
│   └── CMySQL/                 # MySQL 数据库操作模块
│
└── 2026-3-29-client/          # 客户端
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
- **网络通信**: 自定义 TCP 协议（Winsock2）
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

- Windows 系统
- Qt 5.15.2 (MinGW 64-bit)
- MySQL 数据库服务

---

## 使用说明

### 服务端配置
1. 启动 MySQL 数据库，创建名为 `3-22disk` 的数据库
2. 导入数据表结构（user, file, user_file, user_shared）
3. 修改 `kernel.cpp` 中的数据库连接信息（IP、用户名、密码）
4. 编译运行服务端程序，默认监听端口 `8899`

### 客户端使用
1. 编译运行客户端程序
2. 在登录界面输入账号密码，或点击注册新账号
3. 登录成功后进入主界面，可进行文件上传、下载、分享等操作

---

## 模块说明

### 服务端模块
- **Kernel**: 单例模式业务核心，处理所有客户端请求
- **TCPNet**: 基于 Select 模型的多线程 TCP 网络服务
- **CMysql**: MySQL 数据库连接与操作封装

### 客户端模块
- **Kernel**: 封装网络通信，通过 Qt 信号槽与界面交互
- **TCPNet**: 客户端 TCP 网络连接管理
- **MD5**: 文件 MD5 值计算，用于秒传校验

---

## 作者

本项目为 Qt 课程学习项目，完成于 2026 年 3 月。
