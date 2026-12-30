#include "final_pro.h"
#include <cstdlib>
//实现宝石消除算法
void eliminate(int** graph, bool mark[Max][Max], RoundEvent& event){
    event.eliminateCount = 0;
    for(int i=0;i<Max;i++){
        for(int j=0;j<Max;j++){
            if(mark[i][j] && graph[i][j] != EMPTY){
                // 清空格子前，先保存原来的坐标和宝石编号。
                int k = event.eliminateCount;
                event.eliminated[k] = {i, j, graph[i][j]};
                event.eliminateCount++;
                graph[i][j]=EMPTY;
            }
        }
    }
}
// 每列从底向上压实，读写指针保持相对顺序。只记录实际发生的移动。
void drop(int** graph, RoundEvent& event) {
    event.dropCount = 0;
    for (int c = 0; c < Max; ++c) {
        int dest = Max - 1;
        for (int r = Max - 1; r >= 0; --r) {
            int kind = graph[r][c];
            if (kind == EMPTY)
                continue;
            if (r != dest) {
                event.dropped[event.dropCount++] = {r, c, dest, c, kind};
                graph[dest][c] = kind;
                graph[r][c] = EMPTY;
            }
            --dest;
        }
    }
}

// 在未达数量上限的种类中随机选择，仍然允许补位产生新连锁。
static int randomGem(const int count[]) {
    static_assert(Kind * MaxPerKind >= Max * Max);
    int choices[Kind], size = 0;
    for (int k = 1; k <= Kind; ++k)
        if (count[k] < MaxPerKind)
            choices[size++] = k;
    return choices[rand() % size];
}

// 宝石补位算法
void fill(int** graph, RoundEvent& event)
{
    // 初始化补位数量
    event.spawnCount = 0;

    // 记录每一列的空位数量
    int emptyCount[Max] = {};
    int count[Kind + 1] = {};

    // 统计每一列的空位数量
    for(int i = 0; i < Max; i++)
    {
        for(int j = 0; j < Max; j++)
        {
            if(graph[i][j] == EMPTY)
            {
                emptyCount[j]++;
            } else {
                ++count[graph[i][j]];
            }
        }
    }

    // 遍历整个棋盘
    for(int i = 0; i < Max; i++)
    {
        for(int j = 0; j < Max; j++)
        {
            // 如果当前位置为空，则随机生成宝石
            if(graph[i][j] == EMPTY)
            {
                graph[i][j] = randomGem(count);
                ++count[graph[i][j]];

                // 记录新生成宝石的移动信息
                int k = event.spawnCount;
                event.spawned[k] = {i - emptyCount[j], j, i, j, graph[i][j]};

                // 补位数量增加
                event.spawnCount++;
            }
        }
    }
}
//计算本轮消除得分
int calculate(int** graph, bool mark[Max][Max],int combo){
    //初始化分数为0
    int scores=0;
    for(int i=0;i<Max;i++){
        for(int j=0;j<Max;j++){
            //判断当前位置是否需要消除
            if(mark[i][j]){
                scores+=gems::baseScore[graph[i][j]];
            }
        }
    }
    return scores*combo;
}
//宝石连续消除算法
void chain(int **graph,GameData& data){
    data.rounds.clear();
    //定义一个二维数组，将所有元素标记为false
    bool mark[Max][Max]={};
    // rows 指向 mark 的各行，FindMatch 写入的标记可直接用 mark 读取。
    bool* rows[Max];
    for(int i=0; i<Max; i++){
        rows[i] = mark[i];
    }
    //combo表示一次交换引起消除的轮数,从而实现得分倍率
    int combo=1;
    //当有满足消除条件的宝石时执行消除,下落，补位操作
    while (int groups = FindGroups(graph, rows)) {
        // 每轮从一条空记录开始。
        RoundEvent event{};
        event.groups = groups;
        event.combo = combo;
        event.scoreAdded = calculate(graph, mark, combo);
        data.score += event.scoreAdded;
        //消除宝石
        eliminate(graph, mark, event);
        //宝石下落
        drop(graph, event);
        //随机补位
        fill(graph, event);
        // 本轮结束后，将记录复制到动态数组末尾。
        data.rounds.push_back(event);
        //连锁次数增加
        combo++;
    }
}
// 判断游戏胜负
void checkState(GameData& data)
{
    // 优先判断是否达到目标分数
    if(data.score >= data.targetScore)
    {
        data.state = Win;
    }
    // 分数未达标且剩余步数耗尽
    else if(data.steps <= 0)
    {
        data.state = Lose;
    }
    // 游戏继续
    else
    {
        data.state = Playing;
    }
}
// 处理玩家的一次交换操作
bool processMove(int** graph, int x1, int y1,
                 int x2, int y2, GameData& data)
{
    // 无效操作不产生动画，避免界面重复播放上次的记录。
    if (data.state != Playing || data.steps <= 0 ||
        !Isnum(x1) || !Isnum(y1) || !Isnum(x2) || !Isnum(y2) ||
        !Isneighbor(x1, y1, x2, y2))
    {
        data.rounds.clear();
        return false;
    }

    // 每次玩家发起相邻交换只扣一步。提示和死局检测直接调用 Swap，不计步。
    data.steps--;
    if (!Swap(graph, x1, y1, x2, y2)) {
        data.rounds.clear();
        checkState(data);
        return false;
    }

    // 执行连锁消除并累计得分
    chain(graph, data);

    // 所有连锁结束后判断游戏胜负
    checkState(data);

    return true;
}
// 加载关卡,设置不同的关卡参数
bool loadLevel(int level, GameData& data)
{
    // 根据关卡设置剩余步数和目标分数
    if (level < 1 || level > gems::levelCount)
        return false;
    const auto spec = gems::levels[level - 1];
    data.steps = spec.steps;
    data.targetScore = spec.target;

    // 更新当前关卡
    data.level = level;

    // 重置当前分数
    data.score = 0;
    data.rounds.clear();

    // 恢复游戏进行状态
    data.state = Playing;

    return true;
}
// 重置游戏
bool resetGame(int** graph, int level, GameData& data)
{
    // 加载关卡参数
    if(!loadLevel(level, data))
    {
        return false;
    }

    // 调用组员1的函数重新初始化棋盘
    InitGraph(graph);

    return true;
}
