# ========================================
# Makefile for Chess Game Solver
# チェス駒対戦ゲーム ソルバー
# ========================================

# コンパイラ設定
CC = gcc
CFLAGS = -Wall -Wextra -O2 -std=c99
LDFLAGS = -lm

# ターゲット名
TARGET = chess_solver

# ソースファイル
SRCS = main.c board.c pieces.c solver.c transposition.c symmetry.c montecarlo.c

# オブジェクトファイル（.c を .o に変換）
OBJS = $(SRCS:.c=.o)

# ヘッダファイル（依存関係用）
HDRS = defs.h board.h pieces.h solver.h transposition.h symmetry.h montecarlo.h

# ========================================
# ビルドルール
# ========================================

# デフォルトターゲット
all: $(TARGET)

# 実行ファイルの生成
$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

# オブジェクトファイルの生成
%.o: %.c $(HDRS)
	$(CC) $(CFLAGS) -c $< -o $@

# ========================================
# クリーンアップ
# ========================================

clean:
	rm -f $(OBJS) $(TARGET)

# ========================================
# テスト実行
# ========================================

# 問題(1): ルーク 4x4
test-rook:
	./$(TARGET) rook 4 4 3 3
	./$(TARGET) rook 4 4 2 3
	./$(TARGET) rook 4 4 3 2

# 問題(1): キング 4x4
test-king:
	./$(TARGET) king 4 4 3 3
	./$(TARGET) king 4 4 2 3
	./$(TARGET) king 4 4 3 2

# 問題(2): クィーン
test-queen:
	./$(TARGET) queen 5 5 all
	./$(TARGET) queen 6 6 all

# 問題(3): ナイト
test-knight:
	./$(TARGET) knight 7 7 all
	./$(TARGET) knight 8 8 all

# すべてのテスト
test: $(TARGET)
	@echo "=== Test: Rook 4x4 (3,3) ==="
	./$(TARGET) rook 4 4 3 3
	@echo ""
	@echo "=== Test: King 4x4 (3,3) ==="
	./$(TARGET) king 4 4 3 3
