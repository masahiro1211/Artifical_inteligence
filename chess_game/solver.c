/**
 * @file solver.c
 * @brief αβ探索エンジンの実装
 */

#include "solver.h"
#include "pieces.h"
#include "transposition.h"

/*============================================================================
 * 静的変数
 *============================================================================*/

/** 探索ノード数のカウンタ */
static long long g_nodes_searched = 0;

/** トランスポジションテーブルを使うかどうか */
static bool g_use_tt = true;

/** 枝刈りされた回数のカウンタ */
static long long g_cutoffs = 0;

/*============================================================================
 * Move Ordering用構造体
 *============================================================================*/

/**
 * @brief 手とそのスコアを保持する構造体
 */
typedef struct {
    Position move;
    int score;
} ScoredMove;

/*============================================================================
 * 評価関数（Move Ordering用）
 *============================================================================*/

/**
 * @brief ナイトの位置スコアを計算
 * 
 * ナイトは端だと移動先が制限される：
 * - 角(0,0): 最大2手
 * - 端(0,3): 最大4手  
 * - 中央(3,3): 最大8手
 * 
 * この関数は「相手を端に追い込むほど有利」を表現
 */
static int knight_position_penalty(int x, int y, int width, int height)
{
    /* 端からの距離 */
    int dist_x = MIN(x, width - 1 - x);
    int dist_y = MIN(y, height - 1 - y);
    
    /* ナイトの理論的な最大手数に基づくペナルティ */
    /* 距離0（端）: -20, 距離1: -10, 距離2+: 0 */
    int penalty = 0;
    if (dist_x == 0) penalty -= 10;
    if (dist_x == 1) penalty -= 5;
    if (dist_y == 0) penalty -= 10;
    if (dist_y == 1) penalty -= 5;
    
    return penalty;
}

/**
 * @brief 手のスコアを計算（軽量版）
 * 
 * 盤面コピーなしで高速に計算。
 * Undo方式を使用して評価後に元に戻す。
 * 
 * 評価基準:
 * - 相手の合法手数（少ないほど良い）
 * - ナイトの場合: 相手を端に追い込むボーナス
 */
static int evaluate_move_fast(Board *board, Position move)
{
    int prev_x = board->current.x;
    int prev_y = board->current.y;
    
    /* 移動を適用 */
    board_move(board, move.x, move.y);
    
    /* 相手の機動性（合法手数）を計算 */
    Position opponent_moves[MAX_MOVES];
    int opponent_mobility = generate_moves(board, opponent_moves);
    
    /* 移動を取り消し */
    board_unmove(board, prev_x, prev_y, move.x, move.y);
    
    /* 相手が動けない = 即勝利 */
    if (opponent_mobility == 0) {
        return 1000;
    }
    
    /* 基本スコア = 相手の手が少ないほど高い */
    int score = 100 - opponent_mobility * 10;
    
    /* ナイトの場合: 相手を端に追い込むボーナス */
    if (board->piece == PIECE_KNIGHT) {
        /* 移動先（＝相手の次の位置）のペナルティを加算 */
        score -= knight_position_penalty(move.x, move.y, board->width, board->height);
    }
    
    return score;
}

/**
 * @brief 手をスコア順にソート（降順）
 */
static void sort_moves(ScoredMove moves[], int count)
{
    /* シンプルな挿入ソート（手数が少ないので十分高速） */
    for (int i = 1; i < count; i++) {
        ScoredMove temp = moves[i];
        int j = i - 1;
        while (j >= 0 && moves[j].score < temp.score) {
            moves[j + 1] = moves[j];
            j--;
        }
        moves[j + 1] = temp;
    }
}

/*============================================================================
 * 内部関数
 *============================================================================*/

/**
 * @brief αβ法による再帰探索（Undo方式 + Move Ordering）
 * 
 * @param board 現在の盤面（直接変更してUndoする）
 * @param is_maximizing 現在のプレイヤーがMAX（先手）かどうか
 * @param alpha αカット用の値
 * @param beta βカット用の値
 * @param best_move 最善手を格納するポインタ（NULLでも可）
 * @param depth 現在の深さ（Move Orderingの制御用）
 * @return int 評価値（1: 現在手番の勝ち, -1: 現在手番の負け）
 */
