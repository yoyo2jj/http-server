# HTTP Server

基于 Linux epoll 实现的高性能 HTTP 服务器（C++）

## 技术栈
- Linux epoll LT 模式实现 I/O 多路复用
- 自实现线程池（mutex + 条件变量），固定4个工作线程
- HTTP/1.1 请求解析与响应构造
- 单例日志系统（支持 INFO/WARNING/ERROR 三级，写入终端与文件）

## 性能
ApacheBench 压测（100并发，10000请求）：**QPS 8393，零失败请求**

## 项目结构
```
├── main.cpp         # epoll 主循环，负责事件监听与连接分发
├── thread_pool.h    # 线程池实现
├── http_handler.h   # HTTP 请求解析与响应构造
├── logger.h         # 单例日志系统
└── www/             # 静态文件目录
```

## 编译运行
```bash
g++ -o server main.cpp -pthread
./server
```

## 测试
```bash
# 基本测试
curl http://localhost:8080/

# 压测
ab -n 10000 -c 100 http://localhost:8080/
```
