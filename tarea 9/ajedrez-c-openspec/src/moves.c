#include "moves.h"

#include <string.h>
#include <stdio.h>
#include <ctype.h>

static void push_move(MoveList *list, int fr, int fc, int tr, int tc, PieceType promo,
                      PieceType captured, bool ep, bool castle) {
    if (list->count >= 256) return;
    Move m;
    m.from_row = fr; m.from_col = fc;
    m.to_row = tr; m.to_col = tc;
    m.promotion = promo;
    m.captured = captured;
    m.is_en_passant = ep;
    m.is_castling = castle;
    list->items[list->count++] = m;
}

void movelist_init(MoveList *list) {
    list->count = 0;
}

void movelist_push(MoveList *list, Move m) {
    if (list->count >= 256) return;
    list->items[list->count++] = m;
}

bool move_equals(Move a, Move b) {
    return a.from_row == b.from_row && a.from_col == b.from_col &&
           a.to_row == b.to_row && a.to_col == b.to_col &&
           a.promotion == b.promotion;
}

bool moves_is_capture(const Board *b, Move m) {
    if (m.is_en_passant) return true;
    Piece target = board_get(b, m.to_row, m.to_col);
    return !piece_is_empty(target);
}

static bool is_pawn_start_row(Color c, int row) {
    return (c == COLOR_WHITE) ? (row == 6) : (row == 1);
}

static int pawn_dir(Color c) {
    return (c == COLOR_WHITE) ? -1 : 1;
}

static int promotion_row(Color c) {
    return (c == COLOR_WHITE) ? 0 : 7;
}

static void add_pawn_move(MoveList *list, const Board *b, int fr, int fc, int tr, int tc, bool ep) {
    Color c = board_get(b, fr, fc).color;
    Piece target = board_get(b, tr, tc);
    PieceType cap = ep ? PIECE_PAWN : (piece_is_empty(target) ? PIECE_NONE : target.type);
    if (tr == promotion_row(c)) {
        PieceType promos[4] = {PIECE_QUEEN, PIECE_ROOK, PIECE_BISHOP, PIECE_KNIGHT};
        for (int i = 0; i < 4; i++) {
            push_move(list, fr, fc, tr, tc, promos[i], cap, ep, false);
        }
    } else {
        push_move(list, fr, fc, tr, tc, PIECE_NONE, cap, ep, false);
    }
}

static void gen_pawn(const Board *b, int r, int c, Color color, MoveList *out) {
    int dir = pawn_dir(color);
    int r1 = r + dir;
    /* forward 1 */
    if (board_in_bounds(r1, c) && piece_is_empty(board_get(b, r1, c))) {
        add_pawn_move(out, b, r, c, r1, c, false);
        /* forward 2 */
        int r2 = r + 2 * dir;
        if (is_pawn_start_row(color, r) && board_in_bounds(r2, c) && piece_is_empty(board_get(b, r2, c))) {
            push_move(out, r, c, r2, c, PIECE_NONE, PIECE_NONE, false, false);
        }
    }
    /* captures */
    for (int dc = -1; dc <= 1; dc += 2) {
        int cc = c + dc;
        int rr = r + dir;
        if (!board_in_bounds(rr, cc)) continue;
        Piece target = board_get(b, rr, cc);
        if (!piece_is_empty(target) && target.color != color) {
            add_pawn_move(out, b, r, c, rr, cc, false);
        }
        /* en passant */
        if (b->en_passant_col == cc && b->en_passant_row == rr) {
            /* target square is empty, but capture is valid */
            Piece epPawn = board_get(b, r, cc);
            if (!piece_is_empty(epPawn) && epPawn.type == PIECE_PAWN && epPawn.color != color) {
                push_move(out, r, c, rr, cc, PIECE_NONE, PIECE_PAWN, true, false);
            }
        }
    }
}

