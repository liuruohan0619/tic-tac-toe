/*
 * ============================================================================
 *  双人对战井字棋（Tic-Tac-Toe）—— Windows 图形界面版
 *  ----------------------------------------------------------------------------
 *  编译 (MSVC):
 *      build_gui.bat
 *      或：cl /utf-8 /O2 /W4 tictactoe_gui.c /Fe:tictactoe_gui.exe /link /SUBSYSTEM:WINDOWS
 *  运行：双击 tictactoe_gui.exe 即可，无需命令行、无需控制台窗口
 *
 *  操作：
 *      鼠标左键点击格子落子
 *      R 键 / 点击「重新开始」按钮 → 开新局
 *      ESC 键 → 退出
 *
 *  说明：与控制台版 tictactoe.c 共用同一套规则内核（判胜 / 判平局逻辑一致）。
 * ============================================================================
 */

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

/* ------------------------------ 棋盘相关 ------------------------------ */
#define BOARD_SIZE   3
#define EMPTY_CELL   ' '
#define MARK_X       'X'
#define MARK_O       'O'

/* 游戏状态 */
#define ST_PLAYING  0
#define ST_WIN_X    1
#define ST_WIN_O    2
#define ST_DRAW     3

/* 界面配色 */
#define CLR_BG      RGB(247, 248, 250)
#define CLR_PANEL   RGB(255, 255, 255)
#define CLR_LINE    RGB(203, 213, 225)
#define CLR_TEXT    RGB(30,  41,  59)
#define CLR_SUB     RGB(100, 116, 139)
#define CLR_X       RGB(37,  99,  235)
#define CLR_O       RGB(225,  29,  72)
#define CLR_WINBG   RGB(254, 249, 195)
#define CLR_WIN     RGB(220, 38,  38)
#define CLR_BTN     RGB(59,  130, 246)

/* ------------------------------ 全局变量 ------------------------------ */
static char g_board[BOARD_SIZE][BOARD_SIZE];   /* 棋盘              */
static char g_current    = MARK_X;             /* 当前落子方        */
static int  g_state      = ST_PLAYING;          /* 对局状态          */
static int  g_winCells[3] = { -1, -1, -1 };     /* 获胜的三格索引    */
static int  g_moves      = 0;                  /* 已落子数          */

/* 字体 */
static HFONT g_fontStatus = NULL;
static HFONT g_fontHint   = NULL;
static HFONT g_fontButton = NULL;

/* 控件 */
#define ID_BUTTON_RESTART 1001

/* 自动演示模式（用于自检 / 录屏）：
 *   0 = 普通模式
 *   1 = 演示：X 连成第一行获胜
 *   2 = 演示：双方下满 9 格平局 */
static int g_demoMode = 0;
static int g_demoStep = 0;
/* 演示落子顺序（格子索引 = row * 3 + col） */
static const int g_demoWin[]  = { 0, 4, 1, 5, 2 };
static const int g_demoDraw[] = { 0, 1, 2, 4, 3, 5, 7, 6, 8 };

/* 自检截图 */
static char g_snapshotPath[MAX_PATH] = { 0 };
static int  g_snapshotDone = 0;

/* 鼠标是否悬停在“重新开始”按钮上 */
static int  g_btnHover = 0;

/* 窗口句柄 */
static HWND g_hwnd = NULL;

/* ============================================================================
 *  函数：initGame
 *  功能：初始化一局新游戏（清空棋盘、重置状态）
 * ==========================================================================*/
static void initGame(void)
{
    int i, j;
    for (i = 0; i < BOARD_SIZE; i++) {
        for (j = 0; j < BOARD_SIZE; j++) {
            g_board[i][j] = EMPTY_CELL;
        }
    }
    g_current   = MARK_X;
    g_state     = ST_PLAYING;
    g_moves     = 0;
    g_winCells[0] = g_winCells[1] = g_winCells[2] = -1;
}

