/**
 * @file pieces.h
 * @brief 駒の動きを定義するヘッダファイル
 * 
 * 各駒タイプの合法手生成を提供します。
 */

#ifndef PIECES_H
#define PIECES_H

#include "defs.h"
#include "board.h"

/*============================================================================
 * 定数定義
 *============================================================================*/

/** 1回の局面で生成可能な最大手数 */
#define MAX_MOVES 256

/*============================================================================
 * 関数プロトタイプ
 *============================================================================*/

/**
 * @brief 指定された駒の合法手をすべて生成する
 * 
 * @param board 現在の盤面
 * @param moves 生成した手を格納する配列
 * @return int 生成した手の数
 */
int generate_moves(const Board *board, Position moves[]);

/**
 * @brief 駒の種類を文字列で取得する
 * 
 * @param piece 駒の種類
 * @return const char* 駒の名前
 */
const char* piece_to_string(PieceType piece);

/**
 * @brief 文字列から駒の種類を取得する
 * 
 * @param str 駒を表す文字列
 * @return PieceType 駒の種類（無効な場合は-1）
 */
PieceType string_to_piece(const char *str);

#endif /* PIECES_H */
