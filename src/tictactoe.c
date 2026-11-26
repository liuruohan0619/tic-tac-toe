/*
 * ============================================================================
 *  双人对战井字棋（Tic-Tac-Toe）—— 控制台版本
 *  ----------------------------------------------------------------------------
 *  编译 (MinGW / GCC):
 *      gcc -std=c99 -Wall -Wextra tictactoe.c -o tictactoe.exe
 *  编译 (MSVC):
 *      cl /utf-8 /W4 tictactoe.c
 *  运行:
 *      chcp 65001        (Windows 控制台切到 UTF-8，保证中文正常显示)
 *      tictactoe.exe
 *
 *  设计要点：
 *    1. 棋盘使用 3x3 二维字符数组，空位为 ' '；
 *    2. 玩家1 落 'X'，玩家2 落 'O'，玩家1 先手；
 *    3. 所有非法输入（非法字符 / 坐标越界 / 重复落子）一律“当前玩家不变”，
 *       只有在合法落子之后才切换回合；
 *    4. 采用 fgets 整行读取，输入缓冲区天然被清空，绝不会因脏数据而死循环；
 *    5. 额外兼容 "12" 这种连写坐标写法（等价于 1 行 2 列）。
 * ============================================================================
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#ifdef _WIN32
#include <windows.h>
#endif

/* ------------------------------ 常量定义 ------------------------------ */
#define BOARD_SIZE   3        /* 棋盘边长：3 x 3                */
#define EMPTY_CELL   ' '      /* 空位标记                       */
#define MARK_X       'X'      /* 玩家 1 的棋子                  */
#define MARK_O       'O'      /* 玩家 2 的棋子                  */

/* 输入解析的返回值 */
#define PARSE_OK      1       /* 解析成功                       */
#define PARSE_BAD_CHAR (-1)   /* 含有非数字的非法字符           */
#define PARSE_BAD_NUM (-2)   /* 缺少第二个坐标                 */
#define PARSE_EXTRA   (-3)   /* 行尾有多余内容                 */

/* ------------------------------ 函数声明 ------------------------------ */
void printBoard(char board[BOARD_SIZE][BOARD_SIZE]);              /* 打印棋盘            */
int  checkWin(char board[BOARD_SIZE][BOARD_SIZE], char player);   /* 判断某方是否三连     */
int  isDraw(char board[BOARD_SIZE][BOARD_SIZE]);                  /* 判断是否平局         */
void initBoard(char board[BOARD_SIZE][BOARD_SIZE]);               /* 初始化空棋盘        */
int  getValidMove(char board[BOARD_SIZE][BOARD_SIZE], int *row, int *col); /* 读取合法落子 */
int  playRound(char board[BOARD_SIZE][BOARD_SIZE]);               /* 进行一整局对战      */
int  askPlayAgain(void);                                          /* 询问是否再来一局     */

/* 内部辅助函数 */
static int  parseMove(const char *line, int *row, int *col);

/* ============================================================================
 *  函数：initBoard
 *  功能：把整个棋盘重置为空格 ' '
 * ==========================================================================*/
void initBoard(char board[BOARD_SIZE][BOARD_SIZE])
{
    int i, j;
    for (i = 0; i < BOARD_SIZE; i++) {
        for (j = 0; j < BOARD_SIZE; j++) {
            board[i][j] = EMPTY_CELL;
        }
    }
}

/* ============================================================================
 *  函数：printBoard
 *  功能：打印带坐标提示的棋盘
 * ==========================================================================*/
void printBoard(char board[BOARD_SIZE][BOARD_SIZE])
{
    int i;

    printf("\n");
    printf("      1     2     3\n");
    printf("   -------------------\n");
    for (i = 0; i < BOARD_SIZE; i++) {
        printf(" %d |  %c  |  %c  |  %c  |\n",
               i + 1, board[i][0], board[i][1], board[i][2]);
        printf("   -------------------\n");
    }
    printf("\n");
}

/* ============================================================================
 *  函数：checkWin
 *  功能：判断 player 是否连成三子（行 / 列 / 两条对角线）
 *  返回：1 表示获胜，0 表示未获胜
 *  说明：由于棋盘中只会出现 'X' / 'O' / ' '，直接比较字符即可，
 *        空位不可能凑成三连，无需额外判空。
 * ==========================================================================*/
