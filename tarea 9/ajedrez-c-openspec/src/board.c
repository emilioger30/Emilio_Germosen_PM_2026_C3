#include "board.h"
#include <string.h>
#include <ctype.h>

void board_init_empty(Board *b) {
    memset(b, 0, sizeof(*b));
    for (int r = 0; r < 8; r++) {
        for (int c = 0; c < 8; c++) {
            b->squares[r][c] = piece_empty();
        }
    }
    b->side_to_move = COLOR_WHITE;
    b->castle_w_k = false;
    b->castle_w_q = false;
    b->castle_b_k = false;
    b->castle_b_q = false;
    b->en_passant_col = -1;
    b->en_passant_row = -1;
    b->halfmove_clock = 0;
    b->fullmove_number = 1;
}

void board_init_startpos(Board *b) {
    board_init_empty(b);

    /* Black back rank (row 0 = rank 8) */
    PieceType back[8] = {PIECE_ROOK, PIECE_KNIGHT, PIECE_BISHOP, PIECE_QUEEN,
                         PIECE_KING, PIECE_BISHOP, PIECE_KNIGHT, PIECE_ROOK};
    for (int c = 0; c < 8; c++) {
        b->squares[0][c] = piece_make(back[c], COLOR_BLACK);
        b->squares[1][c] = piece_make(PIECE_PAWN, COLOR_BLACK);
        b->squares[6][c] = piece_make(PIECE_PAWN, COLOR_WHITE);
        b->squares[7][c] = piece_make(back[c], COLOR_WHITE);
    }

    b->side_to_move = COLOR_WHITE;
    b->castle_w_k = true;
    b->castle_w_q = true;
    b->castle_b_k = true;
    b->castle_b_q = true;
    b->en_passant_col = -1;
    b->en_passant_row = -1;
    b->halfmove_clock = 0;
    b->fullmove_number = 1;
}

void board_copy(Board *dst, const Board *src) {
    memcpy(dst, src, sizeof(*dst));
}

Piece board_get(const Board *b, int row, int col) {
    if (!board_in_bounds(row, col)) return piece_empty();
    return b->squares[row][col];
}

void board_set(Board *b, int row, int col, Piece p) {
    if (!board_in_bounds(row, col)) return;
    b->squares[row][col] = p;
}

bool board_find_king(const Board *b, Color color, int *out_row, int *out_col) {
    for (int r = 0; r < 8; r++) {
        for (int c = 0; c < 8; c++) {
            Piece p = b->squares[r][c];
            if (p.type == PIECE_KING && p.color == color) {
                if (out_row) *out_row = r;
                if (out_col) *out_col = c;
                return true;
            }
        }
    }
    return false;
}

bool board_algebraic_to_coord(const char *sq, int *out_row, int *out_col) {
    if (!sq || !sq[0] || !sq[1]) return false;
    char file = (char)tolower((unsigned char)sq[0]);
    char rank = sq[1];
    if (file < 'a' || file > 'h') return false;
    if (rank < '1' || rank > '8') return false;
    int col = file - 'a';
    int rank_num = rank - '0'; /* 1..8 */
    int row = 8 - rank_num;    /* rank 8 -> row 0 */
    if (out_row) *out_row = row;
    if (out_col) *out_col = col;
    return true;
}

void board_coord_to_algebraic(int row, int col, char out[3]) {
    if (!out) return;
    if (!board_in_bounds(row, col)) {
        out[0] = '?';
        out[1] = '?';
        out[2] = '\0';
        return;
    }
    out[0] = (char)('a' + col);
    out[1] = (char)('0' + (8 - row));
    out[2] = '\0';
}

bool board_is_enemy(Piece a, Piece b) {
    return !piece_is_empty(a) && !piece_is_empty(b) && a.color != b.color;
}

bool board_is_friend(Piece a, Piece b) {
    return !piece_is_empty(a) && !piece_is_empty(b) && a.color == b.color;
}