/* ============================================================================
 *  函数：checkWin
 *  功能：判断 player 是否三连，命中时把三个格子索引写入 winCells
 *  返回：1 获胜，0 未获胜
 * ==========================================================================*/
static int checkWin(char board[BOARD_SIZE][BOARD_SIZE], char player, int winCells[3])
{
    int i;

    /* 横向 */
    for (i = 0; i < BOARD_SIZE; i++) {
        if (board[i][0] == player && board[i][1] == player && board[i][2] == player) {
            winCells[0] = i * 3; winCells[1] = i * 3 + 1; winCells[2] = i * 3 + 2;
            return 1;
        }
    }
    /* 纵向 */
    for (i = 0; i < BOARD_SIZE; i++) {
        if (board[0][i] == player && board[1][i] == player && board[2][i] == player) {
            winCells[0] = i; winCells[1] = i + 3; winCells[2] = i + 6;
            return 1;
        }
    }
    /* 主对角线 */
    if (board[0][0] == player && board[1][1] == player && board[2][2] == player) {
        winCells[0] = 0; winCells[1] = 4; winCells[2] = 8;
        return 1;
    }
    /* 副对角线 */
    if (board[0][2] == player && board[1][1] == player && board[2][0] == player) {
        winCells[0] = 2; winCells[1] = 4; winCells[2] = 6;
        return 1;
    }
    return 0;
}

/* ============================================================================
 *  函数：isBoardFull
 *  功能：棋盘是否已下满
 * ==========================================================================*/
static int isBoardFull(char board[BOARD_SIZE][BOARD_SIZE])
{
    int i, j;
    for (i = 0; i < BOARD_SIZE; i++) {
        for (j = 0; j < BOARD_SIZE; j++) {
            if (board[i][j] == EMPTY_CELL) {
                return 0;
            }
        }
    }
    return 1;
}

/* ============================================================================
 *  函数：tryPlaceMark
 *  功能：尝试在 (row, col) 落子
 *  返回：1 落子成功，0 落子失败（格子已被占 / 游戏已结束）
 * ==========================================================================*/
static int tryPlaceMark(int row, int col)
{
    if (g_state != ST_PLAYING) {
        return 0;                       /* 本局已结束，不再接受落子 */
    }
    if (row < 0 || row >= BOARD_SIZE || col < 0 || col >= BOARD_SIZE) {
        return 0;                       /* 越界（鼠标点击理论上不会发生） */
    }
    if (g_board[row][col] != EMPTY_CELL) {
        return 0;                       /* 该位置已有棋子 */
    }

    g_board[row][col] = g_current;
    g_moves++;

    /* 落子后立即判胜 */
    if (checkWin(g_board, g_current, g_winCells)) {
        g_state = (g_current == MARK_X) ? ST_WIN_X : ST_WIN_O;
        MessageBeep(MB_ICONASTERISK);
        return 1;
    }
    /* 未分胜负且棋盘已满 -> 平局 */
    if (isBoardFull(g_board)) {
        g_state = ST_DRAW;
        MessageBeep(MB_ICONASTERISK);
        return 1;
    }

    /* 合法落子后才切换回合 */
    g_current = (g_current == MARK_X) ? MARK_O : MARK_X;
    return 1;
}

/* ============================================================================
 *  函数：createFontPx
 *  功能：按 DPI 创建指定磅值的字体
 * ==========================================================================*/
static HFONT createFontPx(HWND hwnd, int ptSize, int weight, const WCHAR *face)
{
    HDC   hdc = GetDC(hwnd);
    int   dpi = GetDeviceCaps(hdc, LOGPIXELSY);
    HFONT f;
    ReleaseDC(hwnd, hdc);

    if (dpi <= 0) {
        dpi = 96;
    }
    f = CreateFontW(-MulDiv(ptSize, dpi, 72), 0, 0, 0, weight, FALSE, FALSE, FALSE,
                    DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                    CLEARTYPE_QUALITY, DEFAULT_PITCH, face);
    return f;
}

