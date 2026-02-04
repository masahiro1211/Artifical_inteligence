/**
 * @file board.c
 * @brief 盤面操作の実装
 * 
 * 盤面の初期化、コピー、表示、移動などの操作を実装します。
 */

#include "board.h"

/*============================================================================
 * 関数実装
 *============================================================================*/

/**
 * @brief 盤面を初期化する
 * 
 * すべてのマスを未訪問状態にし、開始位置を設定します。
 * 開始位置は訪問済みとしてマークされます。
 */
void board_init(Board *board, int width, int height, 
                PieceType piece, int start_x, int start_y)
{
    /* サイズの検証 */
    if (width > MAX_BOARD_SIZE || height > MAX_BOARD_SIZE) {
        fprintf(stderr, "Error: Board size exceeds maximum (%d)\n", MAX_BOARD_SIZE);
        exit(1);
    }

    board->width = width;
    board->height = height;
    board->piece = piece;

    /* すべてのマスを未訪問に初期化 */
    for (int y = 0; y < MAX_BOARD_SIZE; y++) {
        for (int x = 0; x < MAX_BOARD_SIZE; x++) {
            board->visited[y][x] = false;
        }
    }

    /* 開始位置を設定し、訪問済みにする */
    board->current.x = start_x;
    board->current.y = start_y;
    board->visited[start_y][start_x] = true;
}

/**
 * @brief 盤面をコピーする
 * 
 * 深いコピーを行います。
 */
void board_copy(Board *dest, const Board *src)
{
    dest->width = src->width;
    dest->height = src->height;
    dest->piece = src->piece;
    dest->current = src->current;

    for (int y = 0; y < MAX_BOARD_SIZE; y++) {
        for (int x = 0; x < MAX_BOARD_SIZE; x++) {
            dest->visited[y][x] = src->visited[y][x];
        }
    }
}

/**
 * @brief 盤面を表示する
 * 
 * 現在位置は '@'、訪問済みは '*'、未訪問は '.' で表示します。
 */
void board_print(const Board *board)
{
    /* 上部の座標表示 */
    printf("   ");
    for (int x = 0; x < board->width; x++) {
        printf("%2d ", x);
    }
    printf("\n");

    /* 上部の境界線 */
    printf("  +");
    for (int x = 0; x < board->width; x++) {
        printf("--+");
    }
    printf("\n");

    /* 各行を表示 */
    for (int y = 0; y < board->height; y++) {
        printf("%2d|", y);
        for (int x = 0; x < board->width; x++) {
            if (board->current.x == x && board->current.y == y) {
                /* 現在位置 */
                printf(" @|");
            } else if (board->visited[y][x]) {
                /* 訪問済み */
                printf(" *|");
            } else {
                /* 未訪問 */
                printf("  |");
            }
        }
        printf("\n");

        /* 境界線 */
        printf("  +");
        for (int x = 0; x < board->width; x++) {
            printf("--+");
        }
        printf("\n");
    }
}

/**
 * @brief 指定位置が訪問済みかどうかを確認
 */
bool board_is_visited(const Board *board, int x, int y)
{
    if (!IN_BOUNDS(x, y, board->width, board->height)) {
        return true;  /* 範囲外は訪問済みとして扱う */
    }
    return board->visited[y][x];
}

/**
 * @brief 指定位置に移動可能かどうかを確認
 */
bool board_can_move_to(const Board *board, int x, int y)
{
    /* 範囲チェック */
    if (!IN_BOUNDS(x, y, board->width, board->height)) {
        return false;
    }
    /* 訪問済みチェック */
    return !board->visited[y][x];
}

/**
 * @brief 駒を移動させる
 * 
 * 新しい位置に駒を移動し、その位置を訪問済みにします。
 */
void board_move(Board *board, int new_x, int new_y)
{
    board->current.x = new_x;
    board->current.y = new_y;
    board->visited[new_y][new_x] = true;
}
