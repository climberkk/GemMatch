#include "Ranking.h"
#include "ui_rankdialog.h"
#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLineEdit>
#include <QSaveFile>
#include <QStandardPaths>
#include <QTabBar>

namespace gems {
// 返回名次，0 表示未进入前十，-1 表示输入不合法。
int Ranking::insert(QString name, int score) {
    name = name.trimmed();
    if (name.isEmpty() || name.size() > 12 || score < 0)
        return -1;
    for (int i = 0; i < name.size(); ++i)
        if (name[i].category() == QChar::Other_Control)
            return -1;

    int pos = 0;
    // 跳过所有同分玩家，保证先提交者排在前面。
    while (pos < count && rows[pos].score >= score)
        ++pos;
    if (pos == limit)
        return 0;
    if (count < limit)
        ++count;
    // 从后往前挪动，满表时自然淘汰最后一名。
    for (int i = count - 1; i > pos; --i)
        rows[i] = rows[i - 1];
    rows[pos] = {name, score};
    return pos + 1;
}

bool Ranking::load(const QString &path) {
    QFile file(path);
    Ranking temp;
    if (file.exists()) {
        if (!file.open(QIODevice::ReadOnly) || file.size() > 65536)
            return false;
        QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
        if (!doc.isArray() || doc.array().size() > limit)
            return false;
        QJsonArray list = doc.array();
        for (int i = 0; i < list.size(); ++i) {
            QJsonObject item = list[i].toObject();
            if (temp.insert(item["name"].toString(), item["score"].toInt(-1)) < 1)
                return false;
        }
    }
    // 全部验证通过才替换原数据。
    *this = temp;
    return true;
}

bool Ranking::save(const QString &path) const {
    QJsonArray list;
    for (int i = 0; i < count; ++i) {
        QJsonObject item;
        item["name"] = rows[i].name;
        item["score"] = rows[i].score;
        list.append(item);
    }
    // 先写临时文件，写完后再替换旧榜单。
    QSaveFile file(path);
    QByteArray data = QJsonDocument(list).toJson();
    return QDir().mkpath(QFileInfo(path).absolutePath()) &&
           file.open(QIODevice::WriteOnly) && file.write(data) == data.size() && file.commit();
}

static void display(QTableWidget *table, const Ranking &list) {
    table->setRowCount(list.count);
    for (int i = 0; i < list.count; ++i) {
        QString cells[3] = {QString::number(i+1), list.rows[i].name, QString::number(list.rows[i].score)};
        for (int j = 0; j < 3; ++j) {
            QTableWidgetItem *item = new QTableWidgetItem(cells[j]);
            item->setTextAlignment(Qt::AlignCenter);
            table->setItem(i, j, item);
        }
    }
}

bool showRanking(QWidget *parent, int level, int score, QString &player) {
    // 测试时指定临时目录，避免触碰玩家成绩。
    QString dir = qEnvironmentVariable("GEM_SCORE_DIR");
    if (dir.isEmpty())
        dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    // 每关一个文件。旧版 scores.json 没有记录关卡，保留原文件但不再读取。
    auto pathOf = [&](int n) { return QDir(dir).filePath(QString("scores-level%1.json").arg(n)); };

    QDialog dialog(parent);
    Ui::RankDialog ui;
    ui.setupUi(&dialog);
    dialog.resize(480, 580);
    ui.scores->setEditTriggers(QAbstractItemView::NoEditTriggers);
    ui.scores->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    ui.scores->verticalHeader()->setDefaultSectionSize(30);
    ui.primary->setText("返回");
    QObject::connect(ui.primary, &QPushButton::clicked, &dialog, &QDialog::accept);

    QTabBar tabs;
    tabs.setObjectName("levels");
    tabs.setDrawBase(false);
    for (int i = 1; i <= Ranking::levels; ++i)
        tabs.addTab(QString("第 %1 关").arg(i));
    QLineEdit name(player);
    name.setObjectName("nickname");
    name.setMaxLength(12);
    name.setPlaceholderText("输入昵称（最多 12 个字符）");
    QPushButton submit("提交本局成绩");
    submit.setObjectName("submit");
    ui.content->insertWidget(1, &tabs);
    ui.content->insertWidget(3, &name);
    ui.content->insertWidget(4, &submit);

    bool submitted = false;
    const QString prompt = QString("本局 %1 分   ·   同分按提交顺序排名").arg(score);
    // 切换关卡时重新读取该关文件。只有本局所在的关卡显示提交栏。
    auto showLevel = [&](int n) {
        Ranking list;
        const bool ok = list.load(pathOf(n));
        const bool form = ok && score >= 0 && !submitted && n == level;
        display(ui.scores, list);
        name.setVisible(form);
        submit.setVisible(form);
        ui.content->invalidate();
        ui.content->activate(); // 收起提交栏后立即让表格填满空位
        submit.setDefault(form);
        ui.primary->setDefault(!form);
        if (!ok)
            ui.subtitle->setText("无法读取成绩，已保留原文件");
        else if (form)
            ui.subtitle->setText(prompt);
        else
            ui.subtitle->setText(list.count ? "只收录通关成绩   /   TOP 10" : "暂无成绩，通过本关后可提交");
    };
    QObject::connect(&tabs, &QTabBar::currentChanged, &dialog, [&](int i) { showLevel(i + 1); });
    QObject::connect(&name, &QLineEdit::textChanged, &dialog, [&]() { ui.subtitle->setText(prompt); });
    // 只在确认时写盘，取消后仍可回到结算页重新提交。
    QObject::connect(&submit, &QPushButton::clicked, &dialog, [&]() {
        if (submitted)
            return;
        Ranking latest;
        if (!latest.load(pathOf(level))) {
            ui.subtitle->setText("读取失败，未修改原文件");
            return;
        }
        int position = latest.insert(name.text(), score);
        if (position < 0) {
            ui.subtitle->setText("请输入有效昵称");
            return;
        }
        if (position > 0 && !latest.save(pathOf(level))) {
            ui.subtitle->setText("保存失败，请检查文件权限后重试");
            return;
        }
        player = name.text().trimmed();
        submitted = true;
        showLevel(level);
        ui.subtitle->setText(position ? QString("本局 %1 分   ·   本关排名第 %2").arg(score).arg(position)
                                      : "本局未进入本关前十，继续加油");
    });
    tabs.setCurrentIndex(level - 1);
    showLevel(level);
    if (name.isVisibleTo(&dialog))
        name.setFocus();
    dialog.exec();
    return submitted;
}
}
