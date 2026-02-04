/**
 * @file main.c
 * @brief メインプログラム
 * 
 * コマンドライン引数を解析し、ゲーム解析を実行します。
 * 
 * 【使い方】
 * ./chess_solver <駒> <幅> <高さ> <x> <y>   - 指定位置から解析
 * ./chess_solver <駒> <幅> <高さ> all       - 全位置を探索
 * ./chess_solver <駒> <サイズ> <x> <y>      - 正方形盤面
 * ./chess_solver <駒> <サイズ> all          - 正方形盤面で全探索
 */

#include "defs.h"
#include "board.h"
#include "pieces.h"
#include "solver.h"

/*============================================================================
 * 引数解析
 *============================================================================*/

/**
 * @brief コマンドライン引数を解析する
 * 
 * @param argc 引数の数
 * @param argv 引数の配列
 * @param config 解析結果を格納する構造体
 * @return true 解析成功
 * @return false 解析失敗
 */
static bool parse_arguments(int argc, char *argv[], GameConfig *config)
{
    if (argc < 4) {
        return false;
    }

    /* 駒の種類を取得 */
    config->piece = string_to_piece(argv[1]);
    if (config->piece == (PieceType)-1) {
        fprintf(stderr, "Error: Unknown piece type '%s'\n", argv[1]);
        return false;
    }

    /* 引数パターンを判定 */
    /* パターン1: piece width height x y (5引数) */
    /* パターン2: piece width height all (4引数) */
    /* パターン3: piece size x y (4引数、数値) */
    /* パターン4: piece size all (3引数) */

    config->verbose = true;
    config->search_all = false;
    config->search_hybrid = false;

    if (argc == 4) {
        /* piece size all OR piece size hybrid */
        int size = atoi(argv[2]);
        if (size <= 0 || size > MAX_BOARD_SIZE) {
            fprintf(stderr, "Error: Invalid board size %d\n", size);
            return false;
        }
        if (strcmp(argv[3], "all") == 0) {
            config->width = size;
            config->height = size;
            config->search_all = true;
        } else if (strcmp(argv[3], "hybrid") == 0) {
            config->width = size;
            config->height = size;
            config->search_hybrid = true;
        } else {
            return false;
        }
    } else if (argc == 5) {
        /* piece size x y OR piece width height all OR piece width height hybrid */
        if (strcmp(argv[4], "all") == 0) {
            /* piece width height all */
            config->width = atoi(argv[2]);
            config->height = atoi(argv[3]);
            if (config->width <= 0 || config->width > MAX_BOARD_SIZE ||
                config->height <= 0 || config->height > MAX_BOARD_SIZE) {
                fprintf(stderr, "Error: Invalid board size\n");
                return false;
            }
            config->search_all = true;
        } else if (strcmp(argv[4], "hybrid") == 0) {
            /* piece width height hybrid */
            config->width = atoi(argv[2]);
            config->height = atoi(argv[3]);
            if (config->width <= 0 || config->width > MAX_BOARD_SIZE ||
                config->height <= 0 || config->height > MAX_BOARD_SIZE) {
                fprintf(stderr, "Error: Invalid board size\n");
                return false;
            }
            config->search_hybrid = true;
        } else {
            /* piece size x y */
            int size = atoi(argv[2]);
            if (size <= 0 || size > MAX_BOARD_SIZE) {
                fprintf(stderr, "Error: Invalid board size %d\n", size);
                return false;
            }
            config->width = size;
            config->height = size;
            config->start.x = atoi(argv[3]);
            config->start.y = atoi(argv[4]);
            config->search_all = false;
        }
    } else if (argc >= 6) {
        /* piece width height x y */
        config->width = atoi(argv[2]);
        config->height = atoi(argv[3]);
        if (config->width <= 0 || config->width > MAX_BOARD_SIZE ||
            config->height <= 0 || config->height > MAX_BOARD_SIZE) {
            fprintf(stderr, "Error: Invalid board size\n");
            return false;
        }
        config->start.x = atoi(argv[4]);
        config->start.y = atoi(argv[5]);
        config->search_all = false;
    }

    /* 座標の検証（全探索モードでない場合） */
    if (!config->search_all) {
        if (!IN_BOUNDS(config->start.x, config->start.y, 
                       config->width, config->height)) {
            fprintf(stderr, "Error: Start position (%d, %d) is out of bounds\n",
                    config->start.x, config->start.y);
            return false;
        }
    }

    return true;
}

/*============================================================================
 * メイン関数
 *============================================================================*/

int main(int argc, char *argv[])
{
    GameConfig config;

    printf("\n");
    printf("========================================\n");
    printf("  Chess Game Solver (αβ法)\n");
    printf("  チェス駒対戦ゲーム ソルバー\n");
    printf("========================================\n");

    /* 引数を解析 */
    if (!parse_arguments(argc, argv, &config)) {
        printf("\nUsage: %s <piece> <width> <height> <x> <y>\n", argv[0]);
        printf("       %s <piece> <width> <height> all\n", argv[0]);
        printf("       %s <piece> <width> <height> hybrid  (UCT + Alpha-Beta)\n", argv[0]);
        return 1;
    }

    /* 設定を表示 */
    printf("\n--- Configuration ---\n");
    printf("Piece:  %s\n", piece_to_string(config.piece));
    printf("Board:  %d x %d\n", config.width, config.height);
    if (config.search_all) {
        printf("Mode:   Search all positions\n");
    } else if (config.search_hybrid) {
        printf("Mode:   Hybrid (UCT screening + Alpha-Beta verification)\n");
    } else {
        printf("Start:  (%d, %d)\n", config.start.x, config.start.y);
    }
    printf("\n");

    if (config.search_all) {
        /* 全位置を探索 */
        solve_all_positions(config.width, config.height, 
                           config.piece, config.verbose);
    } else if (config.search_hybrid) {
        /* UCT + αβハイブリッド探索 */
        solve_with_uct_screening(config.width, config.height,
                                 config.piece, config.verbose);
    } else {
        /* 指定位置から探索 */
        Board board;
        board_init(&board, config.width, config.height,
                   config.piece, config.start.x, config.start.y);

        printf("--- Initial Board ---\n");
        board_print(&board);

        printf("\n--- Analyzing... ---\n");
        SolveResult result = solve(&board, true);

        printf("\n========================================\n");
        if (result.result == RESULT_FIRST_WIN) {
            printf("  Result: FIRST PLAYER WINS (先手必勝)\n");
            printf("  Best first move: (%d, %d)\n", 
                   result.best_move.x, result.best_move.y);
        } else {
            printf("  Result: SECOND PLAYER WINS (後手必勝)\n");
        }
        printf("========================================\n");
    }

    printf("\nDone.\n\n");
    return 0;
}
