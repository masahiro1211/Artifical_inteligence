/**
 * @file symmetry.h
 * @brief 対称性処理モジュール
 *
 * 正方形盤面の8対称性（D8群: 4回転 × 2鏡像）を扱います。
 * - 座標・ビットマップの変換
 * - 正規化（8対称形の代表元を選択）
 * - 初期位置の代表元判定
 * - 初手の対称クラス分類
 */

#ifndef SYMMETRY_H
#define SYMMETRY_H

#include "defs.h"
#include <stdint.h>

/*============================================================================
 * 定数定義
 *============================================================================*/

/** D8群の変換の数 */
#define SYMMETRY_COUNT 8

/** 対称クラスの最大数（初手用） */
#define MAX_SYMMETRY_CLASSES 64

/*============================================================================
 * 変換ID
 *============================================================================*/

/**
 * 変換ID:
 *   0: 恒等変換     (x, y)
 *   1: 90°回転      (n-1-y, x)
 *   2: 180°回転     (n-1-x, n-1-y)
 *   3: 270°回転     (y, n-1-x)
 *   4: 水平反転     (n-1-x, y)
 *   5: 対角反転     (n-1-y, n-1-x)  [水平+90°]
 *   6: 垂直反転     (x, n-1-y)      [水平+180°]
 *   7: 副対角反転   (y, x)          [水平+270°]
 */
typedef enum {
    SYM_IDENTITY = 0,
    SYM_ROT90    = 1,
    SYM_ROT180   = 2,
    SYM_ROT270   = 3,
    SYM_FLIP_H   = 4,
    SYM_FLIP_DIAG = 5,
    SYM_FLIP_V   = 6,
    SYM_FLIP_ANTIDIAG = 7
} SymmetryTransform;

/*============================================================================
 * 構造体定義
 *============================================================================*/

/**
 * @brief 対称クラスの情報
 */
typedef struct {
    Position representative;    /**< 代表元の移動先 */
    int multiplicity;           /**< このクラスに属する手の数 */
} SymmetryClass;

/**
 * @brief 初手の対称クラス分類結果
 */
typedef struct {
    SymmetryClass classes[MAX_SYMMETRY_CLASSES];  /**< 各クラス */
    int class_count;                              /**< クラス数 */
    int total_moves;                              /**< 元の手の総数 */
} MoveSymmetryInfo;

/*============================================================================
 * 座標変換
 *============================================================================*/

/**
 * @brief 座標を変換する
 *
 * @param x X座標
 * @param y Y座標
 * @param n 盤面サイズ
 * @param transform 変換ID
 * @param out_x 変換後X座標
 * @param out_y 変換後Y座標
 */
void sym_transform_coord(int x, int y, int n, int transform,
                         int *out_x, int *out_y);

/**
 * @brief ビットマップを変換する
 *
 * @param bitmap 元のビットマップ
 * @param n 盤面サイズ
 * @param transform 変換ID
 * @return uint64_t 変換後のビットマップ
 */
uint64_t sym_transform_bitmap(uint64_t bitmap, int n, int transform);

/*============================================================================
 * 正規化
 *============================================================================*/

/**
 * @brief 局面を正規化する（8対称形の辞書順最小）
 *
 * @param bitmap 訪問済みビットマップ
 * @param pos 現在位置（y * n + x）
 * @param n 盤面サイズ
 * @param out_bitmap 正規化後のビットマップ
 * @param out_pos 正規化後の位置
 */
void sym_normalize_state(uint64_t bitmap, int pos, int n,
                         uint64_t *out_bitmap, int *out_pos);

/*============================================================================
 * 初期位置の対称性
 *============================================================================*/

/**
 * @brief 位置が8対称性の代表元かどうかを判定
 *
 * 8つの対称変換のうち、辞書順最小の位置のみがtrue。
 * 例: 5×5盤面では25位置 → 6代表元
 *
 * @param x X座標
 * @param y Y座標
 * @param n 盤面サイズ
 * @return true 代表元である
 * @return false 代表元でない
 */
bool sym_is_representative_position(int x, int y, int n);

/**
 * @brief 対称位置すべてに値をコピーする
 *
 * @param result_map 結果を格納する配列
 * @param x X座標
 * @param y Y座標
 * @param n 盤面サイズ
 * @param value 設定する値
 */
void sym_copy_to_symmetric_positions(bool result_map[MAX_BOARD_SIZE][MAX_BOARD_SIZE],
                                     int x, int y, int n, bool value);

/*============================================================================
 * 初手の対称性削減（新機能）
 *============================================================================*/

/**
 * @brief 初期位置の安定化群のサイズを取得
 *
 * 安定化群 = その位置を不動にする変換の集合
 * - 中心: 8（全変換が不動）
 * - 辺の中点: 2（恒等変換と1つの反転）
 * - 角: 2（恒等変換と対角反転）
 * - 一般位置: 1（恒等変換のみ）
 *
 * @param x X座標
 * @param y Y座標
 * @param n 盤面サイズ
 * @return int 安定化群のサイズ
 */
int sym_get_stabilizer_size(int x, int y, int n);

/**
 * @brief 初手を対称クラスに分類し、代表元のみを返す
 *
 * 初期位置の対称性を利用して、同値な手を1つにまとめます。
 * 例: 中心からの初手は8分の1に削減可能。
 *
 * @param start_x 初期位置X
 * @param start_y 初期位置Y
 * @param n 盤面サイズ
 * @param moves 元の合法手配列
 * @param move_count 元の合法手数
 * @param info 分類結果を格納する構造体
 */
void sym_classify_root_moves(int start_x, int start_y, int n,
                             const Position moves[], int move_count,
                             MoveSymmetryInfo *info);

#endif /* SYMMETRY_H */