/* ============================================================================
 *  函数：fillRoundRectSafe
 *  功能：绘制圆角矩形填充（内部负责创建并释放画刷，避免 GDI 资源泄漏）
 * ==========================================================================*/
static void fillRoundRectSafe(HDC hdc, int x, int y, int w, int h, int r, COLORREF c)
{
    HBRUSH br = CreateSolidBrush(c);
    HBRUSH old = (HBRUSH)SelectObject(hdc, br);
    RoundRect(hdc, x, y, x + w, y + h, r, r);
    SelectObject(hdc, old);
    DeleteObject(br);
}

/* ============================================================================
 *  函数：getLayout
 *  功能：根据客户区尺寸计算棋盘位置与格子大小
 * ==========================================================================*/
typedef struct {
    int boardSize;   /* 棋盘边长（像素） */
    int cellSize;    /* 单格边长        */
    int boardX;      /* 棋盘左上角 X    */
    int boardY;      /* 棋盘左上角 Y    */
    RECT btnRect;    /* “重新开始”按钮  */
} LAYOUT;

static void getLayout(HWND hwnd, LAYOUT *lay)
{
    RECT rc;
    int  w, h;
    int  dpi;

    GetClientRect(hwnd, &rc);
    w = rc.right - rc.left;
    h = rc.bottom - rc.top;

    {
        HDC  hdc = GetDC(hwnd);
        dpi = GetDeviceCaps(hdc, LOGPIXELSY);
        ReleaseDC(hwnd, hdc);
        if (dpi <= 0) {
            dpi = 96;
        }
    }

    lay->boardSize = MulDiv(360, dpi, 96);
    if (w - MulDiv(120, dpi, 96) < lay->boardSize) {
        lay->boardSize = w - MulDiv(120, dpi, 96);
    }
    if (h - MulDiv(260, dpi, 96) < lay->boardSize) {
        lay->boardSize = h - MulDiv(260, dpi, 96);
    }
    if (lay->boardSize < MulDiv(200, dpi, 96)) {
        lay->boardSize = MulDiv(200, dpi, 96);
    }

    lay->cellSize  = lay->boardSize / BOARD_SIZE;
    lay->boardX    = (w - lay->boardSize) / 2;
    lay->boardY    = MulDiv(96, dpi, 96);

    /* “重新开始”按钮位于棋盘正下方 */
    {
        int bw = MulDiv(180, dpi, 96);
        int bh = MulDiv(44, dpi, 96);
        lay->btnRect.left   = (w - bw) / 2;
        lay->btnRect.right  = lay->btnRect.left + bw;
        lay->btnRect.top    = lay->boardY + lay->boardSize + MulDiv(16, dpi, 96);
        lay->btnRect.bottom = lay->btnRect.top + bh;
    }
}

/* ============================================================================
 *  函数：paintBoard
 *  功能：绘制棋盘与棋子
 * ==========================================================================*/
