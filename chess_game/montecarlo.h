/**
 * @file montecarlo.h
 * @brief モンテカルロ法によるMove Ordering
 *
 * ランダムプレイアウトで各候補手の勝率を推定し、
 * αβ探索のMove Orderingに使用します。
 */

#ifndef MONTECARLO_H
#define MONTECARLO_H

#include "defs.h"
#include "board.h"

/*============================================================================
 * 定数定義
 *============================================================================*/

/** デフォルトの総プレイアウト回数 */
#define MC_DEFAULT_PLAYOUTS 75000

/*============================================================================
 * 構造体定義
 *============================================================================*/

/**
 * @brief 候補手とその評価結果
 */
typedef struct {
    Position move;      /**< 候補手 */
    int playouts;       /**< プレイアウト回数 */
    int wins;           /**< 勝利数 */
    double win_rate;    /**< 勝率 */
} MCMove;

/**
 * @brief モンテカルロ評価の結果
 */
typedef struct {
    MCMove moves[MAX_MOVES];  /**< 評価済みの手（勝率順） */
    int move_count;           /**< 手の数 */
    int total_playouts;       /**< 総プレイアウト回数 */
} MCResult;

/*============================================================================
 * 関数プロトタイプ
 *============================================================================*/

/**
 * @brief 乱数シードを初期化
 */
void mc_init(void);

/**
 * @brief 候補手をモンテカルロ法で評価し、勝率順にソート
 *
 * @param board 現在の盤面
 * @param moves 候補手の配列
 * @param move_count 候補手の数
 * @param total_playouts 総プレイアウト回数
 * @param result 評価結果を格納する構造体
 */
void mc_evaluate_moves(const Board *board, const Position moves[], int move_count,
                       int total_playouts, MCResult *result);

/**
 * @brief 1回のプレイアウトを実行
 *
 * 現在の盤面からランダムに手を選び続け、ゲーム終了まで進める。
 *
 * @param board 盤面（コピーして使用）
 * @param is_my_turn 現在が自分の手番かどうか
 * @return int 1: 自分の勝ち, -1: 相手の勝ち, 0: 引き分け
 */
int mc_playout(const Board *board, bool is_my_turn);

#endif /* MONTECARLO_H */
