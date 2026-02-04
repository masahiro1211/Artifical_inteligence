/**
 * @file pieces.c
 * @brief 駒の動きの実装
 * 
 * ルーク、キング、クィーン、ナイトの合法手生成を実装します。
 */

#include "pieces.h"

/*============================================================================
 * 駒の移動方向定義
 *============================================================================*/

/**
 * ルークの移動方向（縦横4方向）
 * 将棋の飛車と同じ動き
 */
static const Move ROOK_DIRECTIONS[] = {
    { 0, -1},  /* 上 */
    { 0,  1},  /* 下 */
    {-1,  0},  /* 左 */
    { 1,  0}   /* 右 */
};
static const int ROOK_DIR_COUNT = 4;

/**
 * キングの移動方向（縦横斜め8方向、1マスのみ）
 * 将棋の王将と同じ動き
 */
static const Move KING_DIRECTIONS[] = {
    { 0, -1},  /* 上 */
    { 0,  1},  /* 下 */
    {-1,  0},  /* 左 */
    { 1,  0},  /* 右 */
    {-1, -1},  /* 左上 */
    { 1, -1},  /* 右上 */
    {-1,  1},  /* 左下 */
    { 1,  1}   /* 右下 */
};
static const int KING_DIR_COUNT = 8;

/**
 * クィーンの移動方向（縦横斜め8方向）
 * ルークとビショップを合わせた動き
 */
static const Move QUEEN_DIRECTIONS[] = {
    { 0, -1},  /* 上 */
    { 0,  1},  /* 下 */
    {-1,  0},  /* 左 */
    { 1,  0},  /* 右 */
    {-1, -1},  /* 左上 */
    { 1, -1},  /* 右上 */
    {-1,  1},  /* 左下 */
    { 1,  1}   /* 右下 */
};
static const int QUEEN_DIR_COUNT = 8;

/**
 * ナイトの移動方向（L字型、最大8方向）
 * 2マス+1マスのL字移動
 */
static const Move KNIGHT_MOVES[] = {
    {-2, -1},  /* 左上(縦長) */
    {-1, -2},  /* 左上(横長) */
    { 1, -2},  /* 右上(横長) */
    { 2, -1},  /* 右上(縦長) */
    { 2,  1},  /* 右下(縦長) */
    { 1,  2},  /* 右下(横長) */
    {-1,  2},  /* 左下(横長) */
    {-2,  1}   /* 左下(縦長) */
};
static const int KNIGHT_MOVE_COUNT = 8;

/*============================================================================
 * 内部関数
 *============================================================================*/

/**
 * @brief スライド駒（ルーク、クィーン）の合法手を生成
 * 
 * 指定された方向に、盤外に出るまで移動可能なマスを列挙します。
 * 訪問済みマスは「通過可能だが着地不可」として扱います。
 * 
 * @param board 盤面
 * @param directions 移動方向の配列
 * @param dir_count 方向の数
 * @param moves 生成した手を格納する配列
 * @return int 生成した手の数
 */
static int generate_sliding_moves(const Board *board, 
                                   const Move directions[], 
                                   int dir_count,
                                   Position moves[])
{
    int count = 0;
    int cx = board->current.x;
    int cy = board->current.y;

    for (int d = 0; d < dir_count; d++) {
        int dx = directions[d].dx;
        int dy = directions[d].dy;

        /* その方向に進み続ける */
        for (int step = 1; step < MAX_BOARD_SIZE; step++) {
            int nx = cx + dx * step;
            int ny = cy + dy * step;

            /* 盤外なら終了 */
            if (!IN_BOUNDS(nx, ny, board->width, board->height)) {
                break;
            }

            /* 訪問済みマスはスキップ（通過可能だが着地不可） */
            if (board->visited[ny][nx]) {
                continue;
            }

            /* 未訪問マスは着地可能 */
            moves[count].x = nx;
            moves[count].y = ny;
            count++;
        }
    }

    return count;
}