int checkWin(char board[BOARD_SIZE][BOARD_SIZE], char player)
{
    int i;

    /* 1) 横向：三行 */
    for (i = 0; i < BOARD_SIZE; i++) {
        if (board[i][0] == player &&
            board[i][1] == player &&
            board[i][2] == player) {
            return 1;
        }
    }

    /* 2) 纵向：三列 */
    for (i = 0; i < BOARD_SIZE; i++) {
        if (board[0][i] == player &&
            board[1][i] == player &&
            board[2][i] == player) {
            return 1;
        }
    }

    /* 3) 主对角线：左上 -> 右下 */
    if (board[0][0] == player &&
        board[1][1] == player &&
        board[2][2] == player) {
        return 1;
    }

    /* 4) 副对角线：右上 -> 左下 */
    if (board[0][2] == player &&
        board[1][1] == player &&
        board[2][0] == player) {
        return 1;
    }

    return 0;
}

/* ============================================================================
 *  函数：isDraw
 *  功能：棋盘是否已下满（9 个格子全部非空）
 *  返回：1 表示棋盘已满，0 表示还有空位
 * ==========================================================================*/
int isDraw(char board[BOARD_SIZE][BOARD_SIZE])
{
    int i, j;
    for (i = 0; i < BOARD_SIZE; i++) {
        for (j = 0; j < BOARD_SIZE; j++) {
            if (board[i][j] == EMPTY_CELL) {
                return 0;   /* 仍有空位，不算平局 */
            }
        }
    }
    return 1;
}

/* ============================================================================
 *  函数：parseMove（内部辅助）
 *  功能：把一行输入解析成行号、列号（均为 1~3）
 *  返回：PARSE_OK / PARSE_BAD_CHAR / PARSE_BAD_NUM / PARSE_EXTRA
 *  说明：只做“语法”校验，坐标是否越界、格子是否被占由调用方判断。
 * ==========================================================================*/
static int parseMove(const char *line, int *row, int *col)
{
    const char *p = line;
    char       *end = NULL;
    long        v1, v2;
    int         a, b;

    /* 跳过行首的空白字符 */
    while (*p != '\0' && isspace((unsigned char)*p)) {
        p++;
    }

    /* 第一个有效字符必须是数字，否则视为“非法字符输入” */
    if (!isdigit((unsigned char)*p)) {
        return PARSE_BAD_CHAR;
    }

    v1 = strtol(p, &end, 10);
    if (end == p) {
        return PARSE_BAD_CHAR;
    }
    p = end;

    /* 跳过两个数字之间的空白 */
    while (*p != '\0' && isspace((unsigned char)*p)) {
        p++;
    }

    if (isdigit((unsigned char)*p)) {
        /* 正常形式：两个数字，例如 "1 2" */
        v2 = strtol(p, &end, 10);
        if (end == p) {
            return PARSE_BAD_CHAR;
        }
        p = end;
        a = (int)v1;
        b = (int)v2;
    } else if (*p != '\0' && *p != '\n' && *p != '\r') {
        /* 期望数字却遇到字母等字符 */
        return PARSE_BAD_CHAR;
    } else if (v1 >= 10 && v1 <= 99) {
        /* 兼容连写形式："12" 表示第 1 行第 2 列 */
        a = (int)(v1 / 10);
        b = (int)(v1 % 10);
    } else {
        /* 只给了一个数字，缺少第二个坐标 */
        return PARSE_BAD_NUM;
    }

    /* 行尾若还有多余的非空白内容，同样判为非法输入 */
    while (*p != '\0' && isspace((unsigned char)*p)) {
        p++;
    }
    if (*p != '\0') {
        return PARSE_EXTRA;
    }

    *row = a;
    *col = b;
    return PARSE_OK;
}

/* ============================================================================
 *  函数：getValidMove
 *  功能：读取玩家输入，直到得到一个“合法且未被占据”的坐标
 *  返回：1 表示取得合法坐标（row / col 为 0 基下标）
 *        0 表示输入流结束（EOF），需要退出程序
 *  注意：任何非法输入都不会改变回合，由 playRound 统一处理。
 * ==========================================================================*/
