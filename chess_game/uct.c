/**
 * @file uct.c
 * @brief UCT（Upper Confidence bounds applied to Trees）の実装
 * 
 * RUN1/uct.c を参考にした本格的なモンテカルロ木探索。
 * 
 * 実装の要点:
 * - 木構造でゲーム状態を管理
 * - UCB1公式で探索と活用のバランスを取る
 * - プレイアウト回数が閾値を超えたらノードを展開
 * - 結果をバックプロパゲーションで親に伝える
 */

#include "uct.h"
#include "board.h"
#include "pieces.h"
#include <stdlib.h>
#include <math.h>
#include <time.h>
#include <float.h>

/*============================================================================
 * 静的変数
 *============================================================================*/

static bool g_rand_initialized = false;

/*============================================================================
 * 内部関数
 *============================================================================*/

/**
 * @brief 乱数を初期化
 */
static void init_random(void)
{
    if (!g_rand_initialized) {
        srand((unsigned int)time(NULL));
        g_rand_initialized = true;
    }
}

/*============================================================================
 * ノード管理関数
 *============================================================================*/

/**
 * @brief 新しいUCTノードを作成
 */
UCTNode *uct_create_node(UCTNode *parent, const Board *board, Position move)
{
    UCTNode *node = (UCTNode *)malloc(sizeof(UCTNode));
    if (node == NULL) {
        fprintf(stderr, "Error: Failed to allocate UCTNode\n");
        return NULL;
    }
    
    node->parent = parent;
    node->num_children = 0;
    node->expanded = false;
    for (int i = 0; i < UCT_MAX_CHILDREN; i++) {
        node->children[i] = NULL;
    }
    
    node->move = move;
    if (board != NULL) {
        board_copy(&node->board, board);
    }
    
    node->playout_count = 0;
    node->win_count = 0;
    
    return node;
}

/**
 * @brief UCT木全体を再帰的に解放
 */
void uct_free_tree(UCTNode *node)
{
    if (node == NULL) return;
    
    for (int i = 0; i < node->num_children; i++) {
        uct_free_tree(node->children[i]);
    }
    free(node);
}

/*============================================================================
 * UCB1計算
 *============================================================================*/

/**
 * @brief UCB1値を計算
 * 
 * UCB1 = 勝率 + C × √(ln(総プレイアウト数) / ノードのプレイアウト数)
 * 
 * 勝率が高いノードを優先しつつ、まだ試行が少ないノードも探索します。
 */
double uct_calc_ucb1(double win_rate, int total_playouts, int node_playouts)
{
    if (node_playouts == 0) {
        return DBL_MAX;  /* 未探索ノードは最優先 */
    }
    
    double exploitation = win_rate;
    double exploration = UCT_C * sqrt(log((double)total_playouts) / node_playouts);
    
    return exploitation + exploration;
}

/*============================================================================
 * 木の操作
 *============================================================================*/

/**
 * @brief UCB1値が最大の子ノードを選択
 * 
 * is_max_player が true の場合は勝率をそのまま使い、
 * false の場合は相手視点なので (1 - 勝率) を使います。
 */
UCTNode *uct_select_child(UCTNode *node, bool is_max_player)
{
    if (node->num_children == 0) {
        return NULL;
    }
    
    UCTNode *best_child = NULL;
    double best_ucb = -DBL_MAX;
    
    /* 親の総プレイアウト数を計算 */
    int total_playouts = 0;
    for (int i = 0; i < node->num_children; i++) {
        total_playouts += node->children[i]->playout_count;
    }
    
    for (int i = 0; i < node->num_children; i++) {
        UCTNode *child = node->children[i];
        
        double win_rate = 0.5;
        if (child->playout_count > 0) {
            /* 自分視点の勝率に変換 */
            win_rate = (double)child->win_count / child->playout_count;
            if (!is_max_player) {
                win_rate = 1.0 - win_rate;  /* 相手視点なら反転 */
            }
        }
        
        double ucb = uct_calc_ucb1(win_rate, total_playouts, child->playout_count);
        
        if (ucb > best_ucb) {
            best_ucb = ucb;
            best_child = child;
        }
    }
    
    return best_child;
}

/**
 * @brief ノードの子を展開
 * 
 * 可能な全ての手に対して子ノードを作成します。
 */
void uct_expand(UCTNode *node)
{
    if (node->expanded) {
        return;
    }
    
    Position moves[MAX_MOVES];
    int move_count = generate_moves(&node->board, moves);
    
    for (int i = 0; i < move_count && node->num_children < UCT_MAX_CHILDREN; i++) {
        /* 子の盤面を作成 */
        Board child_board;
        board_copy(&child_board, &node->board);
        board_move(&child_board, moves[i].x, moves[i].y);
        
        /* 子ノードを作成 */
        UCTNode *child = uct_create_node(node, &child_board, moves[i]);
        if (child != NULL) {
            node->children[node->num_children++] = child;
        }
    }
    
    node->expanded = true;
}

/*============================================================================
 * プレイアウト
 *============================================================================*/

