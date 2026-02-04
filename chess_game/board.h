/**
 * @file board.h
 * @brief 盤面操作のヘッダファイル
 * 
 * 盤面の初期化、コピー、表示などの操作を提供します。
 */

#ifndef BOARD_H
#define BOARD_H

#include "defs.h"

/*============================================================================
 * 関数プロトタイプ
 *============================================================================*/

/**
 * @brief 盤面を初期化する
 * 
 * @param board 初期化する盤面
 * @param width 盤面の幅
 * @param height 盤面の高さ
 * @param piece 使用する駒の種類
 * @param start_x 開始X座標
 * @param start_y 開始Y座標
 */
void board_init(Board *board, int width, int height, 
                PieceType piece, int start_x, int start_y);

/**
 * @brief 盤面をコピーする
 * 
 * @param dest コピー先
 * @param src コピー元
 */
void board_copy(Board *dest, const Board *src);

/**
 * @brief 盤面を表示する
 * 
 * @param board 表示する盤面
 */
void board_print(const Board *board);

/**
 * @brief 指定位置が訪問済みかどうかを確認
 * 
 * @param board 盤面
 * @param x X座標
 * @param y Y座標
 * @return true 訪問済み
 * @return false 未訪問
 */
bool board_is_visited(const Board *board, int x, int y);

/**
 * @brief 指定位置に移動可能かどうかを確認
 * 
 * @param board 盤面
 * @param x X座標
 * @param y Y座標
 * @return true 移動可能
 * @return false 移動不可（範囲外または訪問済み）
 */
bool board_can_move_to(const Board *board, int x, int y);

/**
 * @brief 駒を移動させる
 * 
 * @param board 盤面
 * @param new_x 移動先X座標
 * @param new_y 移動先Y座標
 */
void board_move(Board *board, int new_x, int new_y);

/**
 * @brief 駒の移動を取り消す（Undo）
 * 
 * @param board 盤面
 * @param prev_x 移動前のX座標
 * @param prev_y 移動前のY座標
 * @param curr_x 現在のX座標（取り消す移動先）
 * @param curr_y 現在のY座標（取り消す移動先）
 */
void board_unmove(Board *board, int prev_x, int prev_y, int curr_x, int curr_y);

/**
 * @brief キャッシュされたビットマップを取得
 * 
 * @param board 盤面
 * @return uint64_t ビットマップ
 */
uint64_t board_get_bitmap(const Board *board);

#endif /* BOARD_H */
