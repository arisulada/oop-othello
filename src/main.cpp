/**
 * 文件名：main.cpp
 * 作用：程序入口——启动轻量级本地 HTTP 服务，并在 main() 主循环中调度人机黑白棋对弈
 * 编译命令：g++ -std=c++11 -Wall -Wextra -fexec-charset=UTF-8 src/main.cpp src/OthelloGame.cpp -o othello.exe -lws2_32
 */
#include "OthelloGame.h"
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <winsock2.h> // Windows 原生网络库，无需安装任何第三方框架

using namespace std;

// 读取单文件网页前端（web/index.html）的全部内容
static string readHtml(const string& path) {
    ifstream ifs(path.c_str(), ios::binary);
    ostringstream oss;
    oss << ifs.rdbuf();
    return oss.str();
}

// 封装标准 HTTP/1.1 响应报文并发送给浏览器，随后关闭本次短连接
static void sendResp(SOCKET client, const string& contentType, const string& body) {
    ostringstream r;
    r << "HTTP/1.1 200 OK\r\nContent-Type: " << contentType
      << "; charset=utf-8\r\nContent-Length: " << body.size()
      << "\r\nCache-Control: no-store\r\nConnection: close\r\n\r\n" << body;
    string data = r.str();
    send(client, data.c_str(), static_cast<int>(data.size()), 0);
    closesocket(client);
}

/**
 * 启动本机 TCP 监听 Socket（仅绑定 127.0.0.1 本地回环地址）：
 * 使用 SO_EXCLUSIVEADDRUSE 独占端口，防止与其他本地服务撞端口导致串页。
 */
static SOCKET startServer(int port) {
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) return INVALID_SOCKET;

    SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s == INVALID_SOCKET) return INVALID_SOCKET;

    int opt = 1;
    setsockopt(s, SOL_SOCKET, SO_EXCLUSIVEADDRUSE, reinterpret_cast<const char*>(&opt), sizeof(opt));

    sockaddr_in addr = {};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = inet_addr("127.0.0.1");
    addr.sin_port = htons(static_cast<u_short>(port));

    if (bind(s, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == SOCKET_ERROR ||
        listen(s, SOMAXCONN) == SOCKET_ERROR) {
        closesocket(s);
        return INVALID_SOCKET;
    }
    return s;
}

/**
 * 回合推进与终局裁判函数：
 * 每次落子后调用，统一处理黑白棋的 3 种状态转移：
 * 1. 满盘 或 双方均无有效走法 -> 终局，按棋子数量判定胜负或平局；
 * 2. 对手有有效走法 -> 正常切换回合给对手；
 * 3. 对手无有效走法但己方仍有 -> 跳过对手回合，继续由当前方落子。
 */
static void nextTurn(const OthelloGame& game, char justPlayed,
                     char& turn, bool& gameOver, ostringstream& msg) {
    bool oppValid[BOARD_SIZE][BOARD_SIZE], selfValid[BOARD_SIZE][BOARD_SIZE];
    char opp = OthelloGame::opponent(justPlayed);
    int oppCnt = game.findValidMoves(opp, oppValid);
    int selfCnt = game.findValidMoves(justPlayed, selfValid);

    if (game.isFull() || (oppCnt == 0 && selfCnt == 0)) {
        // 满足终局条件：统计双方棋子数并宣布胜负
        gameOver = true;
        int p = game.count(PLAYER), c = game.count(COMPUTER);
        if (p > c)      msg << " 对局结束！玩家(黑棋) " << p << ":" << c << " 获胜！";
        else if (c > p) msg << " 对局结束！计算机(白棋) " << c << ":" << p << " 获胜！";
        else            msg << " 对局结束！双方 " << p << ":" << c << " 平局！";
    } else if (oppCnt > 0) {
        // 对手有合法走法，正常换手
        turn = opp;
    } else {
        // 对手无有效走法，跳过其回合（turn 保持不变）
        msg << (opp == PLAYER ? " 玩家无有效走法，跳过回合！" : " 计算机无有效走法，跳过回合！");
    }
}

