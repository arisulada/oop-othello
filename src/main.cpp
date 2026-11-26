#include "OthelloGame.h"
#include "WebServer.h"
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <string>

using namespace std;

// 简单 URL 解码（处理 %20 或 '+' 空格，便于兼容 "C 2" 这类输入）
static string urlDecode(const string& input) {
    string out;
    for (size_t i = 0; i < input.size(); ++i) {
        if (input[i] == '+') {
            out.push_back(' ');
        } else if (input[i] == '%' && i + 2 < input.size()) {
            string hex = input.substr(i + 1, 2);
            char ch = static_cast<char>(strtol(hex.c_str(), nullptr, 16));
            out.push_back(ch);
            i += 2;
        } else {
            out.push_back(input[i]);
        }
    }
    return out;
}

// 从类似 "/api/check?coord=C2&side=X" 的路径中提取指定参数值
static string getQueryParam(const string& fullPath, const string& key) {
    size_t qPos = fullPath.find('?');
    if (qPos == string::npos) {
        return "";
    }
    string query = fullPath.substr(qPos + 1);
    string prefix = key + "=";

    size_t start = 0;
    while (start <= query.size()) {
        size_t amp = query.find('&', start);
        string pair = (amp == string::npos) ? query.substr(start) : query.substr(start, amp - start);
        if (pair.compare(0, prefix.size(), prefix) == 0) {
            return urlDecode(pair.substr(prefix.size()));
        }
        if (amp == string::npos) {
            break;
        }
        start = amp + 1;
    }
    return "";
}

// 简单转义 JSON 字符串中的引号与反斜杠
static string escapeJson(const string& s) {
    string out;
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '\\' || s[i] == '"') {
            out.push_back('\\');
        }
        out.push_back(s[i]);
    }
    return out;
}

int main() {
    const int PORT = 8080;

    OthelloGame game;
    WebServer server(PORT);

    if (!server.start()) {
        return 1;
    }

    cout << "黑白棋图形界面服务已启动！" << endl;
    cout << "请在浏览器打开: http://localhost:" << PORT << endl;

    // 主循环：接收前端请求，调用 C++ OthelloGame 核心逻辑并返回结果
    HttpRequest req;
    while (server.acceptRequest(req)) {
        // 拆出不含查询串的基础路径
        size_t qPos = req.path.find('?');
        string route = (qPos == string::npos) ? req.path : req.path.substr(0, qPos);

        if (route == "/" || route == "/index.html") {
            server.sendStaticFile(req.clientSocket, "web/index.html");
        } else if (route == "/style.css") {
            server.sendStaticFile(req.clientSocket, "web/style.css");
        } else if (route == "/app.js") {
            server.sendStaticFile(req.clientSocket, "web/app.js");
        } else if (route == "/api/state") {
            server.sendJson(req.clientSocket, game.toJson());
        } else if (route == "/api/check") {
            // 阶段 3 接口：检测玩家或计算机的某个坐标输入是否有效
            string coordInput = getQueryParam(req.path, "coord");
            string sideParam = getQueryParam(req.path, "side");
            char side = (sideParam == "O" || sideParam == "o") ? COMPUTER : PLAYER;

            int row = -1;
            int col = -1;
            string reason;
            bool ok = game.checkCoordinateInput(coordInput, side, row, col, reason);

            ostringstream oss;
            oss << "{"
                << "\"valid\":" << (ok ? "true" : "false") << ","
                << "\"side\":\"" << side << "\","
                << "\"row\":" << row << ","
                << "\"col\":" << col << ","
                << "\"input\":\"" << escapeJson(coordInput) << "\","
                << "\"reason\":\"" << escapeJson(reason) << "\""
                << "}";
            server.sendJson(req.clientSocket, oss.str());
        } else {
            server.sendNotFound(req.clientSocket);
        }
    }

    return 0;
}
