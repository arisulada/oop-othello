#include "OthelloGame.h"
#include <cctype>
#include <sstream>

using namespace std;

OthelloGame::OthelloGame() {
    resetBoard();
}

void OthelloGame::resetBoard() {
    // 1. 先把所有格子都设为空位 '.'
    for (int r = 0; r < BOARD_SIZE; ++r) {
        for (int c = 0; c < BOARD_SIZE; ++c) {
            board[r][c] = EMPTY;
        }
    }

    // 2. 在 6x6 棋盘的正中央 4 格交叉放置 2 黑 2 白
    //    对应坐标：(C,3)=O, (C,4)=X, (D,3)=X, (D,4)=O
    int mid = BOARD_SIZE / 2;
    board[mid - 1][mid - 1] = COMPUTER;
    board[mid - 1][mid]     = PLAYER;
    board[mid][mid - 1]     = PLAYER;
    board[mid][mid]         = COMPUTER;
}

bool OthelloGame::inBounds(int row, int col) const {
    return row >= 0 && row < BOARD_SIZE && col >= 0 && col < BOARD_SIZE;
}

char OthelloGame::getOpponent(char player) {
    return (player == PLAYER) ? COMPUTER : PLAYER;
}

string OthelloGame::toCoordString(int row, int col) {
    string s;
    s.push_back(static_cast<char>('A' + row));
    s.push_back(static_cast<char>('1' + col));
    return s;
}

char OthelloGame::getCell(int row, int col) const {
    if (!inBounds(row, col)) {
        return EMPTY;
    }
    return board[row][col];
}

int OthelloGame::countPieces(char player) const {
    int count = 0;
    for (int r = 0; r < BOARD_SIZE; ++r) {
        for (int c = 0; c < BOARD_SIZE; ++c) {
            if (board[r][c] == player) {
                ++count;
            }
        }
    }
    return count;
}

bool OthelloGame::canFlipInDirection(int row, int col, int dr, int dc, char player) const {
    char opponent = getOpponent(player);
    int nr = row + dr;
    int nc = col + dc;

    // 第 1 步必须在棋盘内且紧邻对手棋子
    if (!inBounds(nr, nc) || board[nr][nc] != opponent) {
        return false;
    }

    // 沿着该方向继续走，跳过所有连续的对手棋子
    nr += dr;
    nc += dc;
    while (inBounds(nr, nc) && board[nr][nc] == opponent) {
        nr += dr;
        nc += dc;
    }

    // 如果最后刚好撞上己方棋子，说明成功形成“夹心饼干”，可以翻转！
    return inBounds(nr, nc) && board[nr][nc] == player;
}

bool OthelloGame::isValidMove(int row, int col, char player) const {
    // 越界或该格已有棋子，肯定无效
    if (!inBounds(row, col) || board[row][col] != EMPTY) {
        return false;
    }

    // 8 个方向里只要有任意一个方向能夹住对手棋子，就是有效走法
    for (int d = 0; d < 8; ++d) {
        if (canFlipInDirection(row, col, DR[d], DC[d], player)) {
            return true;
        }
    }
    return false;
}

int OthelloGame::findValidMoves(char player, bool validMatrix[BOARD_SIZE][BOARD_SIZE]) const {
    int total = 0;
    for (int r = 0; r < BOARD_SIZE; ++r) {
        for (int c = 0; c < BOARD_SIZE; ++c) {
            bool ok = isValidMove(r, c, player);
            validMatrix[r][c] = ok;
            if (ok) {
                ++total;
            }
        }
    }
    return total;
}

