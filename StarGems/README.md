# 星夜鎏金

组员 C 负责 Qt 主窗口、菜单、选关、棋盘交互、动画、存档及绘制性能测试。游戏有三个正式关卡和独立的固定演示。每次启动显示主菜单，通关后可以继续挑战下一关。设置与关卡记录保存在用户目录的 GemMatch/StarGems.ini 中，不保存中途的棋局。

当前整合版基于 dev-C 1730afe，集成 A 906eb25、B fbe0aa5、D d46c0dd 的排行榜。team-sources 包含本版的扣步与 BFS 适配，请完整保留。docs 目录及原有分工文档为组员旧版测试记录，难度数据不代表本次改动后的实际玩家表现。

## 如何运行

Windows 试玩包完整解压后直接运行 StarGems.exe，保留同目录的 DLL 与插件子目录。启动参数 `--demo` 直接进入固定演示，`--mute` 静音启动。用 Qt Creator 打开此目录的 CMakeLists.txt，选择 Qt 6.12 MinGW 64 位套件，构建目标为 StarGems。

| 入口 | 操作 |
|---|---|
| 主菜单 | 回车进入最高已解锁关卡，C 打开选关，D 打开固定演示 |
| 选关 | 点击节点或按左右键预览，点击挑战或回车进入。锁定关卡只能预览 |
| 棋盘 | 依次点击上下或左右相邻的小动物。重复点击取消，远处点击改选。H 提示，R 重开 |
| 暂停 | 按 P 或点暂停，可继续、重开、选关、回主菜单。退出本局会丢失本局进度 |
| 其他 | M 声音，F1 规则，F3 实时绘制帧率，Esc 取消当前选择、关闭弹层或暂停 |
| 联调功能 | L 打开本地排行榜。炸弹、刷新、加步各限一次，固定演示不开放道具或成绩提交。排行榜按关卡分开，各保留前 10 名，只收通关成绩 |

普通模式每次相邻交换扣 1 步，未消除则回退且不返还步数。仅改选、取消、提示不扣步。固定演示误操作不扣步。每关分别为 30 步 1000 分、25 步 1500 分、20 步 2000 分。按动物类型计分，红绿黄 10、蓝紫 15、橙 20，每轮乘以本次连锁序号。通关得 1 星，剩余步数分别达到初始步数的 10% 和 30% 各加一星。重玩保留每关最高分和最高星数。固定演示不计入以上记录。

## 两种构建方式

GitHub 的 dev-C 只存 C 模块。默认独立构建使用 MockGame，可以单独运行。联调构建会从本机 Git 历史提取 A、B 和 D 的指定文件到构建目录，不修改或切换其他分支。若使用随附的离线源码包，team-sources 已带齐依赖，默认启用联调，无需联网。两种模式均需 Qt Widgets、Qt Multimedia、CMake 3.21 以上和 C++17。

在配置好 Qt 的终端中，从 StarGems 目录执行。首次联调请先在完整的 Git 仓库中执行 `git fetch origin dev-A dev-B dev-D`。

```powershell
cmake -S . -B build-team -G Ninja -DCMAKE_BUILD_TYPE=Release -DSTAR_TEAM=ON
cmake --build build-team
ctest --test-dir build-team -V
```

独立构建将上面的 build-team 换成 build-solo，STAR_TEAM 设为 OFF。若找不到 Qt，配置时指定 `-DCMAKE_PREFIX_PATH=D:/Qt/6.12.0/mingw_64` 或相应本机路径。

## 验收与数据

在联调构建目录执行以下命令。FrameTest 在隐藏窗口中使用真实事件循环，完成 5 次演示后写入 frames.csv。Difficulty 完成 3000 局无道具测试，输出每局得分和步数。运行测试前确认动态库可由 Qt 工具链路径加载。

```powershell
.\FrameTest.exe -platform windows
.\Difficulty.exe | Set-Content -Encoding ascii difficulty.csv
```

- [UI 模块开发与测试（Word）](docs/星夜鎏金-UI模块开发与测试.docx)
- [接口说明和课堂演示](接口与答辩.md)
- [实测数据和统计方法](docs/测试报告.md)
- [素材来源](resources/素材说明.md)

