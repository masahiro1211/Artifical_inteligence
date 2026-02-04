/**
 * @file solver.c
 * @brief αβ探索エンジンの実装
 */

#include "solver.h"
#include "pieces.h"
#include "transposition.h"
#include "uct.h"

/*============================================================================
 * 静的変数
 *============================================================================*/

/** 探索ノード数のカウンタ */
static long long g_nodes_searched = 0;

/** トランスポジションテーブルを使うかどうか */
static bool g_use_tt = true;

/*============================================================================
 * 内部関数
 *============================================================================*/

/**
 * @brief αβ法による再帰探索
 * 
 * @param board 現在の盤面
 * @param is_maximizing 現在のプレイヤーがMAX（先手）かどうか
 * @param alpha αカット用の値
 * @param beta βカット用の値
 * @param best_move 最善手を格納するポインタ（NULLでも可）
 * @return int 評価値（1: 現在手番の勝ち, -1: 現在手番の負け）
 */
static int alpha_beta(Board *board, bool is_maximizing, 
                      int alpha, int beta, Position *best_move)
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
    Position moves[MAX_MOVES];
    int move_count = generate_moves(board, moves);

    /* 合法手がない = 動けない = 負け */
    if (move_count == 0) {
        /* 現在の手番が動けない = 現在の手番の負け */
        int result = is_maximizing ? -1 : 1;
        if (g_use_tt) {
            tt_store(board, is_maximizing, result);
        }
        return result;
    }

    int result_eval;

    if (is_maximizing) {
        /* MAX側（先手）: 最大値を求める */
        int max_eval = MININT;
        Position local_best = {-1, -1};

        for (int i = 0; i < move_count; i++) {
            /* 盤面をコピーして手を進める */
            Board child;
            board_copy(&child, board);
            board_move(&child, moves[i].x, moves[i].y);

            /* 再帰探索 */
            int eval = alpha_beta(&child, false, alpha, beta, NULL);

            /* 最大値を更新 */
            if (eval > max_eval) {
                max_eval = eval;
                local_best = moves[i];
            }

            /* α値を更新 */
            alpha = MAX(alpha, eval);

            /* βカット */
            if (beta <= alpha) {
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
            /* 盤面をコピーして手を進める */
            Board child;
            board_copy(&child, board);
            board_move(&child, moves[i].x, moves[i].y);

            /* 再帰探索 */
            int eval = alpha_beta(&child, true, alpha, beta, NULL);

            /* 最小値を更新 */
            if (eval < min_eval) {
                min_eval = eval;
                local_best = moves[i];
            }

            /* β値を更新 */
            beta = MIN(beta, eval);

            /* αカット */
            if (beta <= alpha) {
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

    /* トランスポジションテーブルをクリア */
    tt_clear();

    /* 作業用に盤面をコピー */
    board_copy(&work_board, board);

    /* 探索開始（先手がMAX側） */
    int eval = alpha_beta(&work_board, true, MININT, MAXINT, &result.best_move);

    /* 結果を設定 */
    if (eval > 0) {
        result.result = RESULT_FIRST_WIN;
    } else {
        result.result = RESULT_SECOND_WIN;
    }
    result.nodes_searched = g_nodes_searched;

    if (verbose) {
        printf("Nodes searched: %lld\n", g_nodes_searched);
        tt_print_stats();
    }

    return result;
}

/**
 * @brief すべての初期位置を探索し、先手必勝となる位置を列挙する
 */
void solve_all_positions(int width, int height, PieceType piece, bool verbose)
{
    int first_win_count = 0;
    int second_win_count = 0;
    long long total_nodes = 0;

    printf("\n=== Searching all starting positions ===\n");
    printf("Board: %d x %d\n", width, height);
    printf("Piece: %s\n", piece_to_string(piece));
    printf("\n");

    /* 先手必勝の位置を表示するための配列 */
    bool first_wins[MAX_BOARD_SIZE][MAX_BOARD_SIZE] = {false};

    /* すべての位置を探索 */
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            Board board;
            board_init(&board, width, height, piece, x, y);

            SolveResult result = solve(&board, false);
            total_nodes += result.nodes_searched;

            if (result.result == RESULT_FIRST_WIN) {
                first_wins[y][x] = true;
                first_win_count++;
                if (verbose) {
                    printf("(%d, %d): FIRST PLAYER WINS\n", x, y);
                }
            } else {
                second_win_count++;
                if (verbose) {
                    printf("(%d, %d): Second player wins\n", x, y);
                }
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
    printf("First player wins:  %d positions\n", first_win_count);
    printf("Second player wins: %d positions\n", second_win_count);
    printf("Total nodes searched: %lld\n", total_nodes);
}

/**
 * @brief UCTで候補を絞り込んでからαβ法で証明する（ハイブリッド探索）
 */
void solve_with_uct_screening(int width, int height, PieceType piece, bool verbose)
{
    printf("\n=== Hybrid Search (UCT + Alpha-Beta) ===\n");
    printf("Board: %d x %d\n", width, height);
    printf("Piece: %s\n", piece_to_string(piece));
    printf("\n");

    /* UCTで候補を絞り込む */
    UCTResult candidates[MAX_CELLS];
    int num_candidates = uct_find_candidates(width, height, piece,
                                             candidates, MAX_CELLS,
                                             UCT_WIN_RATE_THRESHOLD);

    if (num_candidates == 0) {
        printf("No promising candidates found by UCT.\n");
        printf("Result: Likely SECOND PLAYER WINS at all positions (後手必勝の可能性が高い)\n");
        printf("        (Use full search to confirm: ./chess_solver <piece> %d %d all)\n", width, height);
        return;
    }

    /* 候補を勝率でソート（降順） */
    for (int i = 0; i < num_candidates - 1; i++) {
        for (int j = i + 1; j < num_candidates; j++) {
            if (candidates[j].win_rate > candidates[i].win_rate) {
                UCTResult tmp = candidates[i];
                candidates[i] = candidates[j];
                candidates[j] = tmp;
            }
        }
    }

    printf("=== Verifying candidates with Alpha-Beta ===\n");

    int verified_count = 0;
    Position verified_positions[MAX_CELLS];

    for (int i = 0; i < num_candidates; i++) {
        int x = candidates[i].x;
        int y = candidates[i].y;
        
        printf("Verifying (%d, %d) [UCT win rate: %.1f%%]...\n",
               x, y, candidates[i].win_rate * 100);
        
        Board board;
        board_init(&board, width, height, piece, x, y);
        
        SolveResult result = solve(&board, verbose);
        
        if (result.result == RESULT_FIRST_WIN) {
            printf("  -> VERIFIED: First player wins!\n");
            verified_positions[verified_count].x = x;
            verified_positions[verified_count].y = y;
            verified_count++;
        } else {
            printf("  -> Second player wins (UCT was wrong)\n");
        }
    }

    printf("\n=== Final Results ===\n");
    if (verified_count > 0) {
        printf("First player wins at %d position(s):\n", verified_count);
        for (int i = 0; i < verified_count; i++) {
            printf("  (%d, %d)\n", verified_positions[i].x, verified_positions[i].y);
        }
    } else {
        printf("No first-player winning positions found among candidates.\n");
        printf("Result: Likely SECOND PLAYER WINS at all positions (後手必勝の可能性が高い)\n");
    }
}
