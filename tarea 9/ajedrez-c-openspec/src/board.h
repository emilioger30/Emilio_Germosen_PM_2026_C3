#ifndef BOARD_H
#define BOARD_H

#include "pieces.h"
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    Piece squares[8][8]; /* [row][col], row 0 = rank 8 (top), row 7 = rank 1 (bottom) */
    Color side_to_move;
    bool castle_w_k;
    bool castle_w_q;
    bool castle_b_k;
    bool castle_b_q;
    int en_passant_col; /* -1 if none */
    int en_passant_row; /* row of the en passant target square */
    int halfmove_clock;
    int fullmove_number;
} Board;

void board_init_empty(Board *b);
void board_init_startpos(Board *b);
void board_copy(Board *dst, const Board *src);

static inline bool board_in_bounds(int row, int col) {
    return row >= 0 && row < 8 && col >= 0 && col < 8;
}

Piece board_get(const Board *b, int row, int col);
void board_set(Board *b, int row, int col, Piece p);

bool board_find_king(const Board *b, Color color, int *out_row, int *out_col);

/* Coordinate helpers: algebraic like "e2" */
bool board_algebraic_to_coord(const char *sq, int *out_row, int *out_col);
void board_coord_to_algebraic(int row, int col, char out[3]);

/* Returns true if colors are different and both non-empty (capture possible) */
bool board_is_enemy(Piece a, Piece b);
bool board_is_friend(Piece a, Piece b);

#endif /* BOARD_H */
