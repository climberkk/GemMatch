# GemMatch · 分组进度

各组在自己的分支提交。主分支暂时只放导航和协作说明。点“本组改动”可以查看相对主分支新增的文件。

| 组员 | 当前任务 | 本组改动 |
| --- | --- | --- |
| [A](https://github.com/climberkk/GemMatch/tree/dev-A) | 棋盘初始化、交换、三连标记、死局检测 | [查看 A](https://github.com/climberkk/GemMatch/compare/main...dev-A) |
| [B](https://github.com/climberkk/GemMatch/tree/dev-B) | 消除、连锁、关卡结算与计分 | [查看 B](https://github.com/climberkk/GemMatch/compare/main...dev-B) |
| [C](https://github.com/climberkk/GemMatch/tree/dev-C) | Qt 棋盘界面与动画 | [查看 C](https://github.com/climberkk/GemMatch/compare/main...dev-C) |
| [D](https://github.com/climberkk/GemMatch/tree/dev-D) | 独立开发 | [查看 D](https://github.com/climberkk/GemMatch/compare/main...dev-D) |

## 同步自己的分支

先保存并提交手头的修改。以 B 为例，执行 git fetch origin、git switch dev-B、git pull --ff-only。若有分歧，保留本地改动并联系组长。只提交自己的模块。

## B 模块本地联调

final_pro.h 需要 A.h。先在仓库根目录执行以下 PowerShell 命令，将 A 模块提取到本地依赖目录。该目录已被 Git 忽略。

~~~powershell
git fetch origin dev-A
New-Item -ItemType Directory -Force .local-A | Out-Null
git archive --format=zip -o .local-A/module.zip origin/dev-A A.h A.cpp
Expand-Archive .local-A/module.zip .local-A -Force
~~~

在本地测试工程中将 .local-A 加入 C++ 附加包含目录，同时编译 .local-A/A.cpp 和 final_pro.cpp，使用自己的测试入口。A 模块更新后可重复执行。合并阶段统一接入正式源码。
