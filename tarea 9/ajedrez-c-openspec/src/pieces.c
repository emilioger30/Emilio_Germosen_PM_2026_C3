#include "pieces.h"

const char *piece_type_name(PieceType type) {
    switch (type) {
        case PIECE_PAWN:   return "Peon";
        case PIECE_KNIGHT: return "Caballo";
        case PIECE_BISHOP: return "Alfil";
        case PIECE_ROOK:   return "Torre";
        case PIECE_QUEEN:  return "Dama";
        case PIECE_KING:   return "Rey";
        default:           return "Vacio";
    }
}

char piece_letter(PieceType type) {
    switch (type) {
        case PIECE_PAWN:   return 'P';
        case PIECE_KNIGHT: return 'N';
        case PIECE_BISHOP: return 'B';
        case PIECE_ROOK:   return 'R';
        case PIECE_QUEEN:  return 'Q';
        case PIECE_KING:   return 'K';
        default:           return '.';
    }
}

int piece_value(PieceType type) {
    switch (type) {
        case PIECE_PAWN:   return 100;
        case PIECE_KNIGHT: return 320;
        case PIECE_BISHOP: return 330;
        case PIECE_ROOK:   return 500;
        case PIECE_QUEEN:  return 900;
        case PIECE_KING:   return 20000;
        default:           return 0;
    }
}

Color color_opposite(Color c) {
    if (c == COLOR_WHITE) return COLOR_BLACK;
    if (c == COLOR_BLACK) return COLOR_WHITE;
    return COLOR_NONE;
}
