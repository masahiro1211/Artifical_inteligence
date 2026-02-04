/**
 * @file montecarlo.c
 * @brief モンテカルロ法によるMove Ordering
 *
 * ランダムプレイアウトで候補手の勝率を推定します。
 */

#include "montecarlo.h"
#include "pieces.h"
#include <stdlib.h>
#include <time.h>

/*============================================================================
 * 静的変数
 *============================================================================*/

static bool g_initialized = false;

/*============================================================================
 * 内部関数
 *============================================================================*/

/**
 * @brief 勝率でソート（降順）
 */
static void sort_by_win_rate(MCMove moves[], int count)
{
    for (int i = 1; i < count; i++) {
        MCMove temp = moves[i];
        int j = i - 1;
        while (j >= 0 && moves[j].win_rate < temp.win_rate) {
            moves[j + 1] = moves[j];
            j--;
        }
        moves[j + 1] = temp;
    }
}

/*============================================================================
 * 公開関数
 *============================================================================*/

void mc_init(void)
{
    if (!g_initialized) {
        srand((unsigned int)time(NULL));
        g_initialized = true;
    }
}

int mc_playout(const Board *board, bool is_my_turn)
{
    Board work;
    board_copy(&work, board);

    bool my_turn = is_my_turn;

    /* ゲーム終了までランダムにプレイ */
    while (1) {
        Position moves[MAX_MOVES];
        int move_count = generate_moves(&work, moves);

        /* 動けない = 現在の手番の負け */
        if (move_count == 0) {
            if (my_turn) {
                return -1;  /* 自分が動けない = 自分の負け */
            } else {
                return 1;   /* 相手が動けない = 自分の勝ち */
            }
        }

        /* ランダムに手を選択 */
        int index = rand() % move_count;
        board_move(&work, moves[index].x, moves[index].y);

        /* 手番を交代 */
        my_turn = !my_turn;
    }
}

void mc_evaluate_moves(const Board *board, const Position moves[], int move_count,
                       int total_playouts, MCResult *result)
{
    mc_init();

    result->move_count = move_count;
    result->total_playouts = total_playouts;

    if (move_count == 0) {
        return;
    }

    /* 各手にプレイアウトを均等に割り当て */
    int playouts_per_move = total_playouts / move_count;
    if (playouts_per_move < 1) {
        playouts_per_move = 1;
    }

    /* 各候補手を評価 */
    for (int i = 0; i < move_count; i++) {
        result->moves[i].move = moves[i];
        result->moves[i].playouts = playouts_per_move;
        result->moves[i].wins = 0;

        /* その手を打った後の盤面を作成 */
        Board after_move;
        board_copy(&after_move, board);
        board_move(&after_move, moves[i].x, moves[i].y);

        /* プレイアウトを実行 */
        for (int p = 0; p < playouts_per_move; p++) {
            /* 手を打った後は相手の手番なので is_my_turn = false */
            int outcome = mc_playout(&after_move, false);

            /* playout returns: 1 = 自分勝ち, -1 = 自分負け */
            if (outcome == 1) {
                result->moves[i].wins++;
            }
        }

        /* 勝率を計算 */
        result->moves[i].win_rate = (double)result->moves[i].wins / result->moves[i].playouts;
    }

    /* 勝率でソート */
    sort_by_win_rate(result->moves, move_count);
}