bool OthelloGame::checkCoordinateInput(const string& rawInput, char player,
                                       int& outRow, int& outCol, string& outReason) const {
    outRow = -1;
    outCol = -1;

    // 去掉首尾及中间空白字符，兼容 "C2"、"c2"、"C 2"
    string cleaned;
    for (size_t i = 0; i < rawInput.size(); ++i) {
        if (!isspace(static_cast<unsigned char>(rawInput[i]))) {
            cleaned.push_back(rawInput[i]);
        }
    }

    if (cleaned.size() != 2) {
        outReason = "格式无效：请输入 1 位行字母(A-F) + 1 位列数字(1-6)，例如 C2。";
        return false;
    }

    char rowCh = static_cast<char>(toupper(static_cast<unsigned char>(cleaned[0])));
    char colCh = cleaned[1];

    if (rowCh < 'A' || rowCh >= ('A' + BOARD_SIZE)) {
        outReason = "行号越界：行字母必须在 A 到 F 之间。";
        return false;
    }
    if (colCh < '1' || colCh >= ('1' + BOARD_SIZE)) {
        outReason = "列号越界：列数字必须在 1 到 6 之间。";
        return false;
    }

    int row = rowCh - 'A';
    int col = colCh - '1';
    outRow = row;
    outCol = col;

    string coord = toCoordString(row, col);
    string sideName = (player == PLAYER) ? "玩家(黑棋)" : "计算机(白棋)";

    if (board[row][col] != EMPTY) {
        outReason = "无效走法：" + coord + " 位置已经有棋子了。";
        return false;
    }

    if (!isValidMove(row, col, player)) {
        outReason = "无效走法：" + sideName + "落在 " + coord + " 无法夹住任何对手棋子。";
        return false;
    }

    outReason = "有效走法！" + sideName + "在 " + coord + " 落子可以夹住并翻转对手棋子。";
    return true;
}

static void appendValidMovesJson(ostringstream& oss, const bool validMatrix[BOARD_SIZE][BOARD_SIZE]) {
    oss << "[";
    bool first = true;
    for (int r = 0; r < BOARD_SIZE; ++r) {
        for (int c = 0; c < BOARD_SIZE; ++c) {
            if (validMatrix[r][c]) {
                if (!first) oss << ",";
                first = false;
                oss << "{\"row\":" << r
                    << ",\"col\":" << c
                    << ",\"coord\":\"" << OthelloGame::toCoordString(r, c) << "\"}";
            }
        }
    }
    oss << "]";
}

string OthelloGame::toJson() const {
    bool playerValid[BOARD_SIZE][BOARD_SIZE];
    bool computerValid[BOARD_SIZE][BOARD_SIZE];
    int playerMoveCount = findValidMoves(PLAYER, playerValid);
    int computerMoveCount = findValidMoves(COMPUTER, computerValid);

    ostringstream oss;
    oss << "{";
    oss << "\"stage\":3,";
    oss << "\"boardSize\":" << BOARD_SIZE << ",";

    // 行首字母 A ~ F
    oss << "\"rowLabels\":[";
    for (int r = 0; r < BOARD_SIZE; ++r) {
        if (r > 0) oss << ",";
        oss << "\"" << static_cast<char>('A' + r) << "\"";
    }
    oss << "],";

    // 列首数字 1 ~ 6
    oss << "\"colLabels\":[";
    for (int c = 0; c < BOARD_SIZE; ++c) {
        if (c > 0) oss << ",";
        oss << (c + 1);
    }
    oss << "],";

    // 6x6 棋盘二维数组
    oss << "\"board\":[";
    for (int r = 0; r < BOARD_SIZE; ++r) {
        if (r > 0) oss << ",";
        oss << "[";
        for (int c = 0; c < BOARD_SIZE; ++c) {
            if (c > 0) oss << ",";
            oss << "\"" << board[r][c] << "\"";
        }
        oss << "]";
    }
    oss << "],";

    // 阶段 3：玩家与计算机各自的所有有效走法列表与数量
    oss << "\"playerValidCount\":" << playerMoveCount << ",";
    oss << "\"playerValidMoves\":";
    appendValidMovesJson(oss, playerValid);
    oss << ",";

    oss << "\"computerValidCount\":" << computerMoveCount << ",";
    oss << "\"computerValidMoves\":";
    appendValidMovesJson(oss, computerValid);
    oss << ",";

    // 当前双方棋子数
    oss << "\"playerCount\":" << countPieces(PLAYER) << ",";
    oss << "\"computerCount\":" << countPieces(COMPUTER) << ",";
    oss << "\"message\":\"阶段 3：已计算出玩家与计算机全部有效走法，可点击棋格或输入坐标检测是否有效\"";
    oss << "}";
    return oss.str();
}