/**
 * @brief ランダムプレイアウトを実行
 * 
 * 終局まで交互にランダムな手を選んで進め、結果を返します。
 * 動けなくなった側が負けです。
 */
int uct_playout(const Board *board, bool is_first_player)
{
    Board temp;
    board_copy(&temp, board);
    
    bool current_is_first = is_first_player;
    
    while (1) {
        Position moves[MAX_MOVES];
        int move_count = generate_moves(&temp, moves);
        
        if (move_count == 0) {
            /* 動けなくなった側の負け */
            return current_is_first ? 0 : 1;
        }
        
        /* ランダムに手を選択 */
        int idx = rand() % move_count;
        board_move(&temp, moves[idx].x, moves[idx].y);
        
        current_is_first = !current_is_first;
    }
}

/*============================================================================
 * バックプロパゲーション
 *============================================================================*/

/**
 * @brief 結果を親ノードに伝播
 * 
 * プレイアウトの結果を、葉ノードからルートまで遡って反映します。
 */
void uct_backpropagate(UCTNode *node, int result)
{
    while (node != NULL) {
        node->playout_count++;
        node->win_count += result;  /* 先手勝ちなら+1 */
        node = node->parent;
    }
}

/*============================================================================
 * UCT探索メイン
 *============================================================================*/

/**
 * @brief 木を降りて候補ノードを見つける（Selection + Expansion）
 * 
 * UCB1で子ノードを選択しながら木を降り、
 * 展開すべきノードまたは葉ノードに到達したらそこを返します。
 */
static UCTNode *uct_search_candidate(UCTNode *node, bool is_first_player)
{
    /* 終端ノード（合法手がない）の場合 */
    Position moves[MAX_MOVES];
    int move_count = generate_moves(&node->board, moves);
    if (move_count == 0) {
        return node;
    }
    
    /* 未展開かつ閾値未満ならここでプレイアウト */
    if (!node->expanded && node->playout_count < UCT_EXPAND_THRESHOLD) {
        return node;
    }
    
    /* 展開されていなければ展開 */
    if (!node->expanded) {
        uct_expand(node);
    }
    
    /* 子がなければ終端 */
    if (node->num_children == 0) {
        return node;
    }
    
    /* UCB1で最良の子を選択して再帰 */
    UCTNode *best_child = uct_select_child(node, is_first_player);
    if (best_child == NULL) {
        return node;
    }
    
    return uct_search_candidate(best_child, !is_first_player);
}

/**
 * @brief UCT探索を実行
 */
double uct_search(int width, int height, PieceType piece,
                  int start_x, int start_y, int max_playouts)
{
    init_random();
    
    /* ルートノードを作成 */
    Board root_board;
    board_init(&root_board, width, height, piece, start_x, start_y);
    
    Position root_move = {start_x, start_y};
    UCTNode *root = uct_create_node(NULL, &root_board, root_move);
    if (root == NULL) {
        return 0.5;
    }
    
    /* メインループ：指定回数プレイアウト */
    for (int i = 0; i < max_playouts; i++) {
        /* 1. Selection & Expansion: 候補ノードを見つける */
        UCTNode *leaf = uct_search_candidate(root, true);
        
        /* 2. Simulation: ランダムプレイアウト */
        /* ルートからの深さを計算して手番を決定 */
        int depth = 0;
        UCTNode *temp = leaf;
        while (temp != root && temp->parent != NULL) {
            depth++;
            temp = temp->parent;
        }
        bool is_first_turn = (depth % 2 == 0);
        
        int result = uct_playout(&leaf->board, is_first_turn);
        
        /* 3. Backpropagation: 結果を伝播 */
        uct_backpropagate(leaf, result);
    }
    
    /* 勝率を計算 */
    double win_rate = 0.5;
    if (root->playout_count > 0) {
        win_rate = (double)root->win_count / root->playout_count;
    }
    
    /* 木を解放 */
    uct_free_tree(root);
    
    return win_rate;
}

/*============================================================================
 * 公開関数
 *============================================================================*/

/**
 * @brief 全位置を評価し、有望な候補を返す
 */
int uct_find_candidates(int width, int height, PieceType piece,
                        UCTResult results[], int max_results, double threshold)
{
    init_random();
    
    int count = 0;
    
    printf("UCT Screening (threshold: %.0f%%, %d playouts/pos)...\n", 
           threshold * 100, UCT_PLAYOUT_MAX);
    
    for (int y = 0; y < height && count < max_results; y++) {
        for (int x = 0; x < width && count < max_results; x++) {
            double win_rate = uct_search(width, height, piece,
                                         x, y, UCT_PLAYOUT_MAX);
            
            printf("  (%d, %d): %.1f%%", x, y, win_rate * 100);
            
            if (win_rate >= threshold) {
                results[count].x = x;
                results[count].y = y;
                results[count].win_rate = win_rate;
                results[count].playouts = UCT_PLAYOUT_MAX;
                count++;
                printf(" -> Candidate!");
            }
            printf("\n");
        }
    }
    
    printf("Found %d candidates\n\n", count);
    return count;
}
