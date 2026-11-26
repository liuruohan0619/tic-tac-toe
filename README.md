# 井字棋 · 双人对战（Tic-Tac-Toe）

用 C 语言写的双人对战井字棋，提供 **Windows 图形界面版**和 **控制台版**两个版本。
图形界面版双击即可开玩，无需安装、无需编译、无需打开命令行。

![获胜界面](screenshots/preview_win.png)

## 特性

- **双击即玩**：`bin/tictactoe_gui.exe` 原生 Win32 窗口，左键点格子落子
- **界面友好**：当前回合提示、获胜行高亮、鼠标悬停按钮反馈
- **规则完整**：行 / 列 / 双对角线三连判胜，满盘判平局
- **双击防呆**：重复落子自动拒绝，已占格子不会被覆盖
- **高 DPI 适配**：4K / 缩放显示器下界面清晰不模糊
- **零依赖**：只用 Win32 API + GDI，没第三方库

## 快速开始

### 方式一：直接运行（推荐）

下载 `bin/tictactoe_gui.exe` 双击即可。若 Windows 弹出 SmartScreen 提示，
选择"更多信息 → 仍要运行"（未做代码签名，属正常现象）。

### 方式二：自己编译

需要 Visual Studio（MSVC）或 MinGW/GCC。

```bat
:: MSVC
build\build_gui.bat

:: MinGW / GCC
gcc -std=c99 -O2 -Wall -Wextra src/tictactoe_gui.c -o tictactoe_gui.exe -mwindows -luser32 -lgdi32
gcc -std=c99 -O2 -Wall -Wextra src/tictactoe.c     -o tictactoe.exe
```

## 操作说明

| 操作 | 效果 |
| --- | --- |
| 鼠标左键点击格子 | 当前玩家落子 |
| `R` 键 / 点击「重新开始」 | 开新的一局 |
| `ESC` 键 | 退出程序 |

控制台版输入行号与列号（均为 1~3），例如 `1 2` 表示第 1 行第 2 列；
也兼容 `12` 这种连写写法。落子后输入 `Y` 再来一局、`N` 退出。

## 界面版预览

| 玩家 1 获胜 | 平局 |
| --- | --- |
| ![获胜](screenshots/preview_win.png) | ![平局](screenshots/preview_draw.png) |

## 项目结构

```
tic-tac-toe/
├── src/
│   ├── tictactoe.c          # 控制台版源码
│   └── tictactoe_gui.c      # Win32 图形界面版源码
├── build/
│   ├── build.bat            # 控制台版编译脚本（MSVC）
│   └── build_gui.bat        # 图形界面版编译脚本（MSVC）
├── bin/
│   ├── tictactoe.exe        # 控制台版可执行文件
│   └── tictactoe_gui.exe    # 图形界面版可执行文件（双击即玩）
└── screenshots/
    ├── preview_win.png
    └── preview_draw.png
```

## 实现要点

### 模块划分

界面版与控制台版共用同一套规则内核：

| 函数 | 职责 |
| --- | --- |
| `initBoard()` | 重置棋盘 |
| `printBoard()` | 绘制棋盘（控制台版） |
| `checkWin()` | 判定三连，返回获胜的三个格子 |
| `isDraw()` | 判定满盘 |
| `tryPlaceMark()` | 落子 → 判胜 → 判平局 → 切换回合 |
| `handleBoardClick()` | 像素坐标 → 行列 → 落子 |
| `drawUI()` | 统一渲染入口（供 `WM_PAINT` 与 `WM_PRINTCLIENT` 共用） |

### 控制台版的异常输入处理

输入统一用 `fgets` **整行读取**：一次吃掉整行，输入缓冲区天然被清空，
从根本上杜绝了「非法字符导致死循环」这一经典问题。解析分两层：

1. **语法校验**（`parseMove()`）：区分非法字符 / 缺少坐标 / 多余内容；
2. **业务校验**：坐标越界（不在 1~3）、目标格已被占用。

**任何非法输入都不会切换回合**——`player` 变量的翻转语句严格位于合法落子之后。

### 界面版的自检能力

图形界面版内置了自动化自检参数，方便做端到端回归：

```bat
tictactoe_gui.exe --demo                  :: 自动走完一局（X 连线获胜）
tictactoe_gui.exe --demo-draw             :: 自动走满 9 格（平局）
tictactoe_gui.exe --snapshot out.bmp      :: 把窗口渲染结果导出为 BMP
```

自检走的是与真实鼠标**完全相同**的 `handleBoardClick()` 路径，
因此可以无人值守地验证绘制与命中判定是否正确。

## 已知限制

- 仅提供 Windows 版本；macOS / Linux 可直接编译控制台版（图形界面版依赖 Win32 API）
- 可执行文件未做代码签名，首次运行可能出现 SmartScreen 提示

## License

MIT