static void paintBoard(HDC hdc, const LAYOUT *lay)
{
    int i, j;
    int cs = lay->cellSize;
    HPEN penLine, penX, penO, penWin;
    HBRUSH oldBrush, winBrush;

    /* --- 棋盘白底 + 圆角边框 --- */
    fillRoundRectSafe(hdc, lay->boardX - MulDiv(10, 96, 96),
                      lay->boardY - MulDiv(10, 96, 96),
                      lay->boardSize + MulDiv(20, 96, 96),
                      lay->boardSize + MulDiv(20, 96, 96),
                      MulDiv(16, 96, 96), CLR_PANEL);

    /* --- 获胜格高亮底色（用 NULL_PEN，避免画出多余边框） --- */
    winBrush = CreateSolidBrush(CLR_WINBG);
    for (i = 0; i < 3; i++) {
        int idx = g_winCells[i];
        if (idx < 0) {
            continue;
        }
        int r = idx / 3, c = idx % 3;
        HPEN oldPen = SelectObject(hdc, (HPEN)GetStockObject(NULL_PEN));
        oldBrush = (HBRUSH)SelectObject(hdc, winBrush);
        Rectangle(hdc,
                  lay->boardX + c * cs, lay->boardY + r * cs,
                  lay->boardX + (c + 1) * cs, lay->boardY + (r + 1) * cs);
        SelectObject(hdc, oldBrush);
        SelectObject(hdc, oldPen);
    }
    DeleteObject(winBrush);

    /* --- 网格线 --- */
    penLine = CreatePen(PS_SOLID, MulDiv(2, 96, 96), CLR_LINE);
    oldBrush = (HBRUSH)SelectObject(hdc, GetStockObject(NULL_BRUSH));
    SelectObject(hdc, penLine);
    for (i = 0; i <= BOARD_SIZE; i++) {
        MoveToEx(hdc, lay->boardX + i * cs, lay->boardY, NULL);
        LineTo(hdc, lay->boardX + i * cs, lay->boardY + lay->boardSize);
        MoveToEx(hdc, lay->boardX, lay->boardY + i * cs, NULL);
        LineTo(hdc, lay->boardX + lay->boardSize, lay->boardY + i * cs);
    }
    SelectObject(hdc, oldBrush);

    /* --- 棋子 --- */
    penX  = CreatePen(PS_SOLID, MulDiv(9, 96, 96), CLR_X);
    penO  = CreatePen(PS_SOLID, MulDiv(9, 96, 96), CLR_O);
    penWin = CreatePen(PS_SOLID, MulDiv(9, 96, 96), CLR_WIN);

    for (i = 0; i < BOARD_SIZE; i++) {
        for (j = 0; j < BOARD_SIZE; j++) {
            char mark = g_board[i][j];
            int  idx  = i * 3 + j;
            int  isWin = (g_winCells[0] == idx || g_winCells[1] == idx || g_winCells[2] == idx);
            int  cx, cy, s;

            if (mark == EMPTY_CELL) {
                continue;
            }

            cx = lay->boardX + j * cs + cs / 2;
            cy = lay->boardY + i * cs + cs / 2;
            s  = (int)(cs * 0.28);

            if (mark == MARK_X) {
                HPEN p = isWin ? penWin : penX;
                SelectObject(hdc, p);
                MoveToEx(hdc, cx - s, cy - s, NULL);
                LineTo(hdc, cx + s, cy + s);
                MoveToEx(hdc, cx + s, cy - s, NULL);
                LineTo(hdc, cx - s, cy + s);
            } else {
                HPEN p = isWin ? penWin : penO;
                SelectObject(hdc, p);
                oldBrush = (HBRUSH)SelectObject(hdc, GetStockObject(NULL_BRUSH));
                Ellipse(hdc, cx - s, cy - s, cx + s, cy + s);
                SelectObject(hdc, oldBrush);
            }
        }
    }

    SelectObject(hdc, oldBrush);
    DeleteObject(penLine);
    DeleteObject(penX);
    DeleteObject(penO);
    DeleteObject(penWin);
}

/* ============================================================================
 *  函数：paintStatus
 *  功能：绘制顶部状态文字与底部提示
 * ==========================================================================*/