int getValidMove(char board[BOARD_SIZE][BOARD_SIZE], int *row, int *col)
{
    char line[128];

    for (;;) {
        int r, c;
        int parsed;

        printf("请输入行号与列号 (1-3, 例如 1 2)：");
        fflush(stdout);

        /* 整行读取：一次吃掉本行全部字符，输入缓冲区天然被清空 */
        if (fgets(line, sizeof(line), stdin) == NULL) {
            printf("\n[提示] 检测到输入结束，游戏退出。\n");
            return 0;
        }

        /* 极端情况：一行超过缓冲区长度，丢弃剩余字符，避免下次读到脏数据 */
        if (strchr(line, '\n') == NULL && !feof(stdin)) {
            int ch;
            while ((ch = getchar()) != '\n' && ch != EOF) {
                /* 丢弃 */
            }
        }

        /* 1) 语法校验 */
        parsed = parseMove(line, &r, &c);
        if (parsed == PARSE_BAD_CHAR) {
            printf("输入错误：坐标只能是数字 1-3（不能包含字母等字符），请重新输入。\n");
            continue;
        }
        if (parsed == PARSE_BAD_NUM) {
            printf("输入格式错误：请输入两个坐标（行 列），例如 1 2，请重新输入。\n");
            continue;
        }
        if (parsed == PARSE_EXTRA) {
            printf("输入格式错误：一次只能输入两个坐标，多余内容已被忽略，请重新输入。\n");
            continue;
        }

        /* 2) 越界校验 */
        if (r < 1 || r > BOARD_SIZE || c < 1 || c > BOARD_SIZE) {
            printf("坐标无效：行号与列号必须在 1~3 之间，请重新输入。\n");
            continue;
        }

        /* 3) 重复落子校验 */
        if (board[r - 1][c - 1] != EMPTY_CELL) {
            printf("该位置已有棋子，请重新输入。\n");
            continue;
        }

        *row = r - 1;
        *col = c - 1;
        return 1;
    }
}

/* ============================================================================
 *  函数：playRound
 *  功能：进行一整局对战，直到分出胜负或平局
 *  返回：1 表示本局正常结束，0 表示因输入流结束而提前退出
 * ==========================================================================*/
int playRound(char board[BOARD_SIZE][BOARD_SIZE])
{
    char player = MARK_X;   /* 玩家 1 (X) 先手 */
    int  row, col;

    for (;;) {
        printBoard(board);
        printf("轮到 玩家%d (%c) 落子。\n", player == MARK_X ? 1 : 2, player);

        if (!getValidMove(board, &row, &col)) {
            return 0;   /* EOF，结束程序 */
        }

        /* 只有合法落子后才写盘 */
        board[row][col] = player;

        /* 每次落子后立即判胜 */
        if (checkWin(board, player)) {
            printBoard(board);
            printf(">>> 玩家%d (%c) 连成三子，本局获胜！\n",
                   player == MARK_X ? 1 : 2, player);
            return 1;
        }

        /* 未分胜负且棋盘已满 -> 平局 */
        if (isDraw(board)) {
            printBoard(board);
            printf(">>> 棋盘已满且无人三连，本局平局！\n");
            return 1;
        }

        /* 合法落子后才切换回合 */
        player = (player == MARK_X) ? MARK_O : MARK_X;
    }
}

/* ============================================================================
 *  函数：askPlayAgain
 *  功能：询问玩家是否再来一局
 *  返回：1 表示再来一局，0 表示退出
 * ==========================================================================*/
int askPlayAgain(void)
{
    char line[64];

    for (;;) {
        printf("\n是否再来一局？(Y/N)：");
        fflush(stdout);

        if (fgets(line, sizeof(line), stdin) == NULL) {
            printf("\n");
            return 0;   /* 输入流结束，等同于选择 N */
        }

        if (line[0] == 'Y' || line[0] == 'y') {
            return 1;
        }
        if (line[0] == 'N' || line[0] == 'n') {
            return 0;
        }
        printf("输入无效，请输入 Y（再来一局）或 N（退出程序）。\n");
    }
}

/* ============================================================================
 *  主函数
 * ==========================================================================*/
int main(void)
{
    char board[BOARD_SIZE][BOARD_SIZE];
    int  again = 1;

#ifdef _WIN32
    /* Windows 控制台默认使用本地代码页，切换到 UTF-8 以正确显示中文 */
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    printf("===========================================\n");
    printf("        双人对战井字棋 (Tic-Tac-Toe)\n");
    printf("===========================================\n");
    printf("玩家1 使用 X, 玩家2 使用 O, 玩家1 先手。\n");
    printf("输入方式：行号 列号（均为 1-3），例如 \"1 2\"。\n");

    while (again) {
        initBoard(board);
        if (!playRound(board)) {
            break;      /* 输入流结束，直接退出 */
        }
        again = askPlayAgain();
    }

    printf("\n感谢游玩，再见！\n");
    return 0;
}
