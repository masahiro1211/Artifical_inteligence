/**
 * @file transposition.h
 * @brief トランスポジションテーブルのヘッダファイル
 * 
 * 同一局面の再計算を回避するためのハッシュテーブルを提供します。
 * 局面は「現在位置 + 訪問済みマスのビットマップ」で一意に識別されます。
 */

#ifndef TRANSPOSITION_H
#define TRANSPOSITION_H

#include "defs.h"
#include <stdint.h>

/*============================================================================
 * 定数定義
 *============================================================================*/

/** トランスポジションテーブルのサイズ（素数が望ましい） */
#define TT_SIZE 10000019

/** エントリが有効かどうかのフラグ */
#define TT_VALID   1
#define TT_INVALID 0

/*============================================================================
 * 構造体定義
 *============================================================================*/

/**
 * @brief トランスポジションテーブルのエントリ
 */
typedef struct {
    uint64_t visited_bitmap;  /**< 訪問済みマスのビットマップ */
    int current_pos;          /**< 現在位置（y * width + x） */
    int8_t eval;              /**< 評価値 */
    uint8_t valid;            /**< エントリが有効かどうか */
} TTEntry;

/*============================================================================
 * 関数プロトタイプ
 *============================================================================*/

/**
 * @brief トランスポジションテーブルを初期化
 */
void tt_init(void);

/**
 * @brief 対称性を有効化（正方形盤面のみ）
 * 
 * @param board_size 盤面サイズ
 * @param use_symmetry 対称性を使うかどうか
 */
void tt_set_symmetry(int board_size, bool use_symmetry);

/**
 * @brief トランスポジションテーブルをクリア
 */
void tt_clear(void);

/**
 * @brief 盤面からビットマップを生成
 * 
 * @param board 盤面
 * @return uint64_t 訪問済みマスのビットマップ
 */
uint64_t board_to_bitmap(const Board *board);

/**
 * @brief トランスポジションテーブルを検索
 * 
 * @param board 盤面
 * @param is_maximizing 現在のプレイヤーがMAXかどうか
 * @param eval 見つかった場合の評価値を格納
 * @return true 見つかった
 * @return false 見つからなかった
 */
bool tt_lookup(const Board *board, bool is_maximizing, int *eval);

/**
 * @brief トランスポジションテーブルに保存
 * 
 * @param board 盤面
 * @param is_maximizing 現在のプレイヤーがMAXかどうか
 * @param eval 評価値
 */
void tt_store(const Board *board, bool is_maximizing, int eval);

/**
 * @brief トランスポジションテーブルの統計を表示
 */
void tt_print_stats(void);

#endif /* TRANSPOSITION_H */