int main() {
    const int PORT = 8088; // 专属端口，避开常用的 8080 端口
    SOCKET server = startServer(PORT);
    if (server == INVALID_SOCKET) {
        cerr << "启动失败：端口 " << PORT << " 无法监听。" << endl;
        return 1;
    }

    cout << "黑白棋服务已启动，请打开浏览器访问: http://localhost:" << PORT << endl;

    // 初始化对局状态：黑棋（玩家）先手
    OthelloGame game;
    char turn = PLAYER;
    bool gameOver = false;
    string statusMsg = "轮到玩家(黑棋)落子，点击金色光圈即可下棋。";

    // ================= 人类玩家与计算机对弈主循环（位于 main 函数中） =================
    while (true) {
        // 1. 等待浏览器发来一次交互请求（加载页面 / 玩家落子 / 电脑落子 / 重置）
        SOCKET client = accept(server, nullptr, nullptr);
        if (client == INVALID_SOCKET) break;

        // 2. 读取 HTTP 请求首行，解析出请求路径 path（例如 "/api/move?r=2&c=1"）
        char buf[2048];
        int n = recv(client, buf, sizeof(buf) - 1, 0);
        if (n <= 0) { closesocket(client); continue; }
        buf[n] = '\0';

        string method, path;
        istringstream(buf) >> method >> path;

        // 3. 按请求路径分发处理各个游戏阶段功能
        if (path == "/" || path == "/index.html") {
            // 返回单文件图形前端页面
            sendResp(client, "text/html", readHtml("web/index.html"));
        } else if (path == "/api/state") {
            // 返回当前棋盘、比分与有效走法 JSON
            sendResp(client, "application/json", game.toJson(turn, gameOver, statusMsg));
        } else if (path == "/api/reset") {
            // 重新开始一局：清空并重摆中央 4 子，恢复玩家先手
            game.reset();
            turn = PLAYER;
            gameOver = false;
            statusMsg = "新对局开始！轮到玩家(黑棋)落子。";
            sendResp(client, "application/json", game.toJson(turn, gameOver, statusMsg));
        } else if (path.compare(0, 10, "/api/move?") == 0) {
            // 阶段 3 & 4：解析玩家点击的行列坐标 r、c，校验合法性并执行落子翻转
            int r = -1, c = -1;
            size_t rPos = path.find("r="), cPos = path.find("c=");
            if (rPos != string::npos) r = atoi(path.c_str() + rPos + 2);
            if (cPos != string::npos) c = atoi(path.c_str() + cPos + 2);

            if (!gameOver && turn == PLAYER && game.isValidMove(r, c, PLAYER)) {
                int flipped = game.makeMove(r, c, PLAYER);
                ostringstream msg;
                msg << "玩家落在 " << OthelloGame::coordStr(r, c) << "，翻转 " << flipped << " 枚棋子。";
                nextTurn(game, PLAYER, turn, gameOver, msg);
                statusMsg = msg.str();
            } else if (!gameOver && turn == PLAYER) {
                // 玩家点了无效格子：不改动棋盘，返回明确拦截提示
                statusMsg = "无效走法：请选择发光的合法位置落子。";
            }
            sendResp(client, "application/json", game.toJson(turn, gameOver, statusMsg));
        } else if (path == "/api/ai") {
            // 阶段 5：轮到计算机时，自动计算所有候选得分并执行最佳走法
            if (!gameOver && turn == COMPUTER) {
                int br = -1, bc = -1, bs = 0;
                vector<MoveScore> candidates;
                if (game.getBestMove(COMPUTER, br, bc, bs, candidates)) {
                    int flipped = game.makeMove(br, bc, COMPUTER);
                    ostringstream msg;
                    msg << "计算机落在 " << OthelloGame::coordStr(br, bc) << "，翻转 " << flipped << " 枚棋子。";
                    nextTurn(game, COMPUTER, turn, gameOver, msg);
                    statusMsg = msg.str();
                }
            }
            sendResp(client, "application/json", game.toJson(turn, gameOver, statusMsg));
        } else {
            sendResp(client, "text/plain", "404 Not Found");
        }
    }

    closesocket(server);
    WSACleanup();
    return 0;
}
