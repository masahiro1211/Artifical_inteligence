/**
 * @file defs.h
 * @brief 共通の定数・構造体定義
 * 
 * プログラム全体で使用する定数、列挙型、構造体を定義します。
 */

#ifndef DEFS_H
#define DEFS_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>

/*============================================================================
 * 定数定義
 *============================================================================*/

/** 盤面の最大サイズ（幅・高さそれぞれ） */
#define MAX_BOARD_SIZE 8

/** 盤面の最大マス数 */
#define MAX_CELLS (MAX_BOARD_SIZE * MAX_BOARD_SIZE)

/** 1回の局面で生成可能な最大手数 */
#define MAX_MOVES 256

/** αβ法で使用する評価値の上限・下限 */
#define MAXINT 127
#define MININT -128

/*============================================================================
 * 列挙型定義
 *============================================================================*/

/**
 * @brief 駒の種類
 */
typedef enum {
    PIECE_ROOK,    /**< ルーク（飛車）: 縦横に移動 */
    PIECE_KING,    /**< キング（王将）: 縦横斜めに1マス */
    PIECE_QUEEN,   /**< クィーン: 縦横斜めに移動 */
    PIECE_KNIGHT,  /**< ナイト: L字型に移動 */
    PIECE_COUNT    /**< 駒の種類数（番兵） */
} PieceType;

/**
 * @brief ゲームの結果
 */
typedef enum {
    RESULT_FIRST_WIN,   /**< 先手必勝 */
    RESULT_SECOND_WIN,  /**< 後手必勝 */
    RESULT_UNKNOWN      /**< 未確定（探索中） */
} GameResult;

/**
 * @brief プレイヤーの手番
 */
typedef enum {
    PLAYER_FIRST,   /**< 先手（MAX側） */
    PLAYER_SECOND   /**< 後手（MIN側） */
} Player;

/*============================================================================
 * 構造体定義
 *============================================================================*/

/**
 * @brief 盤面上の位置を表す構造体
 */
typedef struct {
    int x;  /**< X座標（横方向、0から幅-1） */
    int y;  /**< Y座標（縦方向、0から高さ-1） */
} Position;

/**
 * @brief 移動（差分）を表す構造体
 */
typedef struct {
    int dx;  /**< X方向の差分 */
    int dy;  /**< Y方向の差分 */
} Move;

/**
 * @brief 盤面の状態を表す構造体
 * 
 * ビットマップをキャッシュして高速化
 */
typedef struct {
    int width;                      /**< 盤面の幅 */
    int height;                     /**< 盤面の高さ */
    bool visited[MAX_BOARD_SIZE][MAX_BOARD_SIZE];  /**< 訪問済みマス */
    Position current;               /**< 現在の駒の位置 */
    PieceType piece;                /**< 駒の種類 */
    uint64_t bitmap;                /**< 訪問済みビットマップ（キャッシュ） */
} Board;

/**
 * @brief ゲーム設定を保持する構造体
 */
typedef struct {
    int width;          /**< 盤面の幅 */
    int height;         /**< 盤面の高さ */
    PieceType piece;    /**< 使用する駒 */
    Position start;     /**< 開始位置 */
    bool search_all;    /**< 全探索モードかどうか */
    bool verbose;       /**< 詳細出力モード */
} GameConfig;

/*============================================================================
 * マクロ定義
 *============================================================================*/

/** 手番を切り替える */
#define TOGGLE_PLAYER(p) ((p) == PLAYER_FIRST ? PLAYER_SECOND : PLAYER_FIRST)

/** 座標が盤面内かチェック */
#define IN_BOUNDS(x, y, w, h) ((x) >= 0 && (x) < (w) && (y) >= 0 && (y) < (h))

/** 最大値を返す */
#define MAX(a, b) ((a) > (b) ? (a) : (b))

/** 最小値を返す */
#define MIN(a, b) ((a) < (b) ? (a) : (b))

#endif /* DEFS_H */