static int alpha_beta(Board *board, bool is_maximizing, 
                      int alpha, int beta, Position *best_move, int depth)
{
    g_nodes_searched++;

    /* トランスポジションテーブルをチェック（ルートノード以外） */
    if (g_use_tt && best_move == NULL) {
        int cached_eval;
        if (tt_lookup(board, is_maximizing, &cached_eval)) {
            return cached_eval;
        }
    }

    /* 合法手を生成 */
    Position raw_moves[MAX_MOVES];
    int move_count = generate_moves(board, raw_moves);

    /* 合法手がない = 動けない = 負け */
    if (move_count == 0) {
        /* 現在の手番が動けない = 現在の手番の負け */
        int result = is_maximizing ? -1 : 1;
        if (g_use_tt) {
            tt_store(board, is_maximizing, result);
        }
        return result;
    }

    /* Move Ordering: 浅い深さでは手をスコア順にソート */
    ScoredMove scored_moves[MAX_MOVES];
    if (depth < 6) {  /* 浅い部分のみでMove Orderingを適用 */
        for (int i = 0; i < move_count; i++) {
            scored_moves[i].move = raw_moves[i];
            scored_moves[i].score = evaluate_move_fast(board, raw_moves[i]);
        }
        sort_moves(scored_moves, move_count);
    } else {
        /* 深い部分はソートなし */
        for (int i = 0; i < move_count; i++) {
            scored_moves[i].move = raw_moves[i];
            scored_moves[i].score = 0;
        }
    }

    int result_eval;
    int prev_x = board->current.x;
    int prev_y = board->current.y;

    if (is_maximizing) {
        /* MAX側（先手）: 最大値を求める */
        int max_eval = MININT;
        Position local_best = {-1, -1};

        for (int i = 0; i < move_count; i++) {
            int move_x = scored_moves[i].move.x;
            int move_y = scored_moves[i].move.y;
            
            /* 手を適用 */
            board_move(board, move_x, move_y);

            /* 再帰探索 */
            int eval = alpha_beta(board, false, alpha, beta, NULL, depth + 1);
            
            /* 手を取り消し */
            board_unmove(board, prev_x, prev_y, move_x, move_y);

            /* 最大値を更新 */
            if (eval > max_eval) {
                max_eval = eval;
                local_best = scored_moves[i].move;
            }

            /* α値を更新 */
            alpha = MAX(alpha, eval);

            /* βカット */
            if (beta <= alpha) {
                g_cutoffs++;
                break;
            }
        }

        /* 最善手を保存 */
        if (best_move != NULL) {
            *best_move = local_best;
        }

        result_eval = max_eval;
    } else {
        /* MIN側（後手）: 最小値を求める */
        int min_eval = MAXINT;
        Position local_best = {-1, -1};

        for (int i = 0; i < move_count; i++) {
            int move_x = scored_moves[i].move.x;
            int move_y = scored_moves[i].move.y;
            
            /* 手を適用 */
            board_move(board, move_x, move_y);

            /* 再帰探索 */
            int eval = alpha_beta(board, true, alpha, beta, NULL, depth + 1);
            
            /* 手を取り消し */
            board_unmove(board, prev_x, prev_y, move_x, move_y);

            /* 最小値を更新 */
            if (eval < min_eval) {
                min_eval = eval;
                local_best = scored_moves[i].move;
            }

            /* β値を更新 */
            beta = MIN(beta, eval);

            /* αカット */
            if (beta <= alpha) {
                g_cutoffs++;
                break;
            }
        }

        /* 最善手を保存 */
        if (best_move != NULL) {
            *best_move = local_best;
        }

        result_eval = min_eval;
    }

    /* トランスポジションテーブルに保存 */
    if (g_use_tt) {
        tt_store(board, is_maximizing, result_eval);
    }

    return result_eval;
}

/*============================================================================
 * 公開関数
 *============================================================================*/

/**
 * @brief αβ法でゲームを解析する
 */
SolveResult solve(const Board *board, bool verbose)
{
    SolveResult result;
    Board work_board;

    /* 探索カウンタをリセット */
    g_nodes_searched = 0;
    g_cutoffs = 0;

    /* トランスポジションテーブルをクリア */
    tt_clear();
    
    /* 正方形盤面なら対称性を有効化 */
    if (board->width == board->height) {
        tt_set_symmetry(board->width, true);
    }

    /* 作業用に盤面をコピー */
    board_copy(&work_board, board);

    /* 探索開始（先手がMAX側、深さ0から開始） */
    int eval = alpha_beta(&work_board, true, MININT, MAXINT, &result.best_move, 0);

    /* 結果を設定 */
    if (eval > 0) {
        result.result = RESULT_FIRST_WIN;
    } else {
        result.result = RESULT_SECOND_WIN;
    }
    result.nodes_searched = g_nodes_searched;

    if (verbose) {
        printf("Nodes searched: %lld\n", g_nodes_searched);
        printf("Cutoffs: %lld\n", g_cutoffs);
        tt_print_stats();
    }

    return result;
}

/*============================================================================
 * 対称性を使った初期位置削減
 *============================================================================*/

/**
 * @brief 位置(x,y)が対称性の代表元かどうかを判定
 * 
 * 正方形盤面で8つの対称変換のうち、辞書順最小の位置のみを調べる
 * 例: 5x5盤面では25位置 → 6代表元のみ
 */
static bool is_representative_position(int x, int y, int n)
{
    /* (x, y) の8対称変換を列挙し、自身が最小かチェック */
    int transforms[8][2];
    transforms[0][0] = x;         transforms[0][1] = y;
    transforms[1][0] = n - 1 - y; transforms[1][1] = x;
    transforms[2][0] = n - 1 - x; transforms[2][1] = n - 1 - y;
    transforms[3][0] = y;         transforms[3][1] = n - 1 - x;
    transforms[4][0] = n - 1 - x; transforms[4][1] = y;
    transforms[5][0] = n - 1 - y; transforms[5][1] = n - 1 - x;
    transforms[6][0] = x;         transforms[6][1] = n - 1 - y;
    transforms[7][0] = y;         transforms[7][1] = x;
    
    for (int t = 1; t < 8; t++) {
        int tx = transforms[t][0];
        int ty = transforms[t][1];
        /* 辞書順比較: まずy、次にx */
        if (ty < y || (ty == y && tx < x)) {
            return false;  /* より小さい対称位置がある */
        }
    }
    return true;
}

