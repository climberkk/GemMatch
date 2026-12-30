#ifndef FINAL_PRO_H
#define FINAL_PRO_H

#include "A.h"
#include "../common/Rules.h"
#include <vector>

constexpr int EMPTY = 0;
// 随机生成宝石
int randomGem();
//定义游戏状态
enum GameState
{
    Playing,    // 游戏进行中
    Win,        // 游戏胜利
    Lose        // 游戏失败
};

// 单颗宝石的消除记录
struct EliminateEvent
{
    int row;    // 行
    int col;    // 列
    int type;   // 宝石编号
};
// 单颗宝石的移动记录
struct MoveEvent
{
    int fromRow;    // 起始行
    int fromCol;    // 起始列
    int toRow;      // 目标行
    int toCol;      // 目标列
    int type;       // 宝石编号
};
// 每轮消除的动画记录
struct RoundEvent
{
    // 消除记录
    EliminateEvent eliminated[Max * Max];
    int eliminateCount = 0;

    // 下落记录
    MoveEvent dropped[Max * Max];
    int dropCount = 0;

    // 补位记录
    MoveEvent spawned[Max * Max];
    int spawnCount = 0;

    // 本轮得分
    int scoreAdded = 0;

    // 连锁轮次
    int groups = 0;
    int combo = 0;
};

// 游戏数据
struct GameData
{
    int score = 0;              // 当前分数
    int steps = gems::levels[0].steps;             // 剩余步数
    int targetScore = gems::levels[0].target;     // 目标分数
    int level = 1;              // 当前关卡
    GameState state = Playing;  // 当前游戏状态
    std::vector<RoundEvent> rounds;  // 最近一次操作的各轮记录，按消除顺序保存
};

// 宝石消除算法
void eliminate(int** graph, bool mark[Max][Max], RoundEvent& event);
//宝石下落算法
void drop(int **graph, RoundEvent& event);
//宝石补位算法
void fill(int** graph, RoundEvent& event);
// 各种宝石对应的分值
static_assert(std::size(gems::baseScore) == Kind + 1);
// 计算本轮消除得分
int calculate(int** graph, bool mark[Max][Max], int combo);
void chain(int** graph, GameData& data);
// 判断游戏胜负
void checkState(GameData& data);
// 处理玩家的一次交换操作
bool processMove(int** graph, int x1, int y1, int x2, int y2, GameData& data);
// 加载关卡,设置不同的关卡参数
bool loadLevel(int level, GameData& data);
// 重置游戏
bool resetGame(int** graph, int level, GameData& data);
#endif // FINAL_PRO_H
