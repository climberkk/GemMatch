#include "A.h"
#include <cstdlib>
#include <utility>
using namespace std;

// 判断是否存在可以消除的宝石
bool FindMatch(int** graph, bool** mark) {
    bool found = false;

    if (mark != nullptr) {
        for (int i = 0; i < Max; i++) {
            for (int j = 0; j < Max; j++) {
                mark[i][j] = false;
            }
        }
    }

    // 横向检测
    for (int i = 0; i < Max; i++) {
        for (int j = 0; j < Max - 2; j++) {
            if (graph[i][j] != 0 &&
                graph[i][j] == graph[i][j + 1] &&
                graph[i][j] == graph[i][j + 2]) {

                if (mark == nullptr) {
                    return true;
                }
                else {
                    found = true;

                    mark[i][j] = true;
                    mark[i][j + 1] = true;
                    mark[i][j + 2] = true;
                }
            }
        }
    }

    // 纵向检测
    for (int i = 0; i < Max; i++) {
        for (int j = 0; j < Max - 2; j++) {
            if (graph[j][i] != 0 &&
                graph[j][i] == graph[j + 1][i] &&
                graph[j][i] == graph[j + 2][i]) {

                if (mark == nullptr) {
                    return true;
                }
                else {
                    found = true;

                    mark[j][i] = true;
                    mark[j + 1][i] = true;
                    mark[j + 2][i] = true;
                }
            }
        }
    }

    return found;
}

// 判断坐标是否合法
bool Isnum(int num) {
    if (num >= 0 && num < Max) {
        return true;
    }
    return false;
}

// 判断两个位置是否相邻
bool Isneighbor(int num1_i, int num1_j, int num2_i, int num2_j) {
    if (num1_i == num2_i) {
        if (num1_j == num2_j + 1) {
            return true;
        }
        if (num1_j == num2_j - 1) {
            return true;
        }
    }

    if (num1_j == num2_j) {
        if (num1_i == num2_i + 1) {
            return true;
        }
        if (num1_i == num2_i - 1) {
            return true;
        }
    }

    return false;
}

// 稳定棋盘上，新三连必经过一个交换端点。每个方向至多检查两格。
static bool matchAt(int* const* graph, int r, int c) {
    int kind = graph[r][c];
    if (!kind)
        return false;
    auto count = [&](int dr, int dc) {
        int n = 0;
        for (int i = 1; i <= 2; ++i) {
            int x = r + i * dr, y = c + i * dc;
            if (!Isnum(x) || !Isnum(y) || graph[x][y] != kind)
                break;
            ++n;
        }
        return n;
    };
    return count(-1, 0) + count(1, 0) >= 2 || count(0, -1) + count(0, 1) >= 2;
}

bool Swap(int* const* graph, int r, int c, int x, int y) {
    if (!Isnum(r) || !Isnum(c) || !Isnum(x) || !Isnum(y) ||
        !Isneighbor(r, c, x, y) || graph[r][c] == graph[x][y])
        return false;
    std::swap(graph[r][c], graph[x][y]);
    if (matchAt(graph, r, c) || matchAt(graph, x, y))
        return true;
    std::swap(graph[r][c], graph[x][y]);
    return false;
}

bool FindMove(int* const* graph, int& r, int& c, int& toR, int& toC) {
    for (int i = 0; i < Max; ++i) {
        for (int j = 0; j < Max; ++j) {
            // 每条无向边只试一次，优先向下，再向右。
            for (int k = 0; k < 2; ++k) {
                int x = i + 1 - k, y = j + k;
                if (!Swap(graph, i, j, x, y))
                    continue;
                std::swap(graph[i][j], graph[x][y]);
                r = i;
                c = j;
                toR = x;
                toC = y;
                return true;
            }
        }
    }
    return false;
}

bool HasMove(int** graph) {
    int r, c, x, y;
    return FindMove(graph, r, c, x, y);
}

// 先找直线三连，再在候选格组成的图中进行广度优先搜索。
int FindGroups(int** graph, bool** mark) {
    bool matched[Max][Max];
    bool* rows[Max];
    for (int i = 0; i < Max; i++) {
        rows[i] = matched[i];
        for (int j = 0; j < Max; j++) {
            mark[i][j] = false;
        }
    }
    if (!FindMatch(graph, rows)) {
        return 0;
    }

    struct Position {
        int row, col;
    };
    Position queue[Max * Max];
    const int dr[4] = {-1, 1, 0, 0};
    const int dc[4] = {0, 0, -1, 1};
    int groups = 0;
    for (int i = 0; i < Max; i++) {
        for (int j = 0; j < Max; j++) {
            if (!matched[i][j] || mark[i][j]) {
                continue;
            }
            groups++;
            int front = 0, rear = 0;
            queue[rear++] = {i, j};
            mark[i][j] = true;
            while (front < rear) {
                Position p = queue[front++];
                for (int k = 0; k < 4; k++) {
                    int r = p.row + dr[k];
                    int c = p.col + dc[k];
                    if (Isnum(r) && Isnum(c) && matched[r][c] &&
                        !mark[r][c] && graph[r][c] == graph[i][j]) {
                        mark[r][c] = true;
                        queue[rear++] = {r, c};
                    }
                }
            }
        }
    }
    return groups;
}

// 初始棋盘每种宝石至少 6 颗，最多 16 颗。
void InitGraph(int** graph) {
    while (true) {
        int count[Kind + 1] = {};
        for (int i = 0; i < Max; i++) {
            for (int j = 0; j < Max; j++) {
                graph[i][j] = rand() % Kind + 1;
                count[graph[i][j]]++;
            }
        }
        bool balanced = true;
        for (int k = 1; k <= Kind; k++) {
            if (count[k] < 6 || count[k] > MaxPerKind) {
                balanced = false;
                break;
            }
        }
        if (balanced && !FindMatch(graph) && HasMove(graph)) {
            return;
        }
    }
}