static void gen_sliding(const Board *b, int r, int c, Color color, const int dirs[][2], int ndirs, MoveList *out) {
    for (int i = 0; i < ndirs; i++) {
        int dr = dirs[i][0], dc = dirs[i][1];
        int rr = r + dr, cc = c + dc;
        while (board_in_bounds(rr, cc)) {
            Piece target = board_get(b, rr, cc);
            if (piece_is_empty(target)) {
                push_move(out, r, c, rr, cc, PIECE_NONE, PIECE_NONE, false, false);
            } else {
                if (target.color != color) {
                    push_move(out, r, c, rr, cc, PIECE_NONE, target.type, false, false);
                }
                break;
            }
            rr += dr;
            cc += dc;
        }
    }
}

static void gen_knight(const Board *b, int r, int c, Color color, MoveList *out) {
    static const int offs[8][2] = {{-2,-1},{-2,1},{-1,-2},{-1,2},{1,-2},{1,2},{2,-1},{2,1}};
    for (int i = 0; i < 8; i++) {
        int rr = r + offs[i][0], cc = c + offs[i][1];
        if (!board_in_bounds(rr, cc)) continue;
        Piece t = board_get(b, rr, cc);
        if (piece_is_empty(t) || t.color != color) {
            push_move(out, r, c, rr, cc, PIECE_NONE, piece_is_empty(t) ? PIECE_NONE : t.type, false, false);
        }
    }
}

static void gen_king(const Board *b, int r, int c, Color color, MoveList *out) {
    for (int dr = -1; dr <= 1; dr++) {
        for (int dc = -1; dc <= 1; dc++) {
            if (dr == 0 && dc == 0) continue;
            int rr = r + dr, cc = c + dc;
            if (!board_in_bounds(rr, cc)) continue;
            Piece t = board_get(b, rr, cc);
            if (piece_is_empty(t) || t.color != color) {
                push_move(out, r, c, rr, cc, PIECE_NONE, piece_is_empty(t) ? PIECE_NONE : t.type, false, false);
            }
        }
    }
    /* Castling - generated as pseudo moves; legality filter will verify attacks/empty */
    if (color == COLOR_WHITE && r == 7 && c == 4) {
        if (b->castle_w_k) {
            /* squares f1(7,5), g1(7,6) empty */
            if (piece_is_empty(board_get(b, 7, 5)) && piece_is_empty(board_get(b, 7, 6))) {
                Piece rook = board_get(b, 7, 7);
                if (!piece_is_empty(rook) && rook.type == PIECE_ROOK && rook.color == COLOR_WHITE) {
                    push_move(out, 7, 4, 7, 6, PIECE_NONE, PIECE_NONE, false, true);
                }
            }
        }
        if (b->castle_w_q) {
            if (piece_is_empty(board_get(b, 7, 1)) && piece_is_empty(board_get(b, 7, 2)) && piece_is_empty(board_get(b, 7, 3))) {
                Piece rook = board_get(b, 7, 0);
                if (!piece_is_empty(rook) && rook.type == PIECE_ROOK && rook.color == COLOR_WHITE) {
                    push_move(out, 7, 4, 7, 2, PIECE_NONE, PIECE_NONE, false, true);
                }
            }
        }
    }
    if (color == COLOR_BLACK && r == 0 && c == 4) {
        if (b->castle_b_k) {
            if (piece_is_empty(board_get(b, 0, 5)) && piece_is_empty(board_get(b, 0, 6))) {
                Piece rook = board_get(b, 0, 7);
                if (!piece_is_empty(rook) && rook.type == PIECE_ROOK && rook.color == COLOR_BLACK) {
                    push_move(out, 0, 4, 0, 6, PIECE_NONE, PIECE_NONE, false, true);
                }
            }
        }
        if (b->castle_b_q) {
            if (piece_is_empty(board_get(b, 0, 1)) && piece_is_empty(board_get(b, 0, 2)) && piece_is_empty(board_get(b, 0, 3))) {
                Piece rook = board_get(b, 0, 0);
                if (!piece_is_empty(rook) && rook.type == PIECE_ROOK && rook.color == COLOR_BLACK) {
                    push_move(out, 0, 4, 0, 2, PIECE_NONE, PIECE_NONE, false, true);
                }
            }
        }
    }
}

