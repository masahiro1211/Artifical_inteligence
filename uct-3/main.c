#include <stdio.h>
#include <ctype.h>
#include <stdlib.h>
#include <sys/time.h>
#include <math.h>
#include "gamerule.h"
#include "montecarlo.h"
#include "minimax.h"

extern int PLAYOUT_MAX;
extern int EXPAND_THRESHOLD;
extern double C;
extern int DEPTH_MAX;

//for unix: getting time.
double cur_time()
{
 	struct timeval tp[1];
 	gettimeofday(tp, NULL);
 	return tp->tv_sec + tp->tv_usec * 1.0e-6;
}

//showing guides.
void show_guide()
{
	int i;
	printf("--- guide---\n");
	for (i = 0; i < AREA; i++) {
		printf("%2d|", i);
		if ((i + 1) % 4 == 0)
			printf("\n");
	}
	printf("-----------\n");
}

//get input from user.
int input_move(koma_type turn, const koma_type board[HEIGHT][AREA])
{
	char pos[100];	// buffer

	show_guide();
	while (1) {
		printf("input next pos(%s)[0-15]: ", get_koma_image(turn));
		fgets(pos, 100, stdin);

		if (!isdigit(pos[0])) {
			printf("Illegal input!\n");
			continue;
		}

		if (atoi(pos) >= 0 && atoi(pos) < AREA && is_puttable(atoi(pos), board)) break;

		printf("Illegal move!\n");
	}

	return atoi(pos);
}

int main(int argc, char **argv)
{
	koma_type turn;
	koma_type board[HEIGHT][AREA];
	int pos, layer;
	int win[2] = {};	//counting victory

	//choosing game
	turn = (argc > 1 && argv[1][0] != '0') ? WHITE : BLACK;
	PLAYOUT_MAX = argc > 2 ? atoi(argv[2]) : 10000;	// number of maximam playout

	printf("PLAYOUT_MAX: %d\n", PLAYOUT_MAX);

	init_board(board);
	print_board(board);

	while (1) {
		if (turn == BLACK) {
			//pos = input_move(turn, board);
			pos = uct(turn, board);
			printf("input next pos(%s)[0-15]: %d\n", get_koma_image(turn), pos);
		}
		else {
			//DEPTH_MAX = argc > 2 ? atoi(argv[2]) : 5;
			pos = minimax(turn, board);
    	printf("input next pos(%s)[0-15]: %d\n", get_koma_image(turn), pos);
		}
		layer = put_koma(pos, turn, board);

		print_board(board);

		if (chk_win(layer, pos, turn, board)) {
			win[turn - 1]++;
			printf("%s Win !!\n", get_koma_image(turn));
			break;
		}

		if (is_full(board)) {
			printf("Draw !!\n");
			break;
		}
		printf("--- next turn ---\n");
		turn = REVERSE(turn);
	}


	return 0;
}
