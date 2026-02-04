/**
 * @file transposition.c
 * @brief トランスポジションテーブルの実装
 * 
 * 同一局面をキャッシュして探索を高速化します。
 * キー: 訪問済みマスのビットマップ + 現在位置 + 手番
 */

#include "transposition.h"

/*============================================================================
 * 静的変数
 *============================================================================*/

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
    /* シンプルなハッシュ関数 */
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

/**
 * @brief トランスポジションテーブルを初期化
 */
void tt_init(void)
{
    tt_clear();
}

/**
 * @brief トランスポジションテーブルをクリア
 */
void tt_clear(void)
{
    for (int i = 0; i < TT_SIZE; i++) {
        g_tt_max[i].valid = TT_INVALID;
        g_tt_min[i].valid = TT_INVALID;
    }
    g_tt_hits = 0;
    g_tt_misses = 0;
    g_tt_stores = 0;
}

/**
 * @brief 盤面からビットマップを生成
 */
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

/**
 * @brief トランスポジションテーブルを検索
 */
bool tt_lookup(const Board *board, bool is_maximizing, int *eval)
{
    uint64_t bitmap = board_to_bitmap(board);
    int pos = board->current.y * board->width + board->current.x;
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

/**
 * @brief トランスポジションテーブルに保存
 */
void tt_store(const Board *board, bool is_maximizing, int eval)
{
    uint64_t bitmap = board_to_bitmap(board);
    int pos = board->current.y * board->width + board->current.x;
    unsigned int hash = calc_hash(bitmap, pos);
    
    TTEntry *table = is_maximizing ? g_tt_max : g_tt_min;
    TTEntry *entry = &table[hash];
    
    entry->visited_bitmap = bitmap;
    entry->current_pos = pos;
    entry->eval = (int8_t)eval;
    entry->valid = TT_VALID;
    
    g_tt_stores++;
}

/**
 * @brief トランスポジションテーブルの統計を表示
 */
void tt_print_stats(void)
{
    printf("TT Stats - Hits: %lld, Misses: %lld, Stores: %lld\n",
           g_tt_hits, g_tt_misses, g_tt_stores);
    if (g_tt_hits + g_tt_misses > 0) {
        printf("Hit rate: %.2f%%\n", 
               100.0 * g_tt_hits / (g_tt_hits + g_tt_misses));
    }
}
