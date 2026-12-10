#ifndef PIECES_H
#define PIECES_H

#include <stdbool.h>

typedef enum {
    PIECE_NONE = 0,
    PIECE_PAWN,
    PIECE_KNIGHT,
    PIECE_BISHOP,
    PIECE_ROOK,
    PIECE_QUEEN,
    PIECE_KING
} PieceType;

typedef enum {
    COLOR_NONE = 0,
    COLOR_WHITE,
    COLOR_BLACK
} Color;

typedef struct {
    PieceType type;
    Color color;
} Piece;

static inline Piece piece_make(PieceType type, Color color) {
    Piece p;
    p.type = type;
    p.color = color;
    return p;
}

static inline Piece piece_empty(void) {
    return piece_make(PIECE_NONE, COLOR_NONE);
}

static inline bool piece_is_empty(Piece p) {
    return p.type == PIECE_NONE || p.color == COLOR_NONE;
}

const char *piece_type_name(PieceType type);
char piece_letter(PieceType type);
int piece_value(PieceType type);
Color color_opposite(Color c);

#endif /* PIECES_H */
