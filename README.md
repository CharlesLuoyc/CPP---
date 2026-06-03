# AI Tetris TUI

这是一个使用 C++17 和 FTXUI 编写的终端俄罗斯方块小游戏，用于“AI 驱动的开发实践”大作业。项目参考了俄罗斯方块的经典规则和 FTXUI 的终端界面能力，但核心代码、结构与交互均为独立实现。

## 功能

- 7 种标准俄罗斯方块：I、O、T、S、Z、J、L
- 4 方向旋转，并带有基础墙踢检测
- 影子方块显示硬降落位置
- 7-bag 随机发牌，降低连续重复方块的概率
- 暂存方块、暂停、重开和退出
- 分数、等级、消行数统计
- 等级随消行数提升，自动下落速度逐渐加快

## 操作

| 按键 | 作用 |
| --- | --- |
| ← / → | 左右移动 |
| ↑ 或 X | 顺时针旋转 |
| Z | 逆时针旋转 |
| ↓ | 软降，单格 +1 分 |
| Space | 硬降，单格 +2 分 |
| C | 暂存当前方块 |
| P | 暂停或继续 |
| R | 重新开始 |
| Q / Esc | 退出 |

## 计分规则

| 一次消行数 | 得分 |
| --- | --- |
| 1 | 100 × 等级 |
| 2 | 300 × 等级 |
| 3 | 500 × 等级 |
| 4 | 800 × 等级 |

每消除 10 行提升 1 个等级。等级越高，自动下落间隔越短，最低为 70ms。

## 构建要求

- CMake 3.20 或更高版本
- 支持 C++17 的编译器
- 网络可访问 GitHub，用于 CMake 自动获取 FTXUI

## 编译与运行

macOS / Linux:

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/tetris
```

Windows PowerShell:

```powershell
cmake -B build
cmake --build build --config Release
.\build\Release\tetris.exe
```

## 项目结构

```text
.
├── CMakeLists.txt
├── README.md
└── src
    ├── main.cpp
    ├── tetris_game.cpp
    └── tetris_game.hpp
```

## 设计说明

`tetris_game` 模块只负责游戏状态、碰撞检测、旋转、消行、计分和随机方块队列；`main.cpp` 负责 FTXUI 渲染、键盘事件和定时下落。这样可以让游戏逻辑和界面层分离，便于阅读、测试和后续扩展。

## 贡献指南

可以从以下方向继续改进：

- 增加最高分保存
- 增加音效或更多主题颜色
- 增加更完整的 SRS 旋转系统
- 为核心逻辑补充单元测试

提交修改前建议先运行完整构建，确认终端界面能够正常启动。

## AI 使用声明

本项目在 AI 辅助下完成，包括需求分析、代码生成、结构整理和 README 编写。开发过程中参考了公开资料和课程要求，但没有直接复制参考仓库的源代码。