static void paintStatus(HDC hdc, HWND hwnd, const LAYOUT *lay)
{
    RECT rc;
    int  w;
    WCHAR text[128];
    DWORD color = CLR_TEXT;

    GetClientRect(hwnd, &rc);
    w = rc.right - rc.left;

    /* 状态文案 */
    switch (g_state) {
    case ST_WIN_X:
        wcscpy(text, L"玩家 1 获胜！");
        color = CLR_X;
        break;
    case ST_WIN_O:
        wcscpy(text, L"玩家 2 获胜！");
        color = CLR_O;
        break;
    case ST_DRAW:
        wcscpy(text, L"平局！棋盘已满");
        color = CLR_SUB;
        break;
    default:
        if (g_current == MARK_X) {
            wcscpy(text, L"轮到 玩家 1（X）落子");
            color = CLR_X;
        } else {
            wcscpy(text, L"轮到 玩家 2（O）落子");
            color = CLR_O;
        }
        break;
    }

    SelectObject(hdc, g_fontStatus);
    SetTextColor(hdc, color);
    SetBkMode(hdc, TRANSPARENT);
    {
        RECT tr;
        tr.left = 0; tr.right = w; tr.top = MulDiv(26, 96, 96); tr.bottom = MulDiv(70, 96, 96);
        DrawTextW(hdc, text, -1, &tr, DT_CENTER | DT_SINGLELINE | DT_VCENTER);
    }

    /* 底部提示 */
    SelectObject(hdc, g_fontHint);
    SetTextColor(hdc, CLR_SUB);
    {
        RECT tr;
        tr.left = 0;
        tr.right = w;
        tr.top = lay->boardY + lay->boardSize + MulDiv(84, 96, 96);
        tr.bottom = tr.top + MulDiv(24, 96, 96);
        DrawTextW(hdc, L"左键点击格子落子    ·    R 键重新开始    ·    ESC 退出",
                  -1, &tr, DT_CENTER | DT_SINGLELINE | DT_VCENTER);
    }
}

/* ============================================================================
 *  函数：paintButton
 *  功能：绘制“重新开始”按钮（自绘，便于统一风格并可在截图中呈现）
 * ==========================================================================*/
static void paintButton(HDC hdc, const LAYOUT *lay, int hover)
{
    RECT  r = lay->btnRect;
    HBRUSH br;
    HPEN  pen;

    br = CreateSolidBrush(hover ? RGB(37, 99, 235) : CLR_BTN);
    pen = CreatePen(PS_SOLID, 1, hover ? RGB(30, 64, 175) : RGB(30, 58, 138));
    SelectObject(hdc, br);
    SelectObject(hdc, pen);
    RoundRect(hdc, r.left, r.top, r.right, r.bottom, 10, 10);
    DeleteObject(br);
    DeleteObject(pen);

    SelectObject(hdc, g_fontButton);
    SetTextColor(hdc, RGB(255, 255, 255));
    SetBkMode(hdc, TRANSPARENT);
    DrawTextW(hdc, L"重新开始", -1, &r, DT_CENTER | DT_SINGLELINE | DT_VCENTER);
}

/* ============================================================================
 *  函数：drawUI
 *  功能：把整个界面画到指定 DC（供 WM_PAINT 与 WM_PRINTCLIENT 共用）
 * ==========================================================================*/
static void drawUI(HDC hdc, HWND hwnd)
{
    RECT   rc;
    LAYOUT lay;

    GetClientRect(hwnd, &rc);
    {
        HBRUSH br = CreateSolidBrush(CLR_BG);
        FillRect(hdc, &rc, br);
        DeleteObject(br);
    }
    getLayout(hwnd, &lay);
    paintBoard(hdc, &lay);
    paintStatus(hdc, hwnd, &lay);
    paintButton(hdc, &lay, g_btnHover);
}

/* ============================================================================
 *  函数：saveWindowBmp
 *  功能：把窗口客户区渲染结果保存为 24 位 BMP 文件（自检 / 截图用）
 *  原理：把窗口自己的 WM_PRINTCLIENT 直接渲染到内存 DC，不依赖屏幕合成，
 *        因此在无桌面的环境下也能得到真实渲染结果。
 * ==========================================================================*/
