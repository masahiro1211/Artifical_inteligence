/**
 * @file solver.c
 * @brief αβ探索エンジンの実装
 *
 * 純粋なαβ探索ロジックのみを担当します。
 * 対称性処理は symmetry.c に委譲。
 */

#include "solver.h"
#include "pieces.h"
#include "transposition.h"
#include "symmetry.h"
#include "montecarlo.h"

/*============================================================================
 * 静的変数
 *============================================================================*/

static long long g_nodes_searched = 0;
static long long g_cutoffs = 0;
static bool g_use_tt = true;

/** モンテカルロMove Orderingを使うかどうか */
static bool g_use_mc_ordering = true;

/** モンテカルロのプレイアウト回数 */
static int g_mc_playouts = MC_DEFAULT_PLAYOUTS;

/*============================================================================
 * Move Ordering
 *============================================================================*/

typedef struct {
    Position move;
    int score;
} ScoredMove;

/**
 * @brief ナイトの位置ペナルティ（端だと不利）
 */
static int knight_position_penalty(int x, int y, int width, int height)
{
    int dist_x = MIN(x, width - 1 - x);
    int dist_y = MIN(y, height - 1 - y);

    int penalty = 0;
    if (dist_x == 0) penalty -= 10;
    if (dist_x == 1) penalty -= 5;
    if (dist_y == 0) penalty -= 10;
    if (dist_y == 1) penalty -= 5;

    return penalty;
}

/**
 * @brief 手のスコアを計算
 */
static int evaluate_move_fast(Board *board, Position move)
{
    int prev_x = board->current.x;
    int prev_y = board->current.y;

    board_move(board, move.x, move.y);

    Position opponent_moves[MAX_MOVES];
    int opponent_mobility = generate_moves(board, opponent_moves);

    board_unmove(board, prev_x, prev_y, move.x, move.y);

    if (opponent_mobility == 0) {
        return 1000;
    }

    int score = 100 - opponent_mobility * 10;

    if (board->piece == PIECE_KNIGHT) {
        score -= knight_position_penalty(move.x, move.y, board->width, board->height);
    }

    return score;
}

/**
 * @brief 手をスコア順にソート（降順）
 */
