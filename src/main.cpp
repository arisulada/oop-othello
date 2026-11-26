#include "OthelloGame.h"
#include "WebServer.h"
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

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

// 从类似 "/api/move?coord=C2" 的路径中提取指定参数值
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

// 转义 JSON 字符串中的引号与反斜杠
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

static string formatFlippedCoords(const vector<CellPos>& flipped) {
    string text;
    for (size_t i = 0; i < flipped.size(); ++i) {
        if (i > 0) text += "、";
        text += OthelloGame::toCoordString(flipped[i].row, flipped[i].col);
    }
    return text;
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

    char currentTurn = PLAYER;
    bool gameOver = false;
    string statusMessage = "阶段 4：请点击发光格子或输入坐标落子（黑棋先手），验证 8 方向夹吃翻转！";

    // 主循环：接收前端操作，执行落子与翻转，并同步最新状态
    HttpRequest req;
    while (server.acceptRequest(req)) {
        size_t qPos = req.path.find('?');
        string route = (qPos == string::npos) ? req.path : req.path.substr(0, qPos);

        if (route == "/" || route == "/index.html") {
            server.sendStaticFile(req.clientSocket, "web/index.html");
        } else if (route == "/style.css") {
            server.sendStaticFile(req.clientSocket, "web/style.css");
        } else if (route == "/app.js") {
            server.sendStaticFile(req.clientSocket, "web/app.js");
        } else if (route == "/api/state") {
            server.sendJson(req.clientSocket, game.toJson(currentTurn, gameOver, statusMessage));
        } else if (route == "/api/reset") {
            game.resetBoard();
            currentTurn = PLAYER;
            gameOver = false;
            statusMessage = "棋盘已重置！请黑棋（玩家）点击发光位置或输入坐标落子。";
            server.sendJson(req.clientSocket, game.toJson(currentTurn, gameOver, statusMessage));
        } else if (route == "/api/move") {
            // 阶段 4 接口：校验玩家输入 -> 落子 -> 沿 8 个方向翻转被夹住的对手棋子
            if (gameOver) {
                ostringstream oss;
                oss << "{\"ok\":false,\"reason\":\"本局已结束，请点击“重新开始”再来一局。\",\"state\":"
                    << game.toJson(currentTurn, gameOver, statusMessage) << "}";
                server.sendJson(req.clientSocket, oss.str());
                continue;
            }

            string coordInput = getQueryParam(req.path, "coord");
            int row = -1;
            int col = -1;
            string reason;

            if (!game.checkCoordinateInput(coordInput, currentTurn, row, col, reason)) {
                ostringstream oss;
                oss << "{\"ok\":false,\"row\":" << row << ",\"col\":" << col
                    << ",\"reason\":\"" << escapeJson(reason) << "\",\"state\":"
                    << game.toJson(currentTurn, gameOver, statusMessage) << "}";
                server.sendJson(req.clientSocket, oss.str());
                continue;
            }

            vector<CellPos> flipped;
            int flippedCount = game.makeMove(row, col, currentTurn, flipped);
            string sideName = (currentTurn == PLAYER) ? "黑棋(玩家)" : "白棋";
            string coord = OthelloGame::toCoordString(row, col);

            ostringstream msg;
            msg << sideName << "落在 " << coord << "，翻转了 " << flippedCount
                << " 枚棋子（" << formatFlippedCoords(flipped) << "）。";

            // 决定下一步轮到谁（若下一手无有效走法则跳过，双方都无走法或满盘则结束）
            bool nextValid[BOARD_SIZE][BOARD_SIZE];
            bool curValid[BOARD_SIZE][BOARD_SIZE];
            char nextTurn = OthelloGame::getOpponent(currentTurn);
            int nextCount = game.findValidMoves(nextTurn, nextValid);
            int curCount = game.findValidMoves(currentTurn, curValid);

            if (game.isBoardFull() || (nextCount == 0 && curCount == 0)) {
                gameOver = true;
                int blackCnt = game.countPieces(PLAYER);
                int whiteCnt = game.countPieces(COMPUTER);
                if (blackCnt > whiteCnt) {
                    msg << " 对局结束！黑棋 " << blackCnt << ":" << whiteCnt << " 获胜！";
                } else if (whiteCnt > blackCnt) {
                    msg << " 对局结束！白棋 " << whiteCnt << ":" << blackCnt << " 获胜！";
                } else {
                    msg << " 对局结束！双方 " << blackCnt << ":" << whiteCnt << " 平局！";
                }
            } else if (nextCount > 0) {
                currentTurn = nextTurn;
                msg << " 轮到" << ((currentTurn == PLAYER) ? "黑棋(玩家)" : "白棋(可手动体验落子，阶段5将接入电脑AI)") << "。";
            } else {
                string skippedName = (nextTurn == PLAYER) ? "黑棋" : "白棋";
                msg << " " << skippedName << "无有效走法，跳过回合！继续由" << sideName << "落子。";
            }

            statusMessage = msg.str();

            ostringstream oss;
            oss << "{\"ok\":true,\"playedSide\":\"" << ((sideName == "黑棋(玩家)") ? "X" : "O") << "\","
                << "\"coord\":\"" << coord << "\","
                << "\"flippedCount\":" << flippedCount << ","
                << "\"flippedText\":\"" << escapeJson(formatFlippedCoords(flipped)) << "\","
                << "\"reason\":\"" << escapeJson(statusMessage) << "\","
                << "\"state\":" << game.toJson(currentTurn, gameOver, statusMessage) << "}";
            server.sendJson(req.clientSocket, oss.str());
        } else {
            server.sendNotFound(req.clientSocket);
        }
    }

    return 0;
}
