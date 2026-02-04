/**
 * @file symmetry.c
 * @brief 対称性処理モジュールの実装
 *
 * 正方形盤面のD8群（8対称性）を統一的に扱います。
 */

#include "symmetry.h"

/*============================================================================
 * 座標変換
 *============================================================================*/

void sym_transform_coord(int x, int y, int n, int transform,
                         int *out_x, int *out_y)
{
    switch (transform) {
        case SYM_IDENTITY:       *out_x = x;         *out_y = y;         break;
        case SYM_ROT90:          *out_x = n - 1 - y; *out_y = x;         break;
        case SYM_ROT180:         *out_x = n - 1 - x; *out_y = n - 1 - y; break;
        case SYM_ROT270:         *out_x = y;         *out_y = n - 1 - x; break;
        case SYM_FLIP_H:         *out_x = n - 1 - x; *out_y = y;         break;
        case SYM_FLIP_DIAG:      *out_x = n - 1 - y; *out_y = n - 1 - x; break;
        case SYM_FLIP_V:         *out_x = x;         *out_y = n - 1 - y; break;
        case SYM_FLIP_ANTIDIAG:  *out_x = y;         *out_y = x;         break;
        default:                 *out_x = x;         *out_y = y;         break;
    }
}

uint64_t sym_transform_bitmap(uint64_t bitmap, int n, int transform)
{
    if (transform == SYM_IDENTITY) return bitmap;

    uint64_t result = 0;
    for (int y = 0; y < n; y++) {
        for (int x = 0; x < n; x++) {
            int bit_pos = y * n + x;
            if (bit_pos < 64 && (bitmap & (1ULL << bit_pos))) {
                int tx, ty;
                sym_transform_coord(x, y, n, transform, &tx, &ty);
                int new_bit_pos = ty * n + tx;
                if (new_bit_pos < 64) {
                    result |= (1ULL << new_bit_pos);
                }
            }
        }
    }
    return result;
}

/*============================================================================
 * 正規化
 *============================================================================*/

void sym_normalize_state(uint64_t bitmap, int pos, int n,
                         uint64_t *out_bitmap, int *out_pos)
{
    int x = pos % n;
    int y = pos / n;

    uint64_t min_bitmap = bitmap;
    int min_pos = pos;

    for (int t = 1; t < SYMMETRY_COUNT; t++) {
        uint64_t t_bitmap = sym_transform_bitmap(bitmap, n, t);
        int tx, ty;
        sym_transform_coord(x, y, n, t, &tx, &ty);
        int t_pos = ty * n + tx;

        /* 辞書順で比較: まずビットマップ、次に位置 */
        if (t_bitmap < min_bitmap ||
            (t_bitmap == min_bitmap && t_pos < min_pos)) {
            min_bitmap = t_bitmap;
            min_pos = t_pos;
        }
    }

    *out_bitmap = min_bitmap;
    *out_pos = min_pos;
}

/*============================================================================
 * 初期位置の対称性
 *============================================================================*/

bool sym_is_representative_position(int x, int y, int n)
{
    for (int t = 1; t < SYMMETRY_COUNT; t++) {
        int tx, ty;
        sym_transform_coord(x, y, n, t, &tx, &ty);
        /* 辞書順比較: まずy、次にx */
        if (ty < y || (ty == y && tx < x)) {
            return false;
        }
    }
    return true;
}

void sym_copy_to_symmetric_positions(bool result_map[MAX_BOARD_SIZE][MAX_BOARD_SIZE],
                                     int x, int y, int n, bool value)
{
    for (int t = 0; t < SYMMETRY_COUNT; t++) {
        int tx, ty;
        sym_transform_coord(x, y, n, t, &tx, &ty);
        result_map[ty][tx] = value;
    }
}

/*============================================================================
 * 初手の対称性削減
 *============================================================================*/

/**
 * @brief 位置が変換で不動かどうかをチェック
 */
static bool is_fixed_by_transform(int x, int y, int n, int transform)
{
    int tx, ty;
    sym_transform_coord(x, y, n, transform, &tx, &ty);
    return (tx == x && ty == y);
}

int sym_get_stabilizer_size(int x, int y, int n)
{
    int count = 0;
    for (int t = 0; t < SYMMETRY_COUNT; t++) {
        if (is_fixed_by_transform(x, y, n, t)) {
            count++;
        }
    }
    return count;
}

/**
 * @brief 手の正規化（代表元を返す）
 *
 * 初期位置を不動にする変換群の中で、移動先を辞書順最小にする。
 */
static Position normalize_move(int start_x, int start_y, int n,
                               int move_x, int move_y)
{
    Position best = {move_x, move_y};

    for (int t = 1; t < SYMMETRY_COUNT; t++) {
        /* この変換が初期位置を不動にするかチェック */
        if (!is_fixed_by_transform(start_x, start_y, n, t)) {
            continue;
        }

        /* 移動先を変換 */
        int tx, ty;
        sym_transform_coord(move_x, move_y, n, t, &tx, &ty);

        /* 辞書順で比較 */
        if (ty < best.y || (ty == best.y && tx < best.x)) {
            best.x = tx;
            best.y = ty;
        }
    }

    return best;
}

/**
 * @brief 2つの位置が同じかどうか
 */
static bool position_equals(Position a, Position b)
{
    return a.x == b.x && a.y == b.y;
}

void sym_classify_root_moves(int start_x, int start_y, int n,
                             const Position moves[], int move_count,
                             MoveSymmetryInfo *info)
{
    info->class_count = 0;
    info->total_moves = move_count;

    /* 各手を正規化し、クラスに分類 */
    for (int i = 0; i < move_count; i++) {
        Position normalized = normalize_move(start_x, start_y, n,
                                             moves[i].x, moves[i].y);

        /* 既存のクラスを探す */
        bool found = false;
        for (int c = 0; c < info->class_count; c++) {
            if (position_equals(info->classes[c].representative, normalized)) {
                info->classes[c].multiplicity++;
                found = true;
                break;
            }
        }

        /* 新しいクラスを作成 */
        if (!found && info->class_count < MAX_SYMMETRY_CLASSES) {
            info->classes[info->class_count].representative = normalized;
            info->classes[info->class_count].multiplicity = 1;
            info->class_count++;
        }
    }
}
