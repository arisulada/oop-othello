/**
 * 文件名：OthelloGame.cpp
 * 作用：实现黑白棋核心类 OthelloGame 的全部游戏逻辑与 AI 评分算法
 */
#include "OthelloGame.h"
#include <algorithm>
#include <limits>
#include <sstream>

using namespace std;

/**
 * 6×6 黑白棋位置战略权重表（用于 AI 评估局面优劣）：
 * - 四个角 (+12)：靠两条边，一旦占领永远不会被对手夹住翻转，价值最高；
 * - 近角斜对格 (-6)：落在这里很容易帮对手搭桥抢角，属于典型危险格；
 * - 邻角边格 (-3)：同样存在被对手顺势抢角的风险；
 * - 其余外边格 (+3) 与中心格 (+2)：站位相对稳定，控制力较强。
 */
static const int WEIGHT[BOARD_SIZE][BOARD_SIZE] = {
    { 12, -3,  3,  3, -3, 12 },
    { -3, -6,  1,  1, -6, -3 },
    {  3,  1,  2,  2,  1,  3 },
    {  3,  1,  2,  2,  1,  3 },
    { -3, -6,  1,  1, -6, -3 },
    { 12, -3,  3,  3, -3, 12 }
};

// 构造函数：对象一创建就自动摆好开局棋盘
OthelloGame::OthelloGame() { reset(); }

// 重置 6×6 棋盘到开局初始状态
void OthelloGame::reset() {
    // 第一步：清空全部 36 个格子与上次翻转标记
    for (int r = 0; r < BOARD_SIZE; ++r)
        for (int c = 0; c < BOARD_SIZE; ++c) {
            board[r][c] = EMPTY;
            flippedMask[r][c] = false;
        }

    // 第二步：在正中央 4 格交叉摆上 2 黑 2 白（C3=O, C4=X, D3=X, D4=O）
    int m = BOARD_SIZE / 2; // 6 / 2 = 3，中心四格下标为 (2,2)、(2,3)、(3,2)、(3,3)
    board[m - 1][m - 1] = COMPUTER;
    board[m - 1][m]     = PLAYER;
    board[m][m - 1]     = PLAYER;
    board[m][m]         = COMPUTER;

    // 清除最近落子记录
    lastRow = lastCol = -1;
}

// 检查行列下标是否未越界
bool OthelloGame::inBounds(int r, int c) const {
    return r >= 0 && r < BOARD_SIZE && c >= 0 && c < BOARD_SIZE;
}

// 把内部下标转成可读坐标：行 0..5 -> 'A'..'F'，列 0..5 -> '1'..'6'
string OthelloGame::coordStr(int r, int c) {
    string s(2, ' ');
    s[0] = static_cast<char>('A' + r);
    s[1] = static_cast<char>('1' + c);
    return s;
}

// 统计棋盘上等于指定字符 p 的格子数量
int OthelloGame::count(char p) const {
    int n = 0;
    for (int r = 0; r < BOARD_SIZE; ++r)
        for (int c = 0; c < BOARD_SIZE; ++c)
            if (board[r][c] == p) ++n;
    return n;
}

// 若棋盘上不再有任何空位 '.'，说明 36 格已满
bool OthelloGame::isFull() const {
    return count(EMPTY) == 0;
}

/**
 * 单方向“夹心饼干”检测：
 * 判断 p 落在 (r, c) 后，沿方向 (dr, dc) 能否夹住至少 1 枚对手棋子。
 */
bool OthelloGame::canFlipDir(int r, int c, int dr, int dc, char p) const {
    char opp = opponent(p);
    int nr = r + dr, nc = c + dc;

    // 第一步必须留在棋盘内，且紧邻的必须是对手棋子
    if (!inBounds(nr, nc) || board[nr][nc] != opp) return false;

    // 沿着该方向继续前进，跳过一整串连续的对手棋子
    while (inBounds(nr, nc) && board[nr][nc] == opp) {
        nr += dr;
        nc += dc;
    }

    // 停下后如果未越界且正好撞上己方棋子 p，说明成功首尾夹住对手棋子
    return inBounds(nr, nc) && board[nr][nc] == p;
}

