/**
 * @file transposition.c
 * @brief トランスポジションテーブルの実装
 *
 * 同一局面をキャッシュして探索を高速化します。
 * キー: 訪問済みマスのビットマップ + 現在位置 + 手番
 *
 * 対称性の処理は symmetry.c に委譲します。
 */

#include "transposition.h"
#include "symmetry.h"

/*============================================================================
 * 静的変数
 *============================================================================*/

/** 対称性に使う盤面サイズ（正方形前提） */
static int g_board_size = 0;

/** 対称性を使用するかどうか */
static bool g_use_symmetry = false;

/** MAX側用トランスポジションテーブル */
static TTEntry g_tt_max[TT_SIZE];

/** MIN側用トランスポジションテーブル */
static TTEntry g_tt_min[TT_SIZE];

/** 統計情報 */
static long long g_tt_hits = 0;
static long long g_tt_misses = 0;
static long long g_tt_stores = 0;

/*============================================================================
 * 内部関数
 *============================================================================*/

/**
 * @brief ハッシュ値を計算
 */
static unsigned int calc_hash(uint64_t bitmap, int pos)
{
    uint64_t h = bitmap ^ ((uint64_t)pos << 32) ^ ((uint64_t)pos);
    h ^= h >> 33;
    h *= 0xff51afd7ed558ccdULL;
    h ^= h >> 33;
    h *= 0xc4ceb9fe1a85ec53ULL;
    h ^= h >> 33;
    return (unsigned int)(h % TT_SIZE);
}

/*============================================================================
 * 公開関数
 *============================================================================*/

void tt_init(void)
{
    tt_clear();
}

void tt_set_symmetry(int board_size, bool use_symmetry)
{
    g_board_size = board_size;
    g_use_symmetry = use_symmetry && (board_size <= 8);
}

void tt_clear(void)
{
    memset(g_tt_max, 0, sizeof(g_tt_max));
    memset(g_tt_min, 0, sizeof(g_tt_min));
    g_tt_hits = 0;
    g_tt_misses = 0;
    g_tt_stores = 0;
}

uint64_t board_to_bitmap(const Board *board)
{
    uint64_t bitmap = 0;
    for (int y = 0; y < board->height; y++) {
        for (int x = 0; x < board->width; x++) {
            if (board->visited[y][x]) {
                int bit_pos = y * board->width + x;
                if (bit_pos < 64) {
                    bitmap |= (1ULL << bit_pos);
                }
            }
        }
    }
    return bitmap;
}

bool tt_lookup(const Board *board, bool is_maximizing, int *eval)
{
    uint64_t bitmap = board->bitmap;
    int pos = board->current.y * board->width + board->current.x;

    /* 対称性による正規化 */
    if (g_use_symmetry && board->width == board->height) {
        sym_normalize_state(bitmap, pos, board->width, &bitmap, &pos);
    }

    unsigned int hash = calc_hash(bitmap, pos);

    TTEntry *table = is_maximizing ? g_tt_max : g_tt_min;
    TTEntry *entry = &table[hash];

    if (entry->valid == TT_VALID &&
        entry->visited_bitmap == bitmap &&
        entry->current_pos == pos) {
        g_tt_hits++;
        *eval = entry->eval;
        return true;
    }

    g_tt_misses++;
    return false;
}

void tt_store(const Board *board, bool is_maximizing, int eval)
{
    uint64_t bitmap = board->bitmap;
    int pos = board->current.y * board->width + board->current.x;

    /* 対称性による正規化 */
    if (g_use_symmetry && board->width == board->height) {
        sym_normalize_state(bitmap, pos, board->width, &bitmap, &pos);
    }

    unsigned int hash = calc_hash(bitmap, pos);

    TTEntry *table = is_maximizing ? g_tt_max : g_tt_min;
    TTEntry *entry = &table[hash];

    entry->visited_bitmap = bitmap;
    entry->current_pos = pos;
    entry->eval = (int8_t)eval;
    entry->valid = TT_VALID;

    g_tt_stores++;
}

void tt_print_stats(void)
{
    printf("TT Stats - Hits: %lld, Misses: %lld, Stores: %lld\n",
           g_tt_hits, g_tt_misses, g_tt_stores);
    if (g_tt_hits + g_tt_misses > 0) {
        printf("Hit rate: %.2f%%\n",
               100.0 * g_tt_hits / (g_tt_hits + g_tt_misses));
    }
}
