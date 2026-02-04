/**
 * @file solver.h
 * @brief αβ探索エンジンのヘッダファイル
 * 
 * ゲームの勝敗判定を行うαβ法を提供します。
 */

#ifndef SOLVER_H
#define SOLVER_H

#include "defs.h"
#include "board.h"

/*============================================================================
 * 構造体定義
 *============================================================================*/

/**
 * @brief 探索結果を保持する構造体
 */
typedef struct {
    GameResult result;      /**< ゲーム結果 */
    long long nodes_searched;  /**< 探索したノード数 */
    Position best_move;     /**< 最善手（探索開始時のみ有効） */
} SolveResult;

/*============================================================================
 * 関数プロトタイプ
 *============================================================================*/

/**
 * @brief αβ法でゲームを解析する
 * 
 * 指定された盤面から、先手必勝か後手必勝かを判定します。
 * 
 * @param board 解析する盤面
 * @param verbose 詳細出力モード
 * @return SolveResult 探索結果
 */
SolveResult solve(const Board *board, bool verbose);

/**
 * @brief すべての初期位置を探索し、先手必勝となる位置を列挙する
 * 
 * @param width 盤面の幅
 * @param height 盤面の高さ
 * @param piece 駒の種類
 * @param verbose 詳細出力モード
 */
void solve_all_positions(int width, int height, PieceType piece, bool verbose);

/**
 * @brief UCTで候補を絞り込んでからαβ法で証明する（ハイブリッド探索）
 * 
 * @param width 盤面の幅
 * @param height 盤面の高さ
 * @param piece 駒の種類
 * @param verbose 詳細出力モード
 */
void solve_with_uct_screening(int width, int height, PieceType piece, bool verbose);

#endif /* SOLVER_H */
