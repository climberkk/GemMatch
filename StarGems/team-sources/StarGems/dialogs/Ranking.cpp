#include "Ranking.h"
#include "../../../common/Game.h"
#include <QComboBox>
#include <QLockFile>
#include "ui_rankdialog.h"
#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLineEdit>
#include <QSaveFile>
#include <QStandardPaths>

namespace gems {
// 返回名次，0 表示未进入前十，-1 表示输入不合法。
int Ranking::insert(QString name, int score, int steps) {
    name = name.trimmed();
    if (name.isEmpty() || name.size() > 12 || score < 0 || steps < 0)
        return -1;
    for (int i = 0; i < name.size(); ++i)
        if (name[i].category() == QChar::Other_Control)
            return -1;

    int pos = 0;
    // 分数、剩余步数都相同时保留提交顺序。
    while (pos < count && (rows[pos].score > score ||
           (rows[pos].score == score && rows[pos].steps >= steps)))
        ++pos;
    if (pos == limit)
        return 0;
    if (count < limit)
        ++count;
    // 从后往前挪动，满表时自然淘汰最后一名。
    for (int i = count - 1; i > pos; --i)
        rows[i] = rows[i - 1];
    rows[pos] = {name, score, steps};
    return pos + 1;
}

bool Ranking::load(const QString &path, bool legacy) {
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
            if (temp.insert(item["name"].toString(), item["score"].toInt(-1), legacy ? 0 : item["steps"].toInt(-1)) < 1)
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
        item["steps"] = rows[i].steps;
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
        QString cells[] = {QString::number(i+1), list.rows[i].name, QString::number(list.rows[i].score),
                           QString::number(list.rows[i].steps)};
        for (int j = 0; j < 4; ++j) {
            QTableWidgetItem *item = new QTableWidgetItem(cells[j]);
            item->setTextAlignment(Qt::AlignCenter);
            table->setItem(i, j, item);
        }
    }
}

bool showRanking(QWidget *parent, int level, const State *result, QString &player) {
    if (level < 1 || level > levelCount)
        return false;
    // 测试时指定临时目录，避免触碰玩家成绩。
    QString dir = qEnvironmentVariable("GEM_SCORE_DIR");
    if (dir.isEmpty())
        dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    const QString legacy = QDir(dir).filePath("scores.json");
    auto pathFor = [&](int n) {
        // 负编号对应旧分关榜，0 对应旧总榜，均不写入。
        if (n < 0)
            return QDir(dir).filePath(QString("scores-level%1.json").arg(-n));
        return n ? QDir(dir).filePath(QString("scores-level-%1.json").arg(n)) : legacy;
    };
    QDialog dialog(parent);
    Ui::RankDialog ui;
    ui.setupUi(&dialog);
    dialog.resize(480, 540);
    ui.scores->setEditTriggers(QAbstractItemView::NoEditTriggers);
    ui.scores->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    ui.scores->verticalHeader()->setDefaultSectionSize(30);
    ui.primary->setText("返回");
    QObject::connect(ui.primary, &QPushButton::clicked, &dialog, &QDialog::accept);
    ui.scores->setColumnCount(4);
    ui.scores->setHorizontalHeaderLabels({"排名", "玩家", "得分", "剩余步数"});
    QComboBox boards;
    for (int n = 1; n <= levelCount; ++n)
        boards.addItem(QString("第 %1 关").arg(n), n);
    if (QFileInfo::exists(legacy))
        boards.addItem("历史总榜", 0);
    for (int n = 1; n <= levelCount; ++n)
        if (QFileInfo::exists(pathFor(-n)))
            boards.addItem(QString("历史榜 · 第 %1 关").arg(n), -n);
    boards.setCurrentIndex(level - 1);
    ui.content->insertWidget(2, &boards);
    auto refresh = [&]() {
        int n = boards.currentData().toInt();
        Ranking list;
        bool ok = list.load(pathFor(n), n <= 0);
        display(ui.scores, list);
        ui.scores->setColumnHidden(3, n <= 0);
        ui.subtitle->setText(!ok ? "无法读取成绩，已保留原文件"
                             : n <= 0 ? "旧版成绩仅供查看"
                             : !list.count ? "暂无成绩，通关后可提交"
                             : "通关前十 · 同分时剩余步数多者优先");
        return ok;
    };
    QObject::connect(&boards, &QComboBox::currentIndexChanged, &dialog, refresh);
    bool submitted = false;
    if (refresh() && result && result->result == Result::Win) {
        const int score = result->score;
        const QString path = pathFor(level);
        boards.setEnabled(false);
        const QString summary = QString("本局 %1 分 · 剩余 %2 步 · 同分时余步多者优先")
                                    .arg(score).arg(result->steps);
        ui.subtitle->setText(summary);
        QLineEdit name(player);
        name.setObjectName("nickname");
        name.setMaxLength(12);
        name.setPlaceholderText("输入昵称（最多 12 个字符）");
        QPushButton submit("提交本局成绩");
        submit.setObjectName("submit");
        QVBoxLayout *layout = ui.content;
        layout->insertWidget(3, &name);
        layout->insertWidget(4, &submit);
        submit.setDefault(true);
        name.setFocus();
        QObject::connect(&name, &QLineEdit::textChanged, &dialog, [&]() {
            ui.subtitle->setText(summary);
        });
        // 只在确认时写盘，取消后仍可回到结算页重新提交。
        QObject::connect(&submit, &QPushButton::clicked, &dialog, [&]() {
            if (submitted)
                return;
            QLockFile lock(path + ".lock");
            if (!QDir().mkpath(dir) || !lock.tryLock()) {
                ui.subtitle->setText("暂时无法写入榜单，请稍后重试");
                return;
            }
            Ranking latest;
            if (!latest.load(path)) {
                ui.subtitle->setText("读取失败，未修改原文件");
                return;
            }
            int position = latest.insert(name.text(), score, result->steps);
            if (position < 0) {
                ui.subtitle->setText("请输入有效昵称");
                return;
            }
            if (position > 0 && !latest.save(path)) {
                ui.subtitle->setText("保存失败，请检查文件权限后重试");
                return;
            }
            player = name.text().trimmed();
            submitted = true;
            boards.setEnabled(true);
            display(ui.scores, latest);
            ui.subtitle->setText(position ? QString("本局 %1 分   ·   排名第 %2").arg(score).arg(position)
                                         : "本局未进入前十，继续加油");
            submit.hide();
            name.hide();
            ui.primary->setDefault(true);
        });
        dialog.exec();
        return submitted;
    }
    dialog.exec();
    return false;
}
}
