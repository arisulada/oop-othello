#ifndef OTHELLO_GAME_H
#define OTHELLO_GAME_H

#include <string>
#include <vector>

// 棋盘边长（题目要求 6x6 偶数边正方形棋盘）
const int BOARD_SIZE = 6;

// 棋盘格子的三种状态符号
const char EMPTY = '.';     // 空位
const char PLAYER = 'X';    // 人类玩家（黑棋）
const char COMPUTER = 'O';  // 计算机（白棋）

// 8 个搜索方向增量：左上、上、右上、左、右、左下、下、右下
const int DR[8] = {-1, -1, -1,  0, 0,  1, 1, 1};
const int DC[8] = {-1,  0,  1, -1, 1, -1, 0, 1};

// 棋盘坐标结构体
struct CellPos {
    int row;
    int col;
};

class OthelloGame {
private:
    char board[BOARD_SIZE][BOARD_SIZE]; // 6x6 棋盘数据

    // 记录最近一次落子与翻转信息，供前端做高亮与 3D 翻转动画
    int lastMoveRow;
    int lastMoveCol;
    std::vector<CellPos> lastFlipped;

    // 判断坐标 (row, col) 是否在 6x6 棋盘范围内
    bool inBounds(int row, int col) const;

    // 阶段 3 辅助：检查在 (row, col) 落子后，沿单个方向 (dr, dc) 能否夹住对手棋子
    bool canFlipInDirection(int row, int col, int dr, int dc, char player) const;

public:
    // 构造函数：创建游戏对象时自动初始化 6x6 棋盘
    OthelloGame();

    // 重置棋盘：清空所有格子，并在正中央放好 4 枚初始棋子
    void resetBoard();

    // 获取对手棋子符号（X -> O, O -> X）
    static char getOpponent(char player);

    // 把下标 (row, col) 转成如 "C2" 的坐标字符串
    static std::string toCoordString(int row, int col);

    // 获取指定位置的棋子状态
    char getCell(int row, int col) const;

    // 统计指定一方当前在棋盘上的棋子数量
    int countPieces(char player) const;

    // 判断棋盘 36 个格子是否已经全部放满
    bool isBoardFull() const;

    // 阶段 3：判断指定位置 (row, col) 对 player 而言是否为有效走法
    bool isValidMove(int row, int col, char player) const;

    // 阶段 3：计算指定方（人类玩家或计算机）在棋盘上的所有有效走法，写入 validMatrix 并返回总数
    int findValidMoves(char player, bool validMatrix[BOARD_SIZE][BOARD_SIZE]) const;

    // 阶段 3：检测玩家输入的坐标字符串（如 "C2" / "c 2"）是否合法及能否落子
    bool checkCoordinateInput(const std::string& rawInput, char player,
                              int& outRow, int& outCol, std::string& outReason) const;

    // 阶段 4：在 (row, col) 落子并沿 8 个方向翻转被夹住的对手棋子，返回翻转棋子数
    int makeMove(int row, int col, char player, std::vector<CellPos>& flippedOut);

    // 将棋盘、行列标号、比分、有效走法、当前回合及最近翻转信息打包成 JSON
    std::string toJson(char currentTurn, bool gameOver, const std::string& statusMessage) const;
};

#endif // OTHELLO_GAME_H