static void saveWindowBmp(HWND hwnd, const char *path)
{
    RECT             rc;
    HDC              hdcScreen, hdcMem;
    HBITMAP          hbm;
    HGDIOBJ          old;
    BITMAPINFO       bi;
    BITMAPFILEHEADER fh;
    unsigned char   *bits = NULL;
    int              w, h, stride, dataSize;
    FILE            *f;

    if (path == NULL || path[0] == '\0') {
        return;
    }

    GetClientRect(hwnd, &rc);
    w = rc.right - rc.left;
    h = rc.bottom - rc.top;
    if (w <= 0 || h <= 0) {
        return;
    }

    hdcScreen = GetDC(hwnd);
    hdcMem    = CreateCompatibleDC(hdcScreen);

    /* 用 DIB section 直接拿到像素内存：24 位 BI_RGB 的内存布局本身就是 BGR，
       与 BMP 文件的存储顺序完全一致，无需再做通道转换 */
    ZeroMemory(&bi, sizeof(bi));
    bi.bmiHeader.biSize        = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth       = w;
    bi.bmiHeader.biHeight      = -h;          /* 负数：自上而下 */
    bi.bmiHeader.biPlanes      = 1;
    bi.bmiHeader.biBitCount    = 24;
    bi.bmiHeader.biCompression = BI_RGB;

    hbm = CreateDIBSection(hdcScreen, &bi, DIB_RGB_COLORS, (void **)&bits, NULL, 0);
    if (hbm == NULL || bits == NULL) {
        if (hbm) {
            DeleteObject(hbm);
        }
        DeleteDC(hdcMem);
        ReleaseDC(hwnd, hdcScreen);
        return;
    }
    old = SelectObject(hdcMem, hbm);

    /* 让窗口把客户区画进内存 DC */
    SendMessage(hwnd, WM_PRINTCLIENT, (WPARAM)hdcMem,
                PRF_CLIENT | PRF_CHILDREN | PRF_ERASEBKGND);

    stride   = ((w * 3 + 3) / 4) * 4;   /* 每行按 4 字节对齐 */
    dataSize = stride * h;

    f = fopen(path, "wb");
    if (f != NULL) {
        ZeroMemory(&fh, sizeof(fh));
        fh.bfType    = 0x4D42;            /* 'BM' */
        fh.bfSize    = (DWORD)(sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER) + dataSize);
        fh.bfOffBits = (DWORD)(sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER));
        fwrite(&fh, sizeof(fh), 1, f);
        /* 注意：这里必须只写 BITMAPINFOHEADER（40 字节），
           若把整个 BITMAPINFO（44 字节，含一个 RGBQUAD）写出去，
           头部会比 bfOffBits 多 4 字节，导致像素流整体错位、颜色串通道 */
        fwrite(&bi.bmiHeader, sizeof(BITMAPINFOHEADER), 1, f);
        fwrite(bits, (size_t)dataSize, 1, f);
        fclose(f);
    }

    SelectObject(hdcMem, old);
    DeleteObject(hbm);
    DeleteDC(hdcMem);
    ReleaseDC(hwnd, hdcScreen);
}

/* ============================================================================
 *  函数：handleBoardClick
 *  功能：处理棋盘区域的鼠标点击（像素坐标 -> 行列 -> 落子）
 *  说明：WM_LBUTTONDOWN 与自动演示模式共用此函数，保证逻辑完全一致
 * ==========================================================================*/
static void handleBoardClick(HWND hwnd, int x, int y)
{
    LAYOUT lay;
    int    row, col;

    getLayout(hwnd, &lay);
    if (x < lay.boardX || x >= lay.boardX + lay.boardSize ||
        y < lay.boardY || y >= lay.boardY + lay.boardSize) {
        return;   /* 点击落在棋盘之外 */
    }
    col = (x - lay.boardX) / lay.cellSize;
    row = (y - lay.boardY) / lay.cellSize;
    if (row < 0 || row >= BOARD_SIZE || col < 0 || col >= BOARD_SIZE) {
        return;
    }
    tryPlaceMark(row, col);
    InvalidateRect(hwnd, NULL, FALSE);
}

/* ============================================================================
 *  函数：WndProc
 * ==========================================================================*/
