#pragma once

const int Max = 8;
const int Kind = 6;
constexpr int MaxPerKind = 16;

// 主程序分配和释放棋盘。0 为空位，1～6 为宝石，坐标按行、列传入。
void InitGraph(int** graph);

// 不传 mark 时只判断有无三连。传入 8 行有效的行指针时，先清空再标记全部消除位置。
bool FindMatch(int** graph, bool** mark = nullptr);

bool Isnum(int num);
// 传入合法坐标，判断上下左右相邻。
bool Isneighbor(int num1_i, int num1_j, int num2_i, int num2_j);

// 以下两个函数在棋盘填满且没有待消除的三连时调用。
// 交换成功保留结果，失败自动还原。
bool Swap(int* const* graph, int num1_i, int num1_j, int num2_i, int num2_j);
// 检测是否还有有效交换，返回时棋盘不变。
bool HasMove(int** graph);
// 在稳定棋盘中查找一对有效交换，查找完成后棋盘保持原样。
bool FindMove(int* const* graph, int& r, int& c, int& toR, int& toC);

// 输出全部可消除位置，返回同色、上下左右相连的消除组合数。
int FindGroups(int** graph, bool** mark);
