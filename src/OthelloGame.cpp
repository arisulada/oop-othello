#include "OthelloGame.h"
#include <cctype>
#include <sstream>

using namespace std;

OthelloGame::OthelloGame()
    : lastMoveRow(-1), lastMoveCol(-1) {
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

    lastMoveRow = -1;
    lastMoveCol = -1;
    lastFlipped.clear();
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

bool OthelloGame::isBoardFull() const {
    for (int r = 0; r < BOARD_SIZE; ++r) {
        for (int c = 0; c < BOARD_SIZE; ++c) {
            if (board[r][c] == EMPTY) {
                return false;
            }
        }
    }
    return true;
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
    string sideName = (player == PLAYER) ? "黑棋(玩家)" : "白棋";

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

int OthelloGame::makeMove(int row, int col, char player, vector<CellPos>& flippedOut) {
    flippedOut.clear();
    if (!isValidMove(row, col, player)) {
        return 0;
    }

    // 1. 放上新棋子
    board[row][col] = player;
    char opponent = getOpponent(player);

    // 2. 遍历 8 个方向，把每个能夹住对手棋子的方向逐格翻成己方颜色
    for (int d = 0; d < 8; ++d) {
        if (!canFlipInDirection(row, col, DR[d], DC[d], player)) {
            continue;
        }

        int nr = row + DR[d];
        int nc = col + DC[d];
        while (inBounds(nr, nc) && board[nr][nc] == opponent) {
            board[nr][nc] = player;
            CellPos pos = {nr, nc};
            flippedOut.push_back(pos);
            nr += DR[d];
            nc += DC[d];
        }
    }

    // 3. 记录本次落子与翻转列表，供前端播放动画与高亮提示
    lastMoveRow = row;
    lastMoveCol = col;
    lastFlipped = flippedOut;

    return static_cast<int>(flippedOut.size());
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

static string escapeJsonString(const string& s) {
    string out;
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '\\' || s[i] == '"') {
            out.push_back('\\');
        }
        out.push_back(s[i]);
    }
    return out;
}

string OthelloGame::toJson(char currentTurn, bool gameOver, const string& statusMessage) const {
    bool playerValid[BOARD_SIZE][BOARD_SIZE];
    bool computerValid[BOARD_SIZE][BOARD_SIZE];
    int playerMoveCount = findValidMoves(PLAYER, playerValid);
    int computerMoveCount = findValidMoves(COMPUTER, computerValid);

    ostringstream oss;
    oss << "{";
    oss << "\"stage\":4,";
    oss << "\"boardSize\":" << BOARD_SIZE << ",";
    oss << "\"currentTurn\":\"" << currentTurn << "\",";
    oss << "\"gameOver\":" << (gameOver ? "true" : "false") << ",";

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

    // 有效走法列表
    oss << "\"playerValidCount\":" << playerMoveCount << ",";
    oss << "\"playerValidMoves\":";
    appendValidMovesJson(oss, playerValid);
    oss << ",";

    oss << "\"computerValidCount\":" << computerMoveCount << ",";
    oss << "\"computerValidMoves\":";
    appendValidMovesJson(oss, computerValid);
    oss << ",";

    // 最近落子与翻转格子（用于高亮与翻转动画）
    if (lastMoveRow >= 0 && lastMoveCol >= 0) {
        oss << "\"lastMove\":{\"row\":" << lastMoveRow
            << ",\"col\":" << lastMoveCol
            << ",\"coord\":\"" << toCoordString(lastMoveRow, lastMoveCol) << "\"},";
    } else {
        oss << "\"lastMove\":null,";
    }

    oss << "\"lastFlipped\":[";
    for (size_t i = 0; i < lastFlipped.size(); ++i) {
        if (i > 0) oss << ",";
        oss << "{\"row\":" << lastFlipped[i].row
            << ",\"col\":" << lastFlipped[i].col
            << ",\"coord\":\"" << toCoordString(lastFlipped[i].row, lastFlipped[i].col) << "\"}";
    }
    oss << "],";

    // 当前双方棋子数与提示信息
    oss << "\"playerCount\":" << countPieces(PLAYER) << ",";
    oss << "\"computerCount\":" << countPieces(COMPUTER) << ",";
    oss << "\"message\":\"" << escapeJsonString(statusMessage) << "\"";
    oss << "}";
    return oss.str();
}