void moves_generate_pseudo(const Board *b, Color color, MoveList *out) {
    movelist_init(out);
    static const int bishop_dirs[4][2] = {{-1,-1},{-1,1},{1,-1},{1,1}};
    static const int rook_dirs[4][2] = {{-1,0},{1,0},{0,-1},{0,1}};
    static const int queen_dirs[8][2] = {{-1,-1},{-1,1},{1,-1},{1,1},{-1,0},{1,0},{0,-1},{0,1}};
    for (int r = 0; r < 8; r++) {
        for (int c = 0; c < 8; c++) {
            Piece p = board_get(b, r, c);
            if (piece_is_empty(p) || p.color != color) continue;
            switch (p.type) {
                case PIECE_PAWN:   gen_pawn(b, r, c, color, out); break;
                case PIECE_KNIGHT: gen_knight(b, r, c, color, out); break;
                case PIECE_BISHOP: gen_sliding(b, r, c, color, bishop_dirs, 4, out); break;
                case PIECE_ROOK:   gen_sliding(b, r, c, color, rook_dirs, 4, out); break;
                case PIECE_QUEEN:  gen_sliding(b, r, c, color, queen_dirs, 8, out); break;
                case PIECE_KING:   gen_king(b, r, c, color, out); break;
                default: break;
            }
        }
    }
}

/* --- Attack detection --- */
bool moves_is_square_attacked(const Board *b, int row, int col, Color by_color) {
    /* Pawns */
    int pawn_dir_from_attacker = (by_color == COLOR_WHITE) ? 1 : -1; /* attacker pawn is one row behind in its move dir */
    /* A white pawn attacks "up" (row-1). So to be attacked by white pawn at (row+1, colÂ±1) */
    int pr = row + pawn_dir_from_attacker;
    for (int dc = -1; dc <= 1; dc += 2) {
        int pc = col + dc;
        if (board_in_bounds(pr, pc)) {
            Piece p = board_get(b, pr, pc);
            if (!piece_is_empty(p) && p.color == by_color && p.type == PIECE_PAWN) return true;
        }
    }
    /* Knights */
    static const int koffs[8][2] = {{-2,-1},{-2,1},{-1,-2},{-1,2},{1,-2},{1,2},{2,-1},{2,1}};
    for (int i = 0; i < 8; i++) {
        int rr = row + koffs[i][0], cc = col + koffs[i][1];
        if (!board_in_bounds(rr, cc)) continue;
        Piece p = board_get(b, rr, cc);
        if (!piece_is_empty(p) && p.color == by_color && p.type == PIECE_KNIGHT) return true;
    }
    /* Bishops/Queens (diagonals) */
    static const int bdirs[4][2] = {{-1,-1},{-1,1},{1,-1},{1,1}};
    for (int i = 0; i < 4; i++) {
        int rr = row + bdirs[i][0], cc = col + bdirs[i][1];
        while (board_in_bounds(rr, cc)) {
            Piece p = board_get(b, rr, cc);
            if (!piece_is_empty(p)) {
                if (p.color == by_color && (p.type == PIECE_BISHOP || p.type == PIECE_QUEEN)) return true;
                break;
            }
            rr += bdirs[i][0]; cc += bdirs[i][1];
        }
    }
    /* Rooks/Queens (straight) */
    static const int rdirs[4][2] = {{-1,0},{1,0},{0,-1},{0,1}};
    for (int i = 0; i < 4; i++) {
        int rr = row + rdirs[i][0], cc = col + rdirs[i][1];
        while (board_in_bounds(rr, cc)) {
            Piece p = board_get(b, rr, cc);
            if (!piece_is_empty(p)) {
                if (p.color == by_color && (p.type == PIECE_ROOK || p.type == PIECE_QUEEN)) return true;
                break;
            }
            rr += rdirs[i][0]; cc += rdirs[i][1];
        }
    }
    /* King */
    for (int dr = -1; dr <= 1; dr++) {
        for (int dc = -1; dc <= 1; dc++) {
            if (dr == 0 && dc == 0) continue;
            int rr = row + dr, cc = col + dc;
            if (!board_in_bounds(rr, cc)) continue;
            Piece p = board_get(b, rr, cc);
            if (!piece_is_empty(p) && p.color == by_color && p.type == PIECE_KING) return true;
        }
    }
    return false;
}