static void sort_moves(ScoredMove moves[], int count)
{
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
 * αβ探索
 *============================================================================*/

/**
 * @brief αβ法による再帰探索
 */
static int alpha_beta(Board *board, bool is_maximizing,
                      int alpha, int beta, Position *best_move, int depth)
{
    g_nodes_searched++;

    /* TTチェック（ルートノード以外） */
    if (g_use_tt && best_move == NULL) {
        int cached_eval;
        if (tt_lookup(board, is_maximizing, &cached_eval)) {
            return cached_eval;
        }
    }

    /* 合法手を生成 */
    Position raw_moves[MAX_MOVES];
    int move_count = generate_moves(board, raw_moves);

    /* 合法手がない = 負け */
    if (move_count == 0) {
        int result = is_maximizing ? -1 : 1;
        if (g_use_tt) {
            tt_store(board, is_maximizing, result);
        }
        return result;
    }

    /* Move Ordering */
    ScoredMove scored_moves[MAX_MOVES];
    if (depth < 6) {
        for (int i = 0; i < move_count; i++) {
            scored_moves[i].move = raw_moves[i];
            scored_moves[i].score = evaluate_move_fast(board, raw_moves[i]);
        }
        sort_moves(scored_moves, move_count);
    } else {
        for (int i = 0; i < move_count; i++) {
            scored_moves[i].move = raw_moves[i];
            scored_moves[i].score = 0;
        }
    }

    int result_eval;
    int prev_x = board->current.x;
    int prev_y = board->current.y;

    if (is_maximizing) {
        int max_eval = MININT;
        Position local_best = {-1, -1};

        for (int i = 0; i < move_count; i++) {
            int move_x = scored_moves[i].move.x;
            int move_y = scored_moves[i].move.y;

            board_move(board, move_x, move_y);
            int eval = alpha_beta(board, false, alpha, beta, NULL, depth + 1);
            board_unmove(board, prev_x, prev_y, move_x, move_y);

            if (eval > max_eval) {
                max_eval = eval;
                local_best = scored_moves[i].move;
            }

            alpha = MAX(alpha, eval);
            if (beta <= alpha) {
                g_cutoffs++;
                break;
            }
        }

        if (best_move != NULL) {
            *best_move = local_best;
        }
        result_eval = max_eval;
    } else {
        int min_eval = MAXINT;
        Position local_best = {-1, -1};

        for (int i = 0; i < move_count; i++) {
            int move_x = scored_moves[i].move.x;
            int move_y = scored_moves[i].move.y;

            board_move(board, move_x, move_y);
            int eval = alpha_beta(board, true, alpha, beta, NULL, depth + 1);
            board_unmove(board, prev_x, prev_y, move_x, move_y);

            if (eval < min_eval) {
                min_eval = eval;
                local_best = scored_moves[i].move;
            }

            beta = MIN(beta, eval);
            if (beta <= alpha) {
                g_cutoffs++;
                break;
            }
        }

        if (best_move != NULL) {
            *best_move = local_best;
        }
        result_eval = min_eval;
    }

    if (g_use_tt) {
        tt_store(board, is_maximizing, result_eval);
    }

    return result_eval;
}

/*============================================================================
 * ルートノード専用探索（初手対称性削減あり）
 *============================================================================*/

/**
 * @brief ルートノードでの探索（対称性削減 + モンテカルロMove Ordering）
 */
static int alpha_beta_root(Board *board, Position *best_move, bool verbose)
{
    g_nodes_searched++;

    Position raw_moves[MAX_MOVES];
    int move_count = generate_moves(board, raw_moves);

    if (move_count == 0) {
        return -1;  /* 先手が動けない = 先手負け */
    }

    bool is_square = (board->width == board->height);
    int stabilizer_size = 1;

    /* 対称クラスに分類 */
    MoveSymmetryInfo sym_info;
    if (is_square) {
        stabilizer_size = sym_get_stabilizer_size(board->current.x,
                                                   board->current.y,
                                                   board->width);
        sym_classify_root_moves(board->current.x, board->current.y,
                                board->width, raw_moves, move_count, &sym_info);

        if (verbose && sym_info.class_count < move_count) {
            printf("Root move symmetry: %d moves -> %d classes (stabilizer size: %d)\n",
                   move_count, sym_info.class_count, stabilizer_size);
        }
    } else {
        /* 対称性なし: 全手を個別クラスとして扱う */
        sym_info.class_count = move_count;
        for (int i = 0; i < move_count; i++) {
            sym_info.classes[i].representative = raw_moves[i];
            sym_info.classes[i].multiplicity = 1;
        }
    }

    /* 代表元の手を配列に格納 */
    Position rep_moves[MAX_MOVES];
    for (int i = 0; i < sym_info.class_count; i++) {
        rep_moves[i] = sym_info.classes[i].representative;
    }

    /* Move Ordering: モンテカルロ法または静的評価 */
    ScoredMove scored_moves[MAX_MOVES];

    if (g_use_mc_ordering) {
        /* モンテカルロ法でMove Ordering */
        MCResult mc_result;
        mc_evaluate_moves(board, rep_moves, sym_info.class_count,
                          g_mc_playouts, &mc_result);

        if (verbose) {
            printf("Monte Carlo ordering (%d playouts):\n", g_mc_playouts);
            for (int i = 0; i < mc_result.move_count && i < 5; i++) {
                printf("  (%d,%d): %.1f%% (%d/%d)\n",
                       mc_result.moves[i].move.x, mc_result.moves[i].move.y,
                       mc_result.moves[i].win_rate * 100,
                       mc_result.moves[i].wins, mc_result.moves[i].playouts);
            }
        }

        for (int i = 0; i < mc_result.move_count; i++) {
            scored_moves[i].move = mc_result.moves[i].move;
            scored_moves[i].score = (int)(mc_result.moves[i].win_rate * 1000);
        }
    } else {
        /* 静的評価でMove Ordering */
        for (int i = 0; i < sym_info.class_count; i++) {
            scored_moves[i].move = rep_moves[i];
            scored_moves[i].score = evaluate_move_fast(board, rep_moves[i]);
        }
        sort_moves(scored_moves, sym_info.class_count);
    }

    int prev_x = board->current.x;
    int prev_y = board->current.y;

    int max_eval = MININT;
    Position local_best = {-1, -1};
    int alpha = MININT;
    int beta = MAXINT;

    for (int i = 0; i < sym_info.class_count; i++) {
        int move_x = scored_moves[i].move.x;
        int move_y = scored_moves[i].move.y;

        board_move(board, move_x, move_y);
        int eval = alpha_beta(board, false, alpha, beta, NULL, 1);
        board_unmove(board, prev_x, prev_y, move_x, move_y);

        if (eval > max_eval) {
            max_eval = eval;
            local_best = scored_moves[i].move;
        }

        alpha = MAX(alpha, eval);
        if (beta <= alpha) {
            g_cutoffs++;
            break;
        }
    }

    *best_move = local_best;
    return max_eval;
}

/*============================================================================
 * 公開関数
 *============================================================================*/

SolveResult solve(const Board *board, bool verbose)
{
    SolveResult result;
    Board work_board;

    g_nodes_searched = 0;
    g_cutoffs = 0;

    board_copy(&work_board, board);

    /* ルートノード専用探索を使用 */
    int eval = alpha_beta_root(&work_board, &result.best_move, verbose);

    result.result = (eval > 0) ? RESULT_FIRST_WIN : RESULT_SECOND_WIN;
    result.nodes_searched = g_nodes_searched;

    if (verbose) {
        printf("Nodes searched: %lld\n", g_nodes_searched);
        printf("Cutoffs: %lld\n", g_cutoffs);
        tt_print_stats();
    }

    return result;
}

/*============================================================================
 * 全位置探索
 *============================================================================*/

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
        printf("Using symmetry reduction (8-fold for positions)\n");
        tt_set_symmetry(width, true);
    }
    tt_clear();
    printf("\n");

    bool first_wins[MAX_BOARD_SIZE][MAX_BOARD_SIZE] = {{false}};

    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            /* 正方形盤面では代表元のみ探索 */
            if (is_square && !sym_is_representative_position(x, y, width)) {
                continue;
            }

            Board board;
            board_init(&board, width, height, piece, x, y);

            SolveResult result = solve(&board, false);
            total_nodes += result.nodes_searched;
            positions_searched++;

            bool is_first_win = (result.result == RESULT_FIRST_WIN);

            if (is_square) {
                sym_copy_to_symmetric_positions(first_wins, x, y, width, is_first_win);
            } else {
                first_wins[y][x] = is_first_win;
            }

            if (verbose) {
                printf("(%d, %d): %s\n", x, y,
                       is_first_win ? "FIRST PLAYER WINS" : "Second player wins");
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

    /* 結果表示 */
    printf("\n=== Results ===\n");
    printf("\nFirst player wins at positions:\n");

    if (first_win_count == 0) {
        printf("  None\n");
    } else {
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
                printf(first_wins[y][x] ? " O|" : "  |");
            }
            printf("\n  +");
            for (int x = 0; x < width; x++) {
                printf("--+");
            }
            printf("\n");
        }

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
