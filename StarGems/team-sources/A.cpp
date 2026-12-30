#include "A.h"
#include<cstdlib>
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

// 交换
bool Swap(int** graph, int num1_i, int num1_j, int num2_i, int num2_j) {
    // 检查
    if (Isnum(num1_i) && Isnum(num1_j) &&
        Isnum(num2_i) && Isnum(num2_j)) {

        if (Isneighbor(num1_i, num1_j, num2_i, num2_j)) {

            // 交换
            int temp;
            temp = graph[num1_i][num1_j];
            graph[num1_i][num1_j] = graph[num2_i][num2_j];
            graph[num2_i][num2_j] = temp;

            // 成功
            if (FindMatch(graph)) {
                return true;
            }

            // 失败，还原
            else {
                temp = graph[num1_i][num1_j];
                graph[num1_i][num1_j] = graph[num2_i][num2_j];
                graph[num2_i][num2_j] = temp;
            }
        }
    }

    return false;
}
//死局检测
bool HasMove(int** graph) {
    int temp;
    for (int i = 0; i < Max-1; i++) {
        for (int j = 0; j < Max; j++) {
            if (Swap(graph, i, j, i + 1, j)) {
                temp = graph[i][j];
                graph[i][j] = graph[i + 1][j];
                graph[i + 1][j] = temp;
                return true;
            }
        }
    }
    for (int i = 0; i < Max - 1; i++) {
        for (int j = 0; j < Max; j++) {
            if (Swap(graph, j, i, j, i + 1)) {
                temp = graph[j][i];
                graph[j][i] = graph[j][i + 1];
                graph[j][i + 1] = temp;
                return true;
            }
        }
    }
    return false;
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
            if (count[k] < 6 || count[k] > 16) {
                balanced = false;
                break;
            }
        }
        if (balanced && !FindMatch(graph) && HasMove(graph)) {
            return;
        }
    }
}