// 判断 (r, c) 对玩家 p 而言是否为合法走法
bool OthelloGame::isValidMove(int r, int c, char p) const {
    // 越界或者该格已经有棋子，直接判定无效
    if (!inBounds(r, c) || board[r][c] != EMPTY) return false;

    // 依次扫描 8 个方向，只要任意一个方向可以夹吃对手棋子即为有效走法
    for (int d = 0; d < 8; ++d)
        if (canFlipDir(r, c, DR[d], DC[d], p)) return true;

    return false;
}

// 遍历 6×6 棋盘，计算出玩家 p 的全部有效走法并统计总数
int OthelloGame::findValidMoves(char p, bool valid[BOARD_SIZE][BOARD_SIZE]) const {
    int total = 0;
    for (int r = 0; r < BOARD_SIZE; ++r)
        for (int c = 0; c < BOARD_SIZE; ++c) {
            valid[r][c] = isValidMove(r, c, p);
            if (valid[r][c]) ++total;
        }
    return total;
}

/**
 * 执行落子与 8 方向翻转：
 * 返回实际翻转的对手棋子数；若坐标非法则不改动棋盘并返回 0。
 */
int OthelloGame::makeMove(int r, int c, char p) {
    // 再次校验合法性，防止非法坐标破坏棋盘状态
    if (!isValidMove(r, c, p)) return 0;

    // 清空上一轮的翻转标记，准备记录本步新翻转的棋子
    for (int i = 0; i < BOARD_SIZE; ++i)
        for (int j = 0; j < BOARD_SIZE; ++j)
            flippedMask[i][j] = false;

    // 放上己方新棋子
    board[r][c] = p;
    char opp = opponent(p);
    int flipped = 0;

    // 依次检查 8 个方向，对每个能夹住对手的方向逐格翻色
    for (int d = 0; d < 8; ++d) {
        if (!canFlipDir(r, c, DR[d], DC[d], p)) continue;

        int nr = r + DR[d], nc = c + DC[d];
        while (board[nr][nc] == opp) {
            board[nr][nc] = p;          // 翻转为己方颜色
            flippedMask[nr][nc] = true; // 记下该格刚被翻转，前端据此播放 3D 翻子动画
            ++flipped;
            nr += DR[d];
            nc += DC[d];
        }
    }

    // 记录本次落子坐标，前端据此在新棋子中心画一个小金点
    lastRow = r;
    lastCol = c;
    return flipped;
}

/**
 * 静态棋面评估函数：
 * 站在 side 视角打分 = 每个己方子 (+2 + 位置权重) 之和 - 每个对手子 (+2 + 位置权重) 之和。
 */
int OthelloGame::evaluate(char side) const {
    char opp = opponent(side);
    int score = 0;
    for (int r = 0; r < BOARD_SIZE; ++r)
        for (int c = 0; c < BOARD_SIZE; ++c) {
            if (board[r][c] == side)     score += 2 + WEIGHT[r][c];
            else if (board[r][c] == opp) score -= 2 + WEIGHT[r][c];
        }
    return score;
}

/**
 * 计算机单步走法评分（1 步前瞻 Minimax 极小化极大思想）：
 * 1. 先拷贝一份临时棋盘 sim，在副本上模拟电脑走 (r, c)（不影响真实棋盘）；
 * 2. 再枚举人类对手在 sim 上的所有反击走法；
 * 3. 假设人类会走对电脑最不利的最强反击，取电脑剩余的最低分作为该步的“保底得分”。
 */
int OthelloGame::calcMoveScore(int r, int c, char ai) const {
    // 因为成员变量全是固定数组和基本类型，*this 赋值会安全深拷贝整份棋盘
    OthelloGame sim = *this;
    sim.makeMove(r, c, ai);

    char human = opponent(ai);
    bool oppMoves[BOARD_SIZE][BOARD_SIZE];

    // 若这步能让对手完全无子可下（被迫跳过回合），是非常大的优势，额外加 15 分
    if (sim.findValidMoves(human, oppMoves) == 0) {
        return sim.evaluate(ai) + 15;
    }

    // 遍历人类的每一种合法反击，找出令电脑得分最低的最坏情况
    int worst = numeric_limits<int>::max();
    for (int i = 0; i < BOARD_SIZE; ++i)
        for (int j = 0; j < BOARD_SIZE; ++j) {
            if (!oppMoves[i][j]) continue;
            OthelloGame reply = sim;
            reply.makeMove(i, j, human);
            worst = min(worst, reply.evaluate(ai));
        }
    return worst;
}

