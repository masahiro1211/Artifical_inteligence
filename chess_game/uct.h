/**
 * @file uct.h
 * @brief UCT（Upper Confidence bounds applied to Trees）のヘッダファイル
 * 
 * RUN1/uct.c を参考にした本格的なモンテカルロ木探索の実装。
 * UCB1公式を用いて探索と活用のバランスをとり、有望な手を効率的に発見します。
 * 
 * アルゴリズム概要:
 * 1. Selection: UCB1値が最大の子ノードを選択して木を下る
 * 2. Expansion: プレイアウト回数が閾値を超えたら子ノードを展開
 * 3. Simulation: 葉ノードからランダムプレイアウトで結果を得る
 * 4. Backpropagation: 結果を親ノードに遡って反映
 */

#ifndef UCT_H
#define UCT_H

#include "defs.h"
#include "board.h"

/*============================================================================
 * 定数定義
 *============================================================================*/

/** 総プレイアウト回数の上限 */
#define UCT_PLAYOUT_MAX      5000

/** ノード展開の閾値（この回数プレイアウトされたら子を展開） */
#define UCT_EXPAND_THRESHOLD 10

/** UCB1の探索パラメータ C（大きいほど探索重視） */
#define UCT_C                1.4

/** 子ノードの最大数 */
#define UCT_MAX_CHILDREN     64

/** 候補とみなす勝率の閾値 */
#define UCT_WIN_RATE_THRESHOLD 0.35

/*============================================================================
 * 構造体定義
 *============================================================================*/

/**
 * @brief UCT木のノード
 * 
 * モンテカルロ木探索の各ノードを表現します。
 * 親子関係を保持し、プレイアウト結果を蓄積します。
 */
typedef struct UCTNode {
    struct UCTNode *parent;                   /**< 親ノード（ルートはNULL） */
    struct UCTNode *children[UCT_MAX_CHILDREN]; /**< 子ノードの配列 */
    int num_children;                         /**< 子ノード数 */
    bool expanded;                            /**< 子ノードが展開済みか */
    
    Position move;                            /**< このノードへの手 */
    Board board;                              /**< このノードでの盤面状態 */
    
    int playout_count;                        /**< このノードを通過したプレイアウト数 */
    int win_count;                            /**< このノード視点での勝利数 */
} UCTNode;

/**
 * @brief UCT評価結果
 */
typedef struct {
    int x;              /**< X座標 */
    int y;              /**< Y座標 */
    double win_rate;    /**< 勝率 */
    int playouts;       /**< プレイアウト回数 */
} UCTResult;

/*============================================================================
 * 関数プロトタイプ
 *============================================================================*/

/**
 * @brief 新しいUCTノードを作成
 * 
 * @param parent 親ノード（ルートの場合はNULL）
 * @param board 盤面状態
 * @param move このノードに至る手
 * @return UCTNode* 作成されたノード
 */
UCTNode *uct_create_node(UCTNode *parent, const Board *board, Position move);

/**
 * @brief UCT木全体を解放
 * 
 * @param node ルートノード
 */
void uct_free_tree(UCTNode *node);

/**
 * @brief UCB1値を計算
 * 
 * UCB1 = 勝率 + C × √(ln(親のプレイアウト数) / 自分のプレイアウト数)
 * 
 * @param win_rate 勝率（0.0〜1.0）
 * @param total_playouts 親ノードのプレイアウト数
 * @param node_playouts このノードのプレイアウト数
 * @return double UCB1値
 */
double uct_calc_ucb1(double win_rate, int total_playouts, int node_playouts);

/**
 * @brief UCB1値が最大の子ノードを選択
 * 
 * @param node 親ノード
 * @param is_max_player 最大化プレイヤーの手番か
 * @return UCTNode* 選択された子ノード
 */
UCTNode *uct_select_child(UCTNode *node, bool is_max_player);

/**
 * @brief ノードの子を展開
 * 
 * @param node 展開するノード
 */
void uct_expand(UCTNode *node);

/**
 * @brief ランダムプレイアウトを実行
 * 
 * @param board 開始盤面
 * @param is_first_player 先手の手番から開始するか
 * @return int 1: 先手勝ち, 0: 後手勝ち
 */
int uct_playout(const Board *board, bool is_first_player);

/**
 * @brief 結果を親ノードに伝播
 * 
 * @param node 開始ノード
 * @param result プレイアウト結果（1: 先手勝ち, 0: 後手勝ち）
 */
void uct_backpropagate(UCTNode *node, int result);

/**
 * @brief UCT探索を実行
 * 
 * @param width 盤面の幅
 * @param height 盤面の高さ
 * @param piece 駒の種類
 * @param start_x 開始X座標
 * @param start_y 開始Y座標
 * @param max_playouts 最大プレイアウト回数
 * @return double 先手の勝率（0.0〜1.0）
 */
double uct_search(int width, int height, PieceType piece,
                  int start_x, int start_y, int max_playouts);

/**
 * @brief 全位置を評価し、有望な候補を返す
 * 
 * @param width 盤面の幅
 * @param height 盤面の高さ
 * @param piece 駒の種類
 * @param results 結果を格納する配列
 * @param max_results 配列の最大サイズ
 * @param threshold 候補とみなす勝率の閾値
 * @return int 見つかった候補の数
 */
int uct_find_candidates(int width, int height, PieceType piece,
                        UCTResult results[], int max_results, double threshold);

#endif /* UCT_H */