/**
 * @brief 1マス移動駒（キング）の合法手を生成
 * 
 * @param board 盤面
 * @param directions 移動方向の配列
 * @param dir_count 方向の数
 * @param moves 生成した手を格納する配列
 * @return int 生成した手の数
 */
static int generate_step_moves(const Board *board,
                                const Move directions[],
                                int dir_count,
                                Position moves[])
{
    int count = 0;
    int cx = board->current.x;
    int cy = board->current.y;

    for (int d = 0; d < dir_count; d++) {
        int nx = cx + directions[d].dx;
        int ny = cy + directions[d].dy;

        if (board_can_move_to(board, nx, ny)) {
            moves[count].x = nx;
            moves[count].y = ny;
            count++;
        }
    }

    return count;
}

/**
 * @brief ナイトの合法手を生成
 * 
 * @param board 盤面
 * @param moves 生成した手を格納する配列
 * @return int 生成した手の数
 */
static int generate_knight_moves(const Board *board, Position moves[])
{
    int count = 0;
    int cx = board->current.x;
    int cy = board->current.y;

    for (int i = 0; i < KNIGHT_MOVE_COUNT; i++) {
        int nx = cx + KNIGHT_MOVES[i].dx;
        int ny = cy + KNIGHT_MOVES[i].dy;

        if (board_can_move_to(board, nx, ny)) {
            moves[count].x = nx;
            moves[count].y = ny;
            count++;
        }
    }

    return count;
}

/*============================================================================
 * 公開関数
 *============================================================================*/

/**
 * @brief 指定された駒の合法手をすべて生成する
 */
int generate_moves(const Board *board, Position moves[])
{
    switch (board->piece) {
        case PIECE_ROOK:
            return generate_sliding_moves(board, ROOK_DIRECTIONS, 
                                          ROOK_DIR_COUNT, moves);
        
        case PIECE_KING:
            return generate_step_moves(board, KING_DIRECTIONS, 
                                       KING_DIR_COUNT, moves);
        
        case PIECE_QUEEN:
            return generate_sliding_moves(board, QUEEN_DIRECTIONS, 
                                          QUEEN_DIR_COUNT, moves);
        
        case PIECE_KNIGHT:
            return generate_knight_moves(board, moves);
        
        default:
            fprintf(stderr, "Error: Unknown piece type\n");
            return 0;
    }
}

/**
 * @brief 駒の種類を文字列で取得する
 */
const char* piece_to_string(PieceType piece)
{
    switch (piece) {
        case PIECE_ROOK:   return "ROOK (ルーク/飛車)";
        case PIECE_KING:   return "KING (キング/王将)";
        case PIECE_QUEEN:  return "QUEEN (クィーン)";
        case PIECE_KNIGHT: return "KNIGHT (ナイト)";
        default:           return "UNKNOWN";
    }
}

/**
 * @brief 文字列から駒の種類を取得する
 */
PieceType string_to_piece(const char *str)
{
    if (strcmp(str, "rook") == 0 || strcmp(str, "r") == 0 ||
        strcmp(str, "ROOK") == 0 || strcmp(str, "R") == 0) {
        return PIECE_ROOK;
    }
    if (strcmp(str, "king") == 0 || strcmp(str, "k") == 0 ||
        strcmp(str, "KING") == 0 || strcmp(str, "K") == 0) {
        return PIECE_KING;
    }
    if (strcmp(str, "queen") == 0 || strcmp(str, "q") == 0 ||
        strcmp(str, "QUEEN") == 0 || strcmp(str, "Q") == 0) {
        return PIECE_QUEEN;
    }
    if (strcmp(str, "knight") == 0 || strcmp(str, "n") == 0 ||
        strcmp(str, "KNIGHT") == 0 || strcmp(str, "N") == 0) {
        return PIECE_KNIGHT;
    }
    return -1;  /* 無効 */
}
