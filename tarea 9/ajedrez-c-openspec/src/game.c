#include "game.h"
#include <string.h>
#include <stdio.h>


bool game_is_insufficient_material(const Board *b) {
    int white_bishops = 0, black_bishops = 0;
    int white_knights = 0, black_knights = 0;
    int white_other = 0, black_other = 0; /* pawns/rooks/queens */
    int white_bishop_sq_color = -1, black_bishop_sq_color = -1; /* 0 light,1 dark */

    for (int r = 0; r < 8; r++) {
        for (int c = 0; c < 8; c++) {
            Piece p = board_get(b, r, c);
            if (piece_is_empty(p)) continue;
            if (p.type == PIECE_KING) continue;
            if (p.type == PIECE_PAWN || p.type == PIECE_ROOK || p.type == PIECE_QUEEN) {
                if (p.color == COLOR_WHITE) white_other++; else black_other++;
                continue;
            }
            if (p.type == PIECE_BISHOP) {
                int sq_color = (r + c) % 2;
                if (p.color == COLOR_WHITE) { white_bishops++; white_bishop_sq_color = sq_color; }
                else { black_bishops++; black_bishop_sq_color = sq_color; }
                continue;
            }
            if (p.type == PIECE_KNIGHT) {
                if (p.color == COLOR_WHITE) white_knights++; else black_knights++;
                continue;
            }
        }
    }

    if (white_other > 0 || black_other > 0) return false;

    int white_minors = white_bishops + white_knights;
    int black_minors = black_bishops + black_knights;
    int total_minors = white_minors + black_minors;

    /* K vs K */
    if (total_minors == 0) return true;
    /* K+N vs K or K+B vs K */
    if (total_minors == 1) return true;
    /* K+B vs K+B same color bishops */
    if (white_bishops == 1 && black_bishops == 1 && white_knights == 0 && black_knights == 0) {
        if (white_bishop_sq_color == black_bishop_sq_color) return true;
    }

    return false;
}

void game_init(Game *g) {
    memset(g, 0, sizeof(*g));
    history_init(&g->history);
    board_init_startpos(&g->board);
    g->mode = MODE_PVP;
    g->difficulty = DIFF_MEDIUM;
    g->human_color = COLOR_WHITE;
    g->status = GAME_RUNNING;
}

void game_new(Game *g, GameMode mode, Difficulty diff, Color human_color) {
    history_init(&g->history);
    board_init_startpos(&g->board);
    g->mode = mode;
    g->difficulty = diff;
    g->human_color = human_color;
    g->status = GAME_RUNNING;
    /* record initial position for repetition */
    history_record_position(&g->history, &g->board);
}

GameStatus game_compute_status(Game *g) {
    Board *b = &g->board;
    Color side = b->side_to_move;
    bool in_check = moves_is_in_check(b, side);
    bool has_move = moves_has_legal_move(b, side);

    if (in_check && !has_move) {
        return (side == COLOR_WHITE) ? GAME_CHECKMATE_BLACK_WINS : GAME_CHECKMATE_WHITE_WINS;
    }
    if (!in_check && !has_move) {
        return GAME_STALEMATE;
    }
    if (game_is_insufficient_material(b)) {
        return GAME_DRAW_MATERIAL;
    }
    if (b->halfmove_clock >= 100) {
        return GAME_DRAW_FIFTY;
    }
    uint64_t hash = history_hash_position(&g->history, b);
    if (history_repetition_count(&g->history, hash) >= 3) {
        return GAME_DRAW_REPETITION;
    }
    return GAME_RUNNING;
}

const char *game_status_text(const Game *g) {
    switch (g->status) {
        case GAME_RUNNING: {
            if (moves_is_in_check(&g->board, g->board.side_to_move)) return "Jaque";
            return "En juego";
        }
        case GAME_CHECKMATE_WHITE_WINS: return "Jaque mate - Ganan blancas";
        case GAME_CHECKMATE_BLACK_WINS: return "Jaque mate - Ganan negras";
        case GAME_STALEMATE: return "Tablas por ahogado";
        case GAME_DRAW_MATERIAL: return "Tablas por material insuficiente";
        case GAME_DRAW_FIFTY: return "Tablas por regla de 50 movimientos";
        case GAME_DRAW_REPETITION: return "Tablas por triple repeticion";
        case GAME_RESIGNED: return "Partida terminada";
        default: return "Desconocido";
    }
}

