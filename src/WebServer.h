#ifndef WEB_SERVER_H
#define WEB_SERVER_H

#include <string>
#include <winsock2.h>

// 简单的 HTTP 请求结构（只保留方法与路径）
struct HttpRequest {
    std::string method;
    std::string path;
    SOCKET clientSocket;
};

// 轻量级本地 HTTP 服务器（基于 Windows 原生 Winsock2，零第三方依赖）
class WebServer {
private:
    SOCKET serverSocket;
    int port;

    std::string readFileContent(const std::string& filePath) const;
    std::string getMimeType(const std::string& filePath) const;

public:
    explicit WebServer(int listenPort = 8080);
    ~WebServer();

    // 启动监听
    bool start();

    // 阻塞等待并接收一个来自前端浏览器的 HTTP 请求
    bool acceptRequest(HttpRequest& req);

    // 返回 JSON 数据并关闭本次连接
    void sendJson(SOCKET clientSocket, const std::string& jsonBody, int statusCode = 200);

    // 返回前端静态文件（HTML / CSS / JS）并关闭本次连接
    void sendStaticFile(SOCKET clientSocket, const std::string& filePath);

    // 返回简单错误响应
    void sendNotFound(SOCKET clientSocket);
};

#endif // WEB_SERVER_H
