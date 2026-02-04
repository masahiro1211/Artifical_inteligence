/**
 * @file transposition.c
 * @brief トランスポジションテーブルの実装
 * 
 * 同一局面をキャッシュして探索を高速化します。
 * キー: 訪問済みマスのビットマップ + 現在位置 + 手番
 * 
 * 【対称性の活用】
 * 正方形盤面では8つの対称変換（4回転×2鏡像）があります。
 * 同じ局面の対称形は同じ評価値を持つため、正規化して
 * TTのヒット率を大幅に向上させます。
 */

#include "transposition.h"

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
 * 対称性変換関数
 *============================================================================*/

/**
 * @brief 座標を変換（回転・鏡像）
 * 
 * transform_id:
 *   0: 元のまま (x, y)
 *   1: 90°回転 (n-1-y, x)
 *   2: 180°回転 (n-1-x, n-1-y)
 *   3: 270°回転 (y, n-1-x)
 *   4: 水平反転 (n-1-x, y)
 *   5: 水平反転+90° (n-1-y, n-1-x)
 *   6: 水平反転+180° (x, n-1-y)
 *   7: 水平反転+270° (y, x)
 */
static inline void transform_coord(int x, int y, int n, int transform_id, 
                                    int *out_x, int *out_y)
{
    switch (transform_id) {
        case 0: *out_x = x;         *out_y = y;         break;
        case 1: *out_x = n - 1 - y; *out_y = x;         break;
        case 2: *out_x = n - 1 - x; *out_y = n - 1 - y; break;
        case 3: *out_x = y;         *out_y = n - 1 - x; break;
        case 4: *out_x = n - 1 - x; *out_y = y;         break;
        case 5: *out_x = n - 1 - y; *out_y = n - 1 - x; break;
        case 6: *out_x = x;         *out_y = n - 1 - y; break;
        case 7: *out_x = y;         *out_y = x;         break;
        default: *out_x = x;        *out_y = y;         break;
    }
}

/**
 * @brief ビットマップを変換
 */
static uint64_t transform_bitmap(uint64_t bitmap, int n, int transform_id)
{
    if (transform_id == 0) return bitmap;
    
    uint64_t result = 0;
    for (int y = 0; y < n; y++) {
        for (int x = 0; x < n; x++) {
            int bit_pos = y * n + x;
            if (bit_pos < 64 && (bitmap & (1ULL << bit_pos))) {
                int tx, ty;
                transform_coord(x, y, n, transform_id, &tx, &ty);
                int new_bit_pos = ty * n + tx;
                if (new_bit_pos < 64) {
                    result |= (1ULL << new_bit_pos);
                }
            }
        }
    }
    return result;
}

/**
 * @brief 正規化されたビットマップと位置を取得（8対称形の最小値）
 */
static void normalize_state(uint64_t bitmap, int pos, int n,
                            uint64_t *out_bitmap, int *out_pos)
{
    int x = pos % n;
    int y = pos / n;
    
    uint64_t min_bitmap = bitmap;
    int min_pos = pos;
    
    for (int t = 1; t < 8; t++) {
        uint64_t t_bitmap = transform_bitmap(bitmap, n, t);
        int tx, ty;
        transform_coord(x, y, n, t, &tx, &ty);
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
 * @brief 対称性を有効化（正方形盤面のみ）
 */
void tt_set_symmetry(int board_size, bool use_symmetry)
{
    g_board_size = board_size;
    g_use_symmetry = use_symmetry && (board_size <= 8);  /* 8x8まで対称性使用 */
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
    uint64_t bitmap = board->bitmap;  /* キャッシュされたビットマップを使用 */
    int pos = board->current.y * board->width + board->current.x;
    
    /* 対称性による正規化 */
    if (g_use_symmetry && board->width == board->height) {
        normalize_state(bitmap, pos, board->width, &bitmap, &pos);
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

/**
 * @brief トランスポジションテーブルに保存
 */
void tt_store(const Board *board, bool is_maximizing, int eval)
{
    uint64_t bitmap = board->bitmap;  /* キャッシュされたビットマップを使用 */
    int pos = board->current.y * board->width + board->current.x;
    
    /* 対称性による正規化 */
    if (g_use_symmetry && board->width == board->height) {
        normalize_state(bitmap, pos, board->width, &bitmap, &pos);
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
