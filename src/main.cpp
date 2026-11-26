#include "OthelloGame.h"
#include "WebServer.h"
#include <iostream>

using namespace std;

int main() {
    const int PORT = 8080;

    OthelloGame game;
    WebServer server(PORT);

    if (!server.start()) {
        return 1;
    }

    cout << "黑白棋图形界面服务已启动！" << endl;
    cout << "请在浏览器打开: http://localhost:" << PORT << endl;

    // 主循环：接收前端请求并返回 C++ 棋盘状态
    HttpRequest req;
    while (server.acceptRequest(req)) {
        if (req.path == "/" || req.path == "/index.html") {
            server.sendStaticFile(req.clientSocket, "web/index.html");
        } else if (req.path == "/style.css") {
            server.sendStaticFile(req.clientSocket, "web/style.css");
        } else if (req.path == "/app.js") {
            server.sendStaticFile(req.clientSocket, "web/app.js");
        } else if (req.path == "/api/state") {
            server.sendJson(req.clientSocket, game.toJson());
        } else {
            server.sendNotFound(req.clientSocket);
        }
    }

    return 0;
}
