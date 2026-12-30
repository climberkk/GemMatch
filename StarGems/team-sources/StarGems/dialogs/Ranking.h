#pragma once
#include <QString>
class QWidget;

namespace gems {
// 固定长度顺序表。每个名次保存一局，同一昵称可上榜多次。
struct Entry {
    QString name;
    int score = 0;
    int steps = 0;
};
struct Ranking {
    static constexpr int limit = 10;
    Entry rows[limit];
    int count = 0;
    int insert(QString name, int score, int steps);
    bool load(const QString &path, bool legacy = false);
    bool save(const QString &path) const;
};

struct State;
// 仅传入正式关卡结算状态时允许提交通关成绩。
bool showRanking(QWidget *parent, int level, const State *result, QString &player);
}
