#ifndef MOVES_H
#define MOVES_H

#include "board.h"
#include <stdbool.h>
#include <stddef.h>

typedef struct {
    int from_row, from_col;
    int to_row, to_col;
    PieceType promotion;   /* PIECE_NONE if not promotion */
    PieceType captured;    /* captured piece type, PIECE_NONE if none (for convenience) */
    bool is_en_passant;
    bool is_castling;
} Move;

typedef struct {
    Move items[256];
    int count;
} MoveList;

void movelist_init(MoveList *list);
void movelist_push(MoveList *list, Move m);

bool move_equals(Move a, Move b);

/* Move application */
void move_make(Board *b, Move m, Piece *out_captured_piece);
void move_unmake(Board *b, Move m, Piece captured_piece,
                 bool prev_wk, bool prev_wq, bool prev_bk, bool prev_bq,
                 int prev_ep_col, int prev_ep_row, int prev_halfmove);

/* Attack / check */
bool moves_is_square_attacked(const Board *b, int row, int col, Color by_color);
bool moves_is_in_check(const Board *b, Color color);

/* Generation */
void moves_generate_pseudo(const Board *b, Color color, MoveList *out);
void moves_generate_legal(const Board *b, Color color, MoveList *out);
bool moves_has_legal_move(const Board *b, Color color);
bool moves_is_legal(const Board *b, Move m);

/* Utility */
bool moves_is_capture(const Board *b, Move m);
const char *moves_status_text(const Board *b, Color side_to_move);

/* SAN */
void moves_to_san(const Board *b, Move m, char *out, size_t out_size);

#endif /* MOVES_H */