bool moves_is_in_check(const Board *b, Color color) {
    int kr, kc;
    if (!board_find_king(b, color, &kr, &kc)) return false; /* should not happen */
    return moves_is_square_attacked(b, kr, kc, color_opposite(color));
}

/* --- Make / Unmake --- */

static void clear_castling_if_rook_captured(Board *b, int row, int col) {
    if (row == 7 && col == 0) b->castle_w_q = false;
    if (row == 7 && col == 7) b->castle_w_k = false;
    if (row == 0 && col == 0) b->castle_b_q = false;
    if (row == 0 && col == 7) b->castle_b_k = false;
}

static void clear_castling_if_rook_moved(Board *b, Color color, int from_row, int from_col) {
    if (color == COLOR_WHITE) {
        if (from_row == 7 && from_col == 0) b->castle_w_q = false;
        if (from_row == 7 && from_col == 7) b->castle_w_k = false;
    } else {
        if (from_row == 0 && from_col == 0) b->castle_b_q = false;
        if (from_row == 0 && from_col == 7) b->castle_b_k = false;
    }
}

void move_make(Board *b, Move m, Piece *out_captured_piece) {
    Piece moving = board_get(b, m.from_row, m.from_col);
    Piece captured = piece_empty();
    int old_ep_col = b->en_passant_col;
    int old_ep_row = b->en_passant_row;
    (void)old_ep_col; (void)old_ep_row;

    /* save captured piece (full piece) */
    if (m.is_en_passant) {
        int cap_row = m.from_row;
        int cap_col = m.to_col;
        captured = board_get(b, cap_row, cap_col);
        board_set(b, cap_row, cap_col, piece_empty());
    } else {
        captured = board_get(b, m.to_row, m.to_col);
    }
    if (out_captured_piece) *out_captured_piece = captured;

    /* move piece */
    board_set(b, m.to_row, m.to_col, moving);
    board_set(b, m.from_row, m.from_col, piece_empty());

    /* promotion */
    if (m.promotion != PIECE_NONE && moving.type == PIECE_PAWN) {
        board_set(b, m.to_row, m.to_col, piece_make(m.promotion, moving.color));
    }

    /* castling rook move */
    if (m.is_castling && moving.type == PIECE_KING) {
        if (m.to_col == 6) { /* king side */
            Piece rook = board_get(b, m.from_row, 7);
            board_set(b, m.from_row, 5, rook);
            board_set(b, m.from_row, 7, piece_empty());
        } else if (m.to_col == 2) { /* queen side */
            Piece rook = board_get(b, m.from_row, 0);
            board_set(b, m.from_row, 3, rook);
            board_set(b, m.from_row, 0, piece_empty());
        }
    }

    /* update halfmove clock */
    if (moving.type == PIECE_PAWN || !piece_is_empty(captured)) {
        b->halfmove_clock = 0;
    } else {
        b->halfmove_clock++;
    }

    /* update castling rights */
    if (moving.type == PIECE_KING) {
        if (moving.color == COLOR_WHITE) { b->castle_w_k = false; b->castle_w_q = false; }
        else { b->castle_b_k = false; b->castle_b_q = false; }
    }
    if (moving.type == PIECE_ROOK) {
        clear_castling_if_rook_moved(b, moving.color, m.from_row, m.from_col);
    }
    /* if a rook was captured on its home square */
    if (!piece_is_empty(captured) && captured.type == PIECE_ROOK) {
        clear_castling_if_rook_captured(b, m.to_row, m.to_col);
    }
    /* Also handle capture of rook on original square when captured piece was rook (en passant not possible for rook) */
    /* For normal capture, to_row/to_col is the rook square */

    /* en passant target */
    b->en_passant_col = -1;
    b->en_passant_row = -1;
    if (moving.type == PIECE_PAWN) {
        int diff = m.to_row - m.from_row;
        if (diff == 2 || diff == -2) {
            b->en_passant_col = m.from_col;
            b->en_passant_row = (m.from_row + m.to_row) / 2;
        }
    }

    /* fullmove number */
    if (moving.color == COLOR_BLACK) {
        b->fullmove_number++;
    }

    b->side_to_move = color_opposite(moving.color);
}

