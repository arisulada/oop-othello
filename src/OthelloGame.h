#ifndef OTHELLO_GAME_H
#define OTHELLO_GAME_H

#include <string>

// 棋盘边长（题目要求 6x6 偶数边正方形棋盘）
const int BOARD_SIZE = 6;

// 棋盘格子的三种状态符号
const char EMPTY = '.';     // 空位
const char PLAYER = 'X';    // 人类玩家（黑棋）
const char COMPUTER = 'O';  // 计算机（白棋）

class OthelloGame {
private:
    char board[BOARD_SIZE][BOARD_SIZE]; // 6x6 棋盘数据

public:
    // 构造函数：创建游戏对象时自动初始化 6x6 棋盘
    OthelloGame();

    // 重置棋盘：清空所有格子，并在正中央放好 4 枚初始棋子
    void resetBoard();

    // 获取指定位置的棋子状态
    char getCell(int row, int col) const;

    // 统计指定一方当前在棋盘上的棋子数量
    int countPieces(char player) const;

    // 阶段 2：将 6x6 棋盘状态、行列标号与比分打包成 JSON，供图形前端绘制
    std::string toJson() const;
};

#endif // OTHELLO_GAME_H
