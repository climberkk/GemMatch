#pragma once
#include <QString>
class QWidget;

namespace gems {
// 固定长度顺序表。每个名次保存一局，同一昵称可上榜多次。
struct Entry {
    QString name;
    int score = 0;
};
struct Ranking {
    static constexpr int limit = 10;
    static constexpr int levels = 3; // 每关一张独立榜单
    Entry rows[limit];
    int count = 0;
    int insert(QString name, int score);
    bool load(const QString &path);
    bool save(const QString &path) const;
};

// 打开第 level 关的榜单，可切换查看其他关。score 为负时只查看，调用方只传入通关成绩。
// 返回 true 表示这一局已经成功提交。
bool showRanking(QWidget *parent, int level, int score, QString &player);
}