bool game_is_over(const Game *g) {
    return g->status != GAME_RUNNING;
}

bool game_apply_move(Game *g, Move m) {
    if (g->status != GAME_RUNNING) return false;
    /* Ensure move is legal */
    MoveList legal;
    moves_generate_legal(&g->board, g->board.side_to_move, &legal);
    bool found = false;
    Move legal_move = m;
    for (int i = 0; i < legal.count; i++) {
        if (move_equals(legal.items[i], m)) {
            /* keep the legal version (has captured/en passant flags set properly) */
            legal_move = legal.items[i];
            /* but preserve promotion chosen by caller */
            if (m.promotion != PIECE_NONE) legal_move.promotion = m.promotion;
            /* if caller didn't specify promotion but it's a promotion move, default to queen */
            if (legal_move.promotion == PIECE_NONE && m.promotion == PIECE_NONE) {
                Piece moving = board_get(&g->board, m.from_row, m.from_col);
                if (moving.type == PIECE_PAWN) {
                    int promo_row = (moving.color == COLOR_WHITE) ? 0 : 7;
                    if (m.to_row == promo_row) {
                        /* find a matching promotion move (queen) */
                        for (int j = 0; j < legal.count; j++) {
                            if (legal.items[j].from_row == m.from_row && legal.items[j].from_col == m.from_col &&
                                legal.items[j].to_row == m.to_row && legal.items[j].to_col == m.to_col &&
                                legal.items[j].promotion == PIECE_QUEEN) {
                                legal_move = legal.items[j];
                                break;
                            }
                        }
                    }
                }
            }
            found = true;
            /* if multiple promotions match, prefer exact match */
            if (legal.items[i].promotion == m.promotion) { legal_move = legal.items[i]; break; }
        }
    }
    if (!found) return false;

    HistoryEntry e;
    memset(&e, 0, sizeof(e));
    e.move = legal_move;
    e.prev_castle_w_k = g->board.castle_w_k;
    e.prev_castle_w_q = g->board.castle_w_q;
    e.prev_castle_b_k = g->board.castle_b_k;
    e.prev_castle_b_q = g->board.castle_b_q;
    e.prev_en_passant_col = g->board.en_passant_col;
    e.prev_en_passant_row = g->board.en_passant_row;
    e.prev_halfmove_clock = g->board.halfmove_clock;

    /* compute SAN before making move (needs board state before move) */
    moves_to_san(&g->board, legal_move, e.san, sizeof(e.san));

    Piece captured_piece;
    move_make(&g->board, legal_move, &captured_piece);
    e.captured_piece = captured_piece;
    e.position_hash = history_hash_position(&g->history, &g->board);

    history_push(&g->history, &e);
    history_record_position(&g->history, &g->board);

    g->status = game_compute_status(g);
    return true;
}

bool game_undo_ply(Game *g) {
    HistoryEntry e;
    if (!history_pop(&g->history, &e)) return false;
    history_remove_last_hash(&g->history);
    move_unmake(&g->board, e.move, e.captured_piece,
                e.prev_castle_w_k, e.prev_castle_w_q, e.prev_castle_b_k, e.prev_castle_b_q,
                e.prev_en_passant_col, e.prev_en_passant_row, e.prev_halfmove_clock);
    g->status = game_compute_status(g);
    return true;
}

bool game_undo(Game *g) {
    if (g->history.count <= 0) return false;
    if (g->mode == MODE_PVC) {
        /* Undo until it's the human's turn (or no more history). */
        bool any = false;
        int guard = 0;
        while (g->history.count > 0 && guard < 4) {
            if (!game_undo_ply(g)) break;
            any = true;
            guard++;
            if (g->board.side_to_move == g->human_color) break;
        }
        /* If we ended up not on human turn (e.g. human is black and we undid only AI move), try one more */
        if (g->history.count > 0 && g->board.side_to_move != g->human_color) {
            if (game_undo_ply(g)) any = true;
        }
        return any;
    }
    return game_undo_ply(g);
}

void game_legal_moves_from(const Game *g, int row, int col, MoveList *out) {
    movelist_init(out);
    MoveList legal;
    moves_generate_legal(&g->board, g->board.side_to_move, &legal);
    for (int i = 0; i < legal.count; i++) {
        if (legal.items[i].from_row == row && legal.items[i].from_col == col) {
            movelist_push(out, legal.items[i]);
        }
    }
}