static LRESULT CALLBACK WndProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    switch (uMsg) {
    case WM_CREATE: {
        HDC hdc = GetDC(hwnd);
        int dpi = GetDeviceCaps(hdc, LOGPIXELSY);
        ReleaseDC(hwnd, hdc);
        if (dpi <= 0) {
            dpi = 96;
        }
        g_fontStatus = createFontPx(hwnd, 20, FW_BOLD, L"Microsoft YaHei UI");
        g_fontHint   = createFontPx(hwnd, 11, FW_NORMAL, L"Microsoft YaHei UI");
        g_fontButton = createFontPx(hwnd, 12, FW_BOLD, L"Microsoft YaHei UI");

        SendMessage(hwnd, WM_SETFONT, (WPARAM)g_fontStatus, TRUE);
        return 0;
    }

    case WM_GETMINMAXINFO: {
        MINMAXINFO *mmi = (MINMAXINFO *)lParam;
        mmi->ptMinTrackSize.x = MulDiv(560, 96, 96);
        mmi->ptMinTrackSize.y = MulDiv(600, 96, 96);
        return 0;
    }

    case WM_ERASEBKGND:
        return 1;   /* 全部在 WM_PAINT 里重绘，避免闪烁 */

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC  hdc = BeginPaint(hwnd, &ps);

        drawUI(hdc, hwnd);

        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_PRINTCLIENT: {
        /* 截图 / 打印：把界面直接画到调用方给的 DC */
        drawUI((HDC)wParam, hwnd);
        /* 再交给默认处理绘制子控件（如「重新开始」按钮） */
        DefWindowProcW(hwnd, WM_PRINTCLIENT, wParam, PRF_CHILDREN);
        return 0;
    }

    case WM_LBUTTONDOWN: {
        int    x = GET_X_LPARAM(lParam);
        int    y = GET_Y_LPARAM(lParam);
        POINT  pt;
        LAYOUT lay;

        getLayout(hwnd, &lay);
        pt.x = x;
        pt.y = y;
        if (PtInRect(&lay.btnRect, pt)) {
            initGame();                 /* 点击“重新开始”按钮 */
            InvalidateRect(hwnd, NULL, FALSE);
            return 0;
        }
        handleBoardClick(hwnd, x, y);
        return 0;
    }

    case WM_MOUSEMOVE: {
        /* 鼠标悬停到按钮上时高亮 */
        int    x = GET_X_LPARAM(lParam);
        int    y = GET_Y_LPARAM(lParam);
        POINT  pt;
        LAYOUT lay;
        int    hover;

        getLayout(hwnd, &lay);
        pt.x = x;
        pt.y = y;
        hover = PtInRect(&lay.btnRect, pt) ? 1 : 0;
        if (hover != g_btnHover) {
            g_btnHover = hover;
            InvalidateRect(hwnd, NULL, FALSE);
        }
        return 0;
    }

    case WM_TIMER: {
        /* 自动演示：按脚本逐格点击（走与鼠标完全相同的处理路径） */
        const int *script;
        int count, idx, r, c, px, py;
        LAYOUT lay;

        if (wParam == 2) {
            /* 非演示模式：延迟截图 */
            KillTimer(hwnd, 2);
            if (!g_snapshotDone && g_snapshotPath[0] != '\0') {
                saveWindowBmp(hwnd, g_snapshotPath);
                g_snapshotDone = 1;
            }
            return 0;
        }

        if (g_demoMode == 1) {
            script = g_demoWin;
            count  = (int)(sizeof(g_demoWin) / sizeof(g_demoWin[0]));
        } else if (g_demoMode == 2) {
            script = g_demoDraw;
            count  = (int)(sizeof(g_demoDraw) / sizeof(g_demoDraw[0]));
        } else {
            KillTimer(hwnd, 1);
            return 0;
        }

        if (g_demoStep < count) {
            getLayout(hwnd, &lay);
            idx = script[g_demoStep++];
            r   = idx / 3;
            c   = idx % 3;
            px  = lay.boardX + c * lay.cellSize + lay.cellSize / 2;
            py  = lay.boardY + r * lay.cellSize + lay.cellSize / 2;
            handleBoardClick(hwnd, px, py);
        } else {
            KillTimer(hwnd, 1);
            /* 演示结束，截图留证 */
            if (!g_snapshotDone && g_snapshotPath[0] != '\0') {
                saveWindowBmp(hwnd, g_snapshotPath);
                g_snapshotDone = 1;
            }
            /* 演示模式跑完自动退出（便于自动化自检） */
            PostMessage(hwnd, WM_CLOSE, 0, 0);
        }
        return 0;
    }

    case WM_COMMAND: {
        /* 保留：将来若改用系统按钮控件，这里处理点击 */
        if (LOWORD(wParam) == ID_BUTTON_RESTART) {
            initGame();
            InvalidateRect(hwnd, NULL, FALSE);
        }
        return 0;
    }

    case WM_KEYDOWN: {
        switch (wParam) {
        case 'R':
        case 'r':
            initGame();
            InvalidateRect(hwnd, NULL, FALSE);
            return 0;
        case VK_ESCAPE:
            DestroyWindow(hwnd);
            return 0;
        default:
            break;
        }
        return 0;
    }

    case WM_DESTROY:
        if (g_fontStatus) DeleteObject(g_fontStatus);
        if (g_fontHint)   DeleteObject(g_fontHint);
        if (g_fontButton) DeleteObject(g_fontButton);
        PostQuitMessage(0);
        return 0;

    default:
        break;
    }
    return DefWindowProcW(hwnd, uMsg, wParam, lParam);
}

