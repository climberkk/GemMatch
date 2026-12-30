# 星夜鎏金 · 组员 4 联调与验收

> 更新：本分支已同步 main 的整合版（b73371a），可以直接编译，做法见 [README](README.md)。排行榜改为三关各一张榜单，只收通关成绩，失败局只能查看。成绩保存在 scores-level1.json 至 scores-level3.json，代码位于 team-sources/StarGems/dialogs。

以下为组员 4 早期独立联调版的记录，其中的规则、文件位置和提交说明以整合版为准。基线为 dev-C 的 8ef96a4，当时的[完整联调工程](https://github.com/Jeff0412KaiXin/GemMatch/tree/99f6af0b73841962e4b9be6223b67eece605fcba/StarGems)仍可查看。

## 编译与试玩

在 Qt Creator 中打开 StarGems/CMakeLists.txt，选择含 Widgets、Multimedia 的 Qt 6 桌面套件，构建运行 StarGems。命令行已配置 Qt 和 CMake 时，在 StarGems 中执行

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

自由挑战默认 18 步、2000 分。点击相邻宝石，三连消除后自动补位。H 提示，F1 查看规则，R 重开，D 切换模式，L 查看榜单，M 静音。固定演示按空格，观察最后一步三轮连锁后再结算。切换或重开会清空当前进度，未提交成绩不保存。

- 炸弹先点按钮再选中心，亦可按 Esc 取消。中心、边、角分别清除 9、6、4 格。第一轮每格 30 分，后续连锁沿用原规则。
- 刷新重新生成无三连且有合法交换的棋盘，保留分数、步数。加步立即增加 3 步。每种每局各一次，不消耗交换步数。固定演示禁用。
- 自由挑战胜负都可提交。结算后点「提交成绩」填写昵称，点击「提交本局成绩」。关闭窗口可稍后提交，成功后本局只能查看。榜单按单局降序，同分先到优先，保留前 10 局，允许同名。使用道具的成绩也计入。
- 文件位于 Qt AppDataLocation 下的 scores.json，测试使用临时目录。损坏时拒绝覆盖，需先备份再处理。面向单机单进程，未设计多实例并发写榜。

## 读代码的顺序

1. dialogs/Ranking.h、Ranking.cpp 的 insert。Entry 是一条记录，rows 是容量 10 的数组。先找到插入位置，再从末尾倒着挪。例子为 90、80、80、50 插入 80，结果放在第 4 名。时间 O(表长)，辅助空间 O(1)。
2. dialogs/Overlay.cpp 根据分数、目标、剩余步数和胜负选择文字。ui/GameWindow.cpp 的 transition 只在动画回到 Idle 后结算。openRanking 通过 submitted 防止重复提交。
3. ui/Layout.h 保存按钮坐标，ui/Hud.cpp 绘制，ui/GameWindow.cpp 接收点击。armed 表示正在选炸弹位置，spent 表示按钮是否已经使用。
4. mock/MockGame.cpp 的 useItem 检查可用性，resolve 用两层 for 扫描爆破区域，再复用原有下落、补位和计分。used 数组在后端再次校验，避免绕过界面重复使用。
5. animation/Playback.cpp 的 playItem 跳过交换阶段，直接播放消除或刷新。tests/Tests.cpp 的 itemChecks 与 WindowTest 分别验算逻辑和鼠标操作。

原工程使用 C++17。保留共享接口中的 vector、optional、智能指针和 Qt 信号连接。新榜单排序和道具次数使用定长数组，JSON 只用于读写文件。

## 后续合并

先让目标分支包含 dev-C 的 8ef96a4。增量包的 StarGems 目录仅含修改和新增文件。推荐从仓库根目录执行 git apply --check Member4.patch，确认无冲突后执行 git apply Member4.patch。补丁与增量源码内容相同，任选一种。不要直接覆盖已有后续改动的文件。

组员 1、2 的正式后端仍需提供 Game 的 start、swap、hint 和 useItem。旧后端若未实现 useItem，会返回 false，界面不会扣道具。替换 MockGame 前将道具校验、清除记录、步数更新移至正式后端，沿用 Turn 约定。组员 2 负责真实关卡及胜负，计分或关卡参数变化后同步校对规则文字。切换正式后端后重跑验收。

## 2026-12-30 本地验收记录

macOS，Qt 6.12.1，CMake + Ninja，Release 全新构建，CTest GameChecks 通过。下列结果来自离屏窗口和算法测试。

| 场景 | 实测 |
|---|---|
| 固定种子 100 局随机棋盘，按提示执行 | 1390 次有效交换，94 胜 6 负，逐轮核对分数、棋盘与步数 |
| 无效交换、连锁期间点击、重开、缩放后选择 | 通过，回退不扣步，动画中不接受重复操作 |
| 固定演示最后一步 | 90 + 180 + 360 = 630，步数 0 时判胜，禁止提交 |
| 炸弹遍历 64 个中心 | 边界、首轮计分、动画回放、重复使用检查通过 |
| 刷新及加步 | 刷新后仍有可走步，加步连续点击只增加 3 步，重开恢复 |
| 规则、成功、失败弹层 | 实际窗口触发并截图，关闭规则后可继续 |
| 排行榜 | 空昵称、负分、同分、满表淘汰、取消后提交、重复提交、重读、坏文件、写失败均通过 |

测试环境无默认音频输出，未验证实际听感。尚未在 Windows、正式团队后端及多人并发场景验证。随机测试结果仅验证逻辑，不代表真人通关率。