/**
 * 计算计算机所有有效走法的得分，并选出得分最高的“最佳走法”。
 * 返回值：true 表示找到至少 1 步有效走法；false 表示计算机无子可下。
 */
bool OthelloGame::getBestMove(char ai, int& bestR, int& bestC, int& bestScore,
                              vector<MoveScore>& candidates) const {
    candidates.clear();
    bool valid[BOARD_SIZE][BOARD_SIZE];
    if (findValidMoves(ai, valid) == 0) return false;

    // 逐一为每个合法候选格计算前瞻得分
    for (int r = 0; r < BOARD_SIZE; ++r)
        for (int c = 0; c < BOARD_SIZE; ++c)
            if (valid[r][c]) {
                MoveScore ms = {r, c, calcMoveScore(r, c, ai)};
                candidates.push_back(ms);
            }

    // 按得分从高到低排序，第 0 个即为最高分的最佳走法
    sort(candidates.begin(), candidates.end(),
         [](const MoveScore& a, const MoveScore& b) { return a.score > b.score; });

    bestR = candidates[0].row;
    bestC = candidates[0].col;
    bestScore = candidates[0].score;
    return true;
}

/**
 * 将当前棋局打包为精简 JSON 字符串，供浏览器图形前端渲染：
 * - turn / gameOver / playerCount / computerCount / lastRow / lastCol
 * - board：6 行长度为 6 的字符串（如 "..OX.."）
 * - flipped：刚翻转的格子坐标数组 [[r,c], ...]
 * - playerMoves：玩家所有有效走法 [[r,c], ...]
 * - aiMoves：仅在轮到电脑时填充，按得分降序排列的候选走法列表（供评分透视使用）
 */
string OthelloGame::toJson(char turn, bool gameOver, const string& msg) const {
    bool pValid[BOARD_SIZE][BOARD_SIZE];
    findValidMoves(PLAYER, pValid);

    int br = -1, bc = -1, bs = 0;
    vector<MoveScore> aiMoves;
    if (!gameOver && turn == COMPUTER) {
        getBestMove(COMPUTER, br, bc, bs, aiMoves);
    }

    ostringstream o;
    o << "{\"turn\":\"" << turn << "\",\"gameOver\":" << (gameOver ? "true" : "false")
      << ",\"playerCount\":" << count(PLAYER) << ",\"computerCount\":" << count(COMPUTER)
      << ",\"lastRow\":" << lastRow << ",\"lastCol\":" << lastCol << ",\"board\":[";

    // 输出 6 行棋盘字符
    for (int r = 0; r < BOARD_SIZE; ++r) {
        if (r) o << ",";
        o << "\"";
        for (int c = 0; c < BOARD_SIZE; ++c) o << board[r][c];
        o << "\"";
    }

    // 输出最近一次翻转的格子坐标
    o << "],\"flipped\":[";
    bool first = true;
    for (int r = 0; r < BOARD_SIZE; ++r)
        for (int c = 0; c < BOARD_SIZE; ++c)
            if (flippedMask[r][c]) {
                if (!first) o << ",";
                first = false;
                o << "[" << r << "," << c << "]";
            }

    // 输出玩家全部有效走法坐标
    o << "],\"playerMoves\":[";
    first = true;
    for (int r = 0; r < BOARD_SIZE; ++r)
        for (int c = 0; c < BOARD_SIZE; ++c)
            if (pValid[r][c]) {
                if (!first) o << ",";
                first = false;
                o << "[" << r << "," << c << "]";
            }

    // 输出计算机候选走法与得分（第 0 项为最佳走法）
    o << "],\"aiMoves\":[";
    for (size_t i = 0; i < aiMoves.size(); ++i) {
        if (i) o << ",";
        o << "{\"r\":" << aiMoves[i].row << ",\"c\":" << aiMoves[i].col
          << ",\"coord\":\"" << coordStr(aiMoves[i].row, aiMoves[i].col)
          << "\",\"score\":" << aiMoves[i].score << "}";
    }

    o << "],\"msg\":\"" << msg << "\"}";
    return o.str();
}