/* ============================================================================
 *  函数：WinMain
 * ==========================================================================*/
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance,
                    LPSTR lpCmdLine, int nCmdShow)
{
    WNDCLASSEXW wce;
    MSG msg;

    (void)hPrevInstance;

    /* 命令行参数：--demo（X 连线获胜演示）/ --demo-draw（平局演示）
     *               --snapshot <file.bmp>（把窗口渲染结果存成 BMP） */
    if (lpCmdLine != NULL) {
        const char *p;

        if (strstr(lpCmdLine, "--demo-draw") != NULL) {
            g_demoMode = 2;
        } else if (strstr(lpCmdLine, "--demo") != NULL) {
            g_demoMode = 1;
        }

        p = strstr(lpCmdLine, "--snapshot");
        if (p != NULL) {
            int i = 0;
            p += strlen("--snapshot");
            while (*p == ' ' || *p == '"' || *p == '\t') {
                p++;
            }
            while (*p != '\0' && *p != ' ' && *p != '"' && i < MAX_PATH - 1) {
                g_snapshotPath[i++] = *p++;
            }
            g_snapshotPath[i] = '\0';
        }
    }

    /* 高 DPI 感知，保证界面清晰不模糊 */
    SetProcessDPIAware();

    ZeroMemory(&wce, sizeof(wce));
    wce.cbSize        = sizeof(wce);
    wce.style         = CS_HREDRAW | CS_VREDRAW;
    wce.lpfnWndProc   = WndProc;
    wce.hInstance     = hInstance;
    wce.hCursor       = LoadCursor(NULL, IDC_ARROW);
    wce.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wce.lpszClassName = L"TicTacToeGuiClass";
    wce.hIcon         = LoadIcon(NULL, IDI_APPLICATION);
    wce.hIconSm       = LoadIcon(NULL, IDI_APPLICATION);
    if (!RegisterClassExW(&wce)) {
        return 1;
    }

    initGame();

    g_hwnd = CreateWindowExW(0,
                             L"TicTacToeGuiClass",
                             L"井字棋 · 双人对战",
                             WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME,
                             CW_USEDEFAULT, CW_USEDEFAULT,
                             600, 640,
                             NULL, NULL, hInstance, NULL);
    if (!g_hwnd) {
        return 1;
    }

    ShowWindow(g_hwnd, nCmdShow);
    UpdateWindow(g_hwnd);

    /* 演示模式：启动定时器自动走子 */
    if (g_demoMode != 0) {
        SetTimer(g_hwnd, 1, 700, NULL);
    } else if (g_snapshotPath[0] != '\0') {
        /* 仅截图：延迟片刻后抓取渲染结果 */
        SetTimer(g_hwnd, 2, 900, NULL);
    }

    /* 底部「重新开始」按钮由界面自绘（见 paintButton），此处无需创建控件 */

    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return (int)msg.wParam;
}
