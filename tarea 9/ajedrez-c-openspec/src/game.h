#ifndef GAME_H
#define GAME_H

#include "board.h"
#include "moves.h"
#include "history.h"
#include <stdbool.h>

typedef enum {
    MODE_PVP = 0,
    MODE_PVC = 1
} GameMode;

typedef enum {
    DIFF_EASY = 1,
    DIFF_MEDIUM = 2,
    DIFF_HARD = 3
} Difficulty;

typedef enum {
    GAME_RUNNING = 0,
    GAME_CHECKMATE_WHITE_WINS,
    GAME_CHECKMATE_BLACK_WINS,
    GAME_STALEMATE,
    GAME_DRAW_MATERIAL,
    GAME_DRAW_FIFTY,
    GAME_DRAW_REPETITION,
    GAME_RESIGNED
} GameStatus;

typedef struct {
    Board board;
    History history;
    GameMode mode;
    Difficulty difficulty;
    Color human_color; /* for PVC: human plays this color */
    GameStatus status;
} Game;

void game_init(Game *g);
void game_new(Game *g, GameMode mode, Difficulty diff, Color human_color);

bool game_apply_move(Game *g, Move m);
bool game_undo(Game *g); /* undoes one ply; in PVC may undo two plies (handled by caller or by flag) */
bool game_undo_ply(Game *g);

GameStatus game_compute_status(Game *g);
const char *game_status_text(const Game *g);
bool game_is_over(const Game *g);

bool game_is_insufficient_material(const Board *b);

void game_legal_moves_from(const Game *g, int row, int col, MoveList *out);

#endif /* GAME_H */