/**
 * @brief 対称位置に結果をコピー
 */
static void copy_to_symmetric_positions(bool result_map[MAX_BOARD_SIZE][MAX_BOARD_SIZE],
                                          int x, int y, int n, bool value)
{
    int transforms[8][2];
    transforms[0][0] = x;         transforms[0][1] = y;
    transforms[1][0] = n - 1 - y; transforms[1][1] = x;
    transforms[2][0] = n - 1 - x; transforms[2][1] = n - 1 - y;
    transforms[3][0] = y;         transforms[3][1] = n - 1 - x;
    transforms[4][0] = n - 1 - x; transforms[4][1] = y;
    transforms[5][0] = n - 1 - y; transforms[5][1] = n - 1 - x;
    transforms[6][0] = x;         transforms[6][1] = n - 1 - y;
    transforms[7][0] = y;         transforms[7][1] = x;
    
    for (int t = 0; t < 8; t++) {
        result_map[transforms[t][1]][transforms[t][0]] = value;
    }
}

/**
 * @brief すべての初期位置を探索し、先手必勝となる位置を列挙する
 * 
 * 対称性を活用して探索位置を大幅に削減します。
 */
void solve_all_positions(int width, int height, PieceType piece, bool verbose)
{
    int first_win_count = 0;
    int second_win_count = 0;
    long long total_nodes = 0;
    int positions_searched = 0;

    bool is_square = (width == height);

    printf("\n=== Searching all starting positions ===\n");
    printf("Board: %d x %d\n", width, height);
    printf("Piece: %s\n", piece_to_string(piece));
    if (is_square) {
        printf("Using symmetry reduction (8-fold)\n");
        tt_set_symmetry(width, true);
    }
    printf("\n");

    /* 先手必勝の位置を表示するための配列 */
    bool first_wins[MAX_BOARD_SIZE][MAX_BOARD_SIZE] = {{false}};
    bool searched[MAX_BOARD_SIZE][MAX_BOARD_SIZE] = {{false}};

    /* すべての位置を探索（対称性で削減） */
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            /* 正方形盤面では代表元のみ探索 */
            if (is_square && !is_representative_position(x, y, width)) {
                continue;
            }

            Board board;
            board_init(&board, width, height, piece, x, y);

            SolveResult result = solve(&board, false);
            total_nodes += result.nodes_searched;
            positions_searched++;

            bool is_first_win = (result.result == RESULT_FIRST_WIN);
            
            if (is_square) {
                /* 対称位置にも結果をコピー */
                copy_to_symmetric_positions(first_wins, x, y, width, is_first_win);
                copy_to_symmetric_positions(searched, x, y, width, true);
            } else {
                first_wins[y][x] = is_first_win;
                searched[y][x] = true;
            }

            if (verbose) {
                if (is_first_win) {
                    printf("(%d, %d): FIRST PLAYER WINS\n", x, y);
                } else {
                    printf("(%d, %d): Second player wins\n", x, y);
                }
            }
        }
    }

    /* 結果をカウント */
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            if (first_wins[y][x]) {
                first_win_count++;
            } else {
                second_win_count++;
            }
        }
    }

    /* 結果サマリーを表示 */
    printf("\n=== Results ===\n");
    printf("\nFirst player wins at positions:\n");

    if (first_win_count == 0) {
        printf("  None (無し)\n");
    } else {
        /* 先手必勝の盤面を視覚的に表示 */
        printf("\n   ");
        for (int x = 0; x < width; x++) {
            printf("%2d ", x);
        }
        printf("\n  +");
        for (int x = 0; x < width; x++) {
            printf("--+");
        }
        printf("\n");

        for (int y = 0; y < height; y++) {
            printf("%2d|", y);
            for (int x = 0; x < width; x++) {
                if (first_wins[y][x]) {
                    printf(" O|");  /* 先手必勝 */
                } else {
                    printf("  |");  /* 後手必勝 */
                }
            }
            printf("\n  +");
            for (int x = 0; x < width; x++) {
                printf("--+");
            }
            printf("\n");
        }

        /* 座標リストも表示 */
        printf("\nCoordinate list:\n");
        for (int y = 0; y < height; y++) {
            for (int x = 0; x < width; x++) {
                if (first_wins[y][x]) {
                    printf("  (%d, %d)\n", x, y);
                }
            }
        }
    }

    printf("\n=== Statistics ===\n");
    printf("Positions actually searched: %d / %d\n", positions_searched, width * height);
    printf("First player wins:  %d positions\n", first_win_count);
    printf("Second player wins: %d positions\n", second_win_count);
    printf("Total nodes searched: %lld\n", total_nodes);
}