void move_unmake(Board *b, Move m, Piece captured_piece,
                 bool prev_wk, bool prev_wq, bool prev_bk, bool prev_bq,
                 int prev_ep_col, int prev_ep_row, int prev_halfmove) {
    /* side_to_move was switched in make; revert */
    Color moved_color = color_opposite(b->side_to_move);
    b->side_to_move = moved_color;

    /* revert fullmove */
    if (moved_color == COLOR_BLACK) {
        b->fullmove_number--;
    }

    /* move piece back */
    Piece moving = board_get(b, m.to_row, m.to_col);
    /* if promotion, restore pawn */
    if (m.promotion != PIECE_NONE) {
        moving = piece_make(PIECE_PAWN, moved_color);
    }
    board_set(b, m.from_row, m.from_col, moving);
    board_set(b, m.to_row, m.to_col, piece_empty());

    /* restore captured */
    if (m.is_en_passant) {
        int cap_row = m.from_row;
        int cap_col = m.to_col;
        board_set(b, cap_row, cap_col, captured_piece);
        /* to square stays empty */
    } else {
        board_set(b, m.to_row, m.to_col, captured_piece);
    }

    /* undo castling rook move */
    if (m.is_castling && moving.type == PIECE_KING) {
        if (m.to_col == 6) {
            Piece rook = board_get(b, m.from_row, 5);
            board_set(b, m.from_row, 7, rook);
            board_set(b, m.from_row, 5, piece_empty());
        } else if (m.to_col == 2) {
            Piece rook = board_get(b, m.from_row, 3);
            board_set(b, m.from_row, 0, rook);
            board_set(b, m.from_row, 3, piece_empty());
        }
    }

    /* restore state */
    b->castle_w_k = prev_wk;
    b->castle_w_q = prev_wq;
    b->castle_b_k = prev_bk;
    b->castle_b_q = prev_bq;
    b->en_passant_col = prev_ep_col;
    b->en_passant_row = prev_ep_row;
    b->halfmove_clock = prev_halfmove;
}

/* --- Legal move filtering --- */

static bool move_leaves_king_in_check(const Board *b, Move m, Color color) {
    Board tmp;
    board_copy(&tmp, b);
    Piece cap;
    move_make(&tmp, m, &cap);
    return moves_is_in_check(&tmp, color);
}

void moves_generate_legal(const Board *b, Color color, MoveList *out) {
    MoveList pseudo;
    moves_generate_pseudo(b, color, &pseudo);
    movelist_init(out);
    for (int i = 0; i < pseudo.count; i++) {
        Move m = pseudo.items[i];
        /* Extra castling validation: king not in check, not passing through attacked square */
        if (m.is_castling) {
            if (moves_is_in_check(b, color)) continue;
            int mid_col = (m.to_col == 6) ? 5 : 3;
            if (moves_is_square_attacked(b, m.from_row, mid_col, color_opposite(color))) continue;
            /* destination square also must not be attacked - will be caught by generic check below too */
        }
        if (!move_leaves_king_in_check(b, m, color)) {
            movelist_push(out, m);
        }
    }
}

bool moves_has_legal_move(const Board *b, Color color) {
    MoveList legal;
    moves_generate_legal(b, color, &legal);
    return legal.count > 0;
}

bool moves_is_legal(const Board *b, Move m) {
    MoveList legal;
    moves_generate_legal(b, b->side_to_move, &legal);
    for (int i = 0; i < legal.count; i++) {
        if (move_equals(legal.items[i], m)) return true;
    }
    return false;
}

/* --- SAN generation --- */

