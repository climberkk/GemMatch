#include "A.h"
#include<iostream>
#include<cstdlib>
#include<ctime>
using namespace std;

int main() {
    srand((unsigned int)time(nullptr));

    int** graph = new int* [Max];

    for (int i = 0; i < Max; i++) {
        graph[i] = new int[Max];
    }

    InitGraph(graph);

    for (int i = 0; i < Max; i++) {
        for (int j = 0; j < Max; j++) {
            cout << graph[i][j] << " ";
        }
        cout << endl;
    }
    cout << "存在三连：" << (FindMatch(graph) ? "是" : "否") << endl;
    cout << "存在有效交换：" << (HasMove(graph) ? "是" : "否") << endl;

    for (int i = 0; i < Max; i++) {
        delete[] graph[i];
    }

    delete[] graph;

    return 0;
}
