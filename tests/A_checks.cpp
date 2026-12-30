#undef NDEBUG
#include "../A.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>

int grid[Max][Max], *board[Max];
bool flags[Max][Max], *mark[Max];

void check(int expected, int cells) {
    int before[Max][Max];
    memcpy(before, grid, sizeof grid);
    assert(FindGroups(board, mark) == expected);
    assert(FindMatch(board) == (expected > 0));
    assert(memcmp(before, grid, sizeof grid) == 0);
    int total = 0;
    for (int i = 0; i < Max; i++) {
        for (int j = 0; j < Max; j++) {
            total += flags[i][j];
        }
    }
    assert(total == cells);
}

int main() {
    for (int i = 0; i < Max; i++) {
        board[i] = grid[i];
        mark[i] = flags[i];
    }
    check(0, 0);
    grid[0][0] = grid[0][1] = grid[1][0] = 1;
    check(0, 0);
    grid[0][2] = 1;
    check(1, 3);
    assert(!flags[1][0]);
    grid[2][0] = 1;
    check(1, 5);
    grid[1][1] = grid[1][2] = grid[1][3] = 2;
    check(2, 8);
    grid[7][5] = grid[7][6] = grid[7][7] = 1;
    check(3, 11);
    memset(grid, 0, sizeof grid);
    for (int i = 1; i <= 5; i++) {
        grid[3][i] = grid[i][3] = 3;
    }
    check(1, 9);
    for (auto &row : grid) {
        for (int &x : row) {
            x = 2;
        }
    }
    check(1, 64);
    memset(grid, 0, sizeof grid);
    check(0, 0);
    srand(42);
    int low = 64, high = 0;
    for (int n = 0; n < 10000; n++) {
        InitGraph(board);
        check(0, 0);
        int before[Max][Max];
        memcpy(before, grid, sizeof grid);
        assert(HasMove(board));
        assert(memcmp(before, grid, sizeof grid) == 0);
        int count[Kind+1] = {};
        for (auto &row : grid) {
            for (int x : row) {
                assert(x >= 1 && x <= Kind);
                count[x]++;
            }
        }
        for (int k = 1; k <= Kind; k++) {
            assert(count[k] >= 6 && count[k] <= 16);
            if (low > count[k]) low = count[k];
            if (high < count[k]) high = count[k];
        }
    }
    printf("PASS 9 cases + 10000 boards, min=%d max=%d\n", low, high);
}