static char piece_san_letter(PieceType t) {
    switch (t) {
        case PIECE_KNIGHT: return 'N';
        case PIECE_BISHOP: return 'B';
        case PIECE_ROOK:   return 'R';
        case PIECE_QUEEN:  return 'Q';
        case PIECE_KING:   return 'K';
        default: return '\0';
    }
}

void moves_to_san(const Board *b, Move m, char *out, size_t out_size) {
    if (!out || out_size == 0) return;
    out[0] = '\0';
    Piece moving = board_get(b, m.from_row, m.from_col);
    if (piece_is_empty(moving)) {
        snprintf(out, out_size, "??");
        return;
    }

    /* Castling */
    if (m.is_castling) {
        if (m.to_col == 6) snprintf(out, out_size, "O-O");
        else snprintf(out, out_size, "O-O-O");
        /* check/mate suffix */
        Board tmp; board_copy(&tmp, b); Piece cap; move_make(&tmp, m, &cap);
        Color opp = color_opposite(moving.color);
        if (moves_is_in_check(&tmp, opp)) {
            MoveList oppMoves; moves_generate_legal(&tmp, opp, &oppMoves);
            strncat(out, oppMoves.count == 0 ? "#" : "+", out_size - strlen(out) - 1);
        }
        return;
    }

    char buf[32] = {0};
    size_t pos = 0;
    bool is_capture = m.is_en_passant || !piece_is_empty(board_get(b, m.to_row, m.to_col));

    if (moving.type == PIECE_PAWN) {
        if (is_capture) {
            buf[pos++] = (char)('a' + m.from_col);
            buf[pos++] = 'x';
        }
        buf[pos++] = (char)('a' + m.to_col);
        buf[pos++] = (char)('0' + (8 - m.to_row));
        if (m.promotion != PIECE_NONE) {
            buf[pos++] = '=';
            buf[pos++] = piece_san_letter(m.promotion);
        }
    } else {
        buf[pos++] = piece_san_letter(moving.type);

        /* Disambiguation */
        MoveList legal;
        moves_generate_legal(b, moving.color, &legal);
        bool same_file = false, same_rank = false, conflict = false;
        for (int i = 0; i < legal.count; i++) {
            Move o = legal.items[i];
            if (o.from_row == m.from_row && o.from_col == m.from_col) continue;
            if (o.to_row != m.to_row || o.to_col != m.to_col) continue;
            Piece op = board_get(b, o.from_row, o.from_col);
            if (op.type != moving.type || op.color != moving.color) continue;
            conflict = true;
            if (o.from_col == m.from_col) same_file = true;
            if (o.from_row == m.from_row) same_rank = true;
        }
        if (conflict) {
            if (!same_rank) {
                buf[pos++] = (char)('a' + m.from_col);
            } else if (!same_file) {
                buf[pos++] = (char)('0' + (8 - m.from_row));
            } else {
                buf[pos++] = (char)('a' + m.from_col);
                buf[pos++] = (char)('0' + (8 - m.from_row));
            }
        }

        if (is_capture) buf[pos++] = 'x';
        buf[pos++] = (char)('a' + m.to_col);
        buf[pos++] = (char)('0' + (8 - m.to_row));
    }

    buf[pos] = '\0';

    /* Check / mate suffix */
    Board tmp; board_copy(&tmp, b); Piece cap; move_make(&tmp, m, &cap);
    Color opp = color_opposite(moving.color);
    if (moves_is_in_check(&tmp, opp)) {
        MoveList oppMoves; moves_generate_legal(&tmp, opp, &oppMoves);
        if (oppMoves.count == 0) strncat(buf, "#", sizeof(buf) - strlen(buf) - 1);
        else strncat(buf, "+", sizeof(buf) - strlen(buf) - 1);
    }

    snprintf(out, out_size, "%s", buf);
}


const char *moves_status_text(const Board *b, Color side_to_move) {
    bool in_check = moves_is_in_check(b, side_to_move);
    bool has_move = moves_has_legal_move(b, side_to_move);
    if (in_check && !has_move) return "Jaque mate";
    if (!in_check && !has_move) return "Ahogado";
    if (in_check) return "Jaque";
    return "En juego";
}
