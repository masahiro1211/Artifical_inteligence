#include <stdio.h>
#include "gamerule.h"
#include "minimax.h"

int DEPTH_MAX = 5;

// evaluating elements of the board.
int eval_board[HEIGHT][AREA] =
{
	{
		 50, -10, -10,  50,
		-10,  10,  10, -10,
		-10,  10,  10, -10,
		 50, -10, -10,  50,
	},
	{
		-10,  10,  10, -10,
		 10,  30,  30,  10,
		 10,  30,  30,  10,
		-10,   0,   0, -10,
	},
	{
		-10,  10,  10, -10,
		 10,  30,  30,  10,
		 10,  30,  30,  10,
		-10,  10,  10, -10,
	},
	{
		 50, -10, -10,  50,
		-10,  10,  10, -10,
		-10,  10,  10, -10,
		 50, -10, -10,  50,
	},
};

//evaluating func.
int get_evaluation_value(koma_type mycolor, const koma_type board[HEIGHT][AREA])
{
	int i, j;
	int value = 0;
	// static int RATE = 10;

  //variation : number of "reach"
	// value += RATE * get_reach(mycolor, board);
	// value -= RATE * get_reach(REVERSE(mycolor), board);

	//scoring.
	for (i = 0; i < HEIGHT; i++) {
		for (j = 0; j < AREA; j++) {
			koma_type temp = board[i][j];
			if (temp == mycolor)
				value += eval_board[i][j];
			else if (temp == REVERSE(mycolor))
				value -= eval_board[i][j];
		}
	}

	return value;
}

//minimax + αβ
int minimax_t(int depth, int al, int be,
	koma_type turn, koma_type board[HEIGHT][AREA], int* res)
{
	int hands[AREA];
	int nhands;
	int value;
	int layer;
	int i;

	if (depth >= DEPTH_MAX)	return get_evaluation_value(turn, board);

	nhands = make_legal(board, hands);

	for (i = 0; i < nhands; i++) {
		layer = put_koma(hands[i], turn, board);

		if (chk_win(layer, hands[i], turn, board))
			value = WIN_VAL;
		else if (is_full(board))
			value = 0;
		else
			value = -minimax_t(depth + 1, -be, -al, REVERSE(turn), board, res);

		pick_koma(hands[i], board);

		if (value > al) {
			al = value;
			if (depth == 0)	*res = hands[i];
		}

		if (value >= be) break;
	}
	return al;
}

//minimax + αβ
int minimax(koma_type turn, const koma_type board[HEIGHT][AREA])
{
	int value;
	int res;
	koma_type copy[HEIGHT][AREA];

	copy_board(board, copy);


	value = minimax_t(0, ALPHA, BETA, turn, copy, &res);
	// if (value == WIN_VAL)
	// 	printf("CP find wins!\n");
	// else if (value == -WIN_VAL)
	// 	printf("CP find lose...\n");
	return res;
}
