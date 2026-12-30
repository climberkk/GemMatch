# 星夜鎏金 · 雪山动物版

本分支包含可离线编译的四人整合工程。进入 [StarGems](StarGems/) 查看操作说明和源码。使用 Qt Creator 打开 StarGems/CMakeLists.txt，选择 Qt 6.12 MinGW 64 位，启用 Widgets、Multimedia 和 STAR_TEAM。

## 试玩规则

- 正式关卡每次上下左右相邻交换都扣 1 步。没有三连则原位回退，分数不变，最后一步等动画结束再结算。
- 单击、改选、取消和提示不扣步。固定演示允许误操作，按空格播放连锁。
- 主菜单按回车开始，C 选关，D 固定演示。游戏中 H 提示、P 暂停、R 重开、F1 规则、L 排行榜。
- 各关只接受通关成绩，按得分、剩余步数和提交先后排名。原有 scores.json 保留为只读历史总榜。
- 过关后解锁下一关，保存最高分和星级。每次自然消除使用 BFS 统计同色连通组数。

## 分工与版本

| 分支 | 模块 | 整合基线 |
| --- | --- | --- |
| [A](https://github.com/climberkk/GemMatch/tree/dev-A) | 初始化、交换、BFS 分组和死局检测 | 906eb25 |
| [B](https://github.com/climberkk/GemMatch/tree/dev-B) | 消除、计分和关卡 | fbe0aa5 |
| [C](https://github.com/climberkk/GemMatch/tree/dev-C) | 雪山界面、动画和关卡导航 | 1730afe |
| [D](https://github.com/climberkk/GemMatch/tree/dev-D) | 排行榜及道具设计 | d46c0dd |

整合版在 StarGems/team-sources 中保留 A、B 和排行榜依赖。计步与分组适配也在此目录中，请勿直接用旧版覆盖。个人分支独立维护，联调时核对差异后再同步。

## 编译和测试

在配置好 Qt 的终端中执行以下命令。

~~~sh
cmake -S StarGems -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DSTAR_TEAM=ON
cmake --build build
ctest --test-dir build --output-on-failure
~~~
