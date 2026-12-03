/**
 * 文件名：OthelloGame.h
 * 作用：声明黑白棋（6×6）核心游戏类 OthelloGame 及基础常量
 * 架构角色：相当于“菜单与岗位说明书”，对外暴露所有游戏操作接口，
 *           内部棋盘数据私有化（private），体现面向对象的封装思想。
 */
#ifndef OTHELLO_GAME_H
#define OTHELLO_GAME_H

#include <string>
#include <vector>

// ================= 基础常量定义 =================
const int BOARD_SIZE = 6;   // 棋盘边长（题目要求 6×6 偶数边正方形）
const char EMPTY = '.';     // 空位标记
const char PLAYER = 'X';    // 人类玩家（黑棋，先手）
const char COMPUTER = 'O';  // 计算机 AI（白棋，后手）

// 8 个搜索方向的行列步进增量（依次为：左上、上、右上、左、右、左下、下、右下）
// 通过循环 d = 0..7 即可统一扫描所有 8 个方向，避免重复写 8 段代码
const int DR[8] = {-1, -1, -1,  0, 0,  1, 1, 1};
const int DC[8] = {-1,  0,  1, -1, 1, -1, 0, 1};

// 计算机候选走法的评分结构体
struct MoveScore {
    int row;    // 候选落子行下标（0~5 对应 A~F）
    int col;    // 候选落子列下标（0~5 对应 1~6）
    int score;  // 该步走法的综合评估得分（越高越好）
};

// ================= 黑白棋核心类 =================
class OthelloGame {
private:
    char board[BOARD_SIZE][BOARD_SIZE];       // 6×6 棋盘二维数组，保存每个格子的棋子状态
    int lastRow;                              // 最近一次落子的行下标（-1 表示尚未落子）
    int lastCol;                              // 最近一次落子的列下标（-1 表示尚未落子）
    bool flippedMask[BOARD_SIZE][BOARD_SIZE]; // 标记最近一次落子翻转了哪些格子，供前端播翻转动画

    // 内部辅助：判断坐标 (r, c) 是否在 0 ~ BOARD_SIZE-1 合法范围内
    bool inBounds(int r, int c) const;

    // 内部辅助：检查玩家 p 落在 (r, c) 时，沿单个方向 (dr, dc) 能否把对手棋子“夹在中间”
    bool canFlipDir(int r, int c, int dr, int dc, char p) const;

public:
    // 构造函数：创建对象时自动调用 reset() 初始化开局棋盘
    OthelloGame();

    // 重置棋盘：清空 36 个格子，并在正中央交叉放好 2 黑 2 白初始棋子
    void reset();

    // 工具函数：返回对手棋子符号（黑棋 'X' <-> 白棋 'O'）
    static char opponent(char p) { return p == PLAYER ? COMPUTER : PLAYER; }

    // 工具函数：将数组下标 (r, c) 转成可读坐标字符串（例如 (2, 1) -> "C2"）
    static std::string coordStr(int r, int c);

    // 统计棋盘上指定符号 p（黑棋 / 白棋 / 空位）的数量
    int count(char p) const;

    // 判断 36 个格子是否已经全部放满棋子（终局条件之一）
    bool isFull() const;

    // 阶段 3：判断在 (r, c) 为玩家 p 落子是否为有效走法
    bool isValidMove(int r, int c, char p) const;

    // 阶段 3：扫描整个棋盘，找出玩家 p 的全部有效走法存入 valid 数组，并返回有效走法总数
    int findValidMoves(char p, bool valid[BOARD_SIZE][BOARD_SIZE]) const;

    // 阶段 4：执行落子，并沿 8 个方向翻转所有被夹住的对手棋子，返回本次翻转的棋子总数
    int makeMove(int r, int c, char p);

    // 阶段 5：对当前棋盘局面打分（综合棋子数量差 + 6×6 边角战略位置权重）
    int evaluate(char side) const;

    // 阶段 5：模拟电脑在 (r, c) 落子并预判人类下一手最强反击（1 步前瞻 Minimax），返回保底得分
    int calcMoveScore(int r, int c, char ai) const;

    // 阶段 5：评估电脑所有有效走法并按分数降序排序，输出最高分的最佳走法坐标及得分
    bool getBestMove(char ai, int& bestR, int& bestC, int& bestScore,
                     std::vector<MoveScore>& candidates) const;

    // 将当前棋盘、比分、有效走法、最近翻转与 AI 评分表序列化为 JSON，发给图形前端渲染
    std::string toJson(char turn, bool gameOver, const std::string& msg) const;
};

#endif // OTHELLO_GAME_H
