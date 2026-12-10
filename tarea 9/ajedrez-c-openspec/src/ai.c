#include "ai.h"
#include <limits.h>
#include <stdlib.h>

static int piece_square_bonus(PieceType type, Color color, int row, int col) {
    /* Tables from white perspective (row 0 = rank 8). For black, mirror vertically. */
    static const int pawn_tbl[8][8] = {
        {  0,  0,  0,  0,  0,  0,  0,  0},
        { 50, 50, 50, 50, 50, 50, 50, 50},
        { 10, 10, 20, 30, 30, 20, 10, 10},
        {  5,  5, 10, 25, 25, 10,  5,  5},
        {  0,  0,  0, 20, 20,  0,  0,  0},
        {  5, -5,-10,  0,  0,-10, -5,  5},
        {  5, 10, 10,-20,-20, 10, 10,  5},
        {  0,  0,  0,  0,  0,  0,  0,  0}
    };
    static const int knight_tbl[8][8] = {
        {-50,-40,-30,-30,-30,-30,-40,-50},
        {-40,-20,  0,  0,  0,  0,-20,-40},
        {-30,  0, 10, 15, 15, 10,  0,-30},
        {-30,  5, 15, 20, 20, 15,  5,-30},
        {-30,  0, 15, 20, 20, 15,  0,-30},
        {-30,  5, 10, 15, 15, 10,  5,-30},
        {-40,-20,  0,  5,  5,  0,-20,-40},
        {-50,-40,-30,-30,-30,-30,-40,-50}
    };
    static const int bishop_tbl[8][8] = {
        {-20,-10,-10,-10,-10,-10,-10,-20},
        {-10,  0,  0,  0,  0,  0,  0,-10},
        {-10,  0,  5, 10, 10,  5,  0,-10},
        {-10,  5,  5, 10, 10,  5,  5,-10},
        {-10,  0, 10, 10, 10, 10,  0,-10},
        {-10, 10, 10, 10, 10, 10, 10,-10},
        {-10,  5,  0,  0,  0,  0,  5,-10},
        {-20,-10,-10,-10,-10,-10,-10,-20}
    };
    static const int rook_tbl[8][8] = {
        {  0,  0,  0,  0,  0,  0,  0,  0},
        {  5, 10, 10, 10, 10, 10, 10,  5},
        { -5,  0,  0,  0,  0,  0,  0, -5},
        { -5,  0,  0,  0,  0,  0,  0, -5},
        { -5,  0,  0,  0,  0,  0,  0, -5},
        { -5,  0,  0,  0,  0,  0,  0, -5},
        { -5,  0,  0,  0,  0,  0,  0, -5},
        {  0,  0,  0,  5,  5,  0,  0,  0}
    };
    static const int queen_tbl[8][8] = {
        {-20,-10,-10, -5, -5,-10,-10,-20},
        {-10,  0,  0,  0,  0,  0,  0,-10},
        {-10,  0,  5,  5,  5,  5,  0,-10},
        { -5,  0,  5,  5,  5,  5,  0, -5},
        {  0,  0,  5,  5,  5,  5,  0, -5},
        {-10,  5,  5,  5,  5,  5,  0,-10},
        {-10,  0,  5,  0,  0,  0,  0,-10},
        {-20,-10,-10, -5, -5,-10,-10,-20}
    };
    static const int king_tbl[8][8] = {
        {-30,-40,-40,-50,-50,-40,-40,-30},
        {-30,-40,-40,-50,-50,-40,-40,-30},
        {-30,-40,-40,-50,-50,-40,-40,-30},
        {-30,-40,-40,-50,-50,-40,-40,-30},
        {-20,-30,-30,-40,-40,-30,-30,-20},
        {-10,-20,-20,-20,-20,-20,-20,-10},
        { 20, 20,  0,  0,  0,  0, 20, 20},
        { 20, 30, 10,  0,  0, 10, 30, 20}
    };

    int r = (color == COLOR_WHITE) ? row : (7 - row);
    int cc = col;
    switch (type) {
        case PIECE_PAWN: return pawn_tbl[r][cc];
        case PIECE_KNIGHT: return knight_tbl[r][cc];
        case PIECE_BISHOP: return bishop_tbl[r][cc];
        case PIECE_ROOK: return rook_tbl[r][cc];
        case PIECE_QUEEN: return queen_tbl[r][cc];
        case PIECE_KING: return king_tbl[r][cc];
        default: return 0;
    }
}

static int evaluate_board(const Board *b) {
    int score = 0;
    for (int r = 0; r < 8; r++) {
        for (int c = 0; c < 8; c++) {
            Piece p = board_get(b, r, c);
            if (piece_is_empty(p)) continue;
            int val = piece_value(p.type) + piece_square_bonus(p.type, p.color, r, c);
            if (p.color == COLOR_WHITE) score += val;
            else score -= val;
        }
    }
    /* small mobility bonus */
    MoveList wm, bm;
    moves_generate_legal(b, COLOR_WHITE, &wm);
    moves_generate_legal(b, COLOR_BLACK, &bm);
    score += (wm.count - bm.count) * 2;
    return score;
}

static int move_order_score(const Board *b, Move m) {
    int score = 0;
    if (m.is_en_passant) score += 1000;
    Piece target = board_get(b, m.to_row, m.to_col);
    Piece moving = board_get(b, m.from_row, m.from_col);
    if (!piece_is_empty(target)) {
        score += 10 * piece_value(target.type) - piece_value(moving.type) / 10;
    }
    if (m.promotion != PIECE_NONE) score += piece_value(m.promotion);
    return score;
}

static void sort_moves(const Board *b, MoveList *list) {
    /* simple insertion sort by descending score */
    for (int i = 1; i < list->count; i++) {
        Move key = list->items[i];
        int keyScore = move_order_score(b, key);
        int j = i - 1;
        while (j >= 0 && move_order_score(b, list->items[j]) < keyScore) {
            list->items[j + 1] = list->items[j];
            j--;
        }
        list->items[j + 1] = key;
    }
}

static int minimax(Board *b, int depth, int alpha, int beta, bool maximizing) {
    Color side = b->side_to_move;
    MoveList legal;
    moves_generate_legal(b, side, &legal);

    if (legal.count == 0) {
        if (moves_is_in_check(b, side)) {
            /* checkmate: bad for side to move */
            if (side == COLOR_WHITE) return -100000 + (10 - depth);
            else return 100000 - (10 - depth);
        }
        return 0; /* stalemate */
    }

    /* Draw by 50 moves (approximate in search) */
    if (b->halfmove_clock >= 100) return 0;

    if (depth == 0) {
        return evaluate_board(b);
    }

    sort_moves(b, &legal);

    if (maximizing) {
        int best = INT_MIN / 2;
        for (int i = 0; i < legal.count; i++) {
            Board tmp; board_copy(&tmp, b);
            Piece cap; move_make(&tmp, legal.items[i], &cap);
            int score = minimax(&tmp, depth - 1, alpha, beta, false);
            if (score > best) best = score;
            if (score > alpha) alpha = score;
            if (beta <= alpha) break;
        }
        return best;
    } else {
        int best = INT_MAX / 2;
        for (int i = 0; i < legal.count; i++) {
            Board tmp; board_copy(&tmp, b);
            Piece cap; move_make(&tmp, legal.items[i], &cap);
            int score = minimax(&tmp, depth - 1, alpha, beta, true);
            if (score < best) best = score;
            if (score < beta) beta = score;
            if (beta <= alpha) break;
        }
        return best;
    }
}

static int depth_for_difficulty(Difficulty d) {
    switch (d) {
        case DIFF_EASY: return 1;
        case DIFF_MEDIUM: return 2;
        case DIFF_HARD: return 4;
        default: return 2;
    }
}

bool ai_choose_move(Game *g, Move *out_move) {
    if (!out_move) return false;
    MoveList legal;
    moves_generate_legal(&g->board, g->board.side_to_move, &legal);
    if (legal.count == 0) return false;

    int depth = depth_for_difficulty(g->difficulty);
    bool maximizing = (g->board.side_to_move == COLOR_WHITE);
    sort_moves(&g->board, &legal);

    int best_score = maximizing ? (INT_MIN / 2) : (INT_MAX / 2);
    Move best_moves[256];
    int best_count = 0;

    for (int i = 0; i < legal.count; i++) {
        Board tmp; board_copy(&tmp, &g->board);
        Piece cap; move_make(&tmp, legal.items[i], &cap);
        int score = minimax(&tmp, depth - 1, INT_MIN / 2, INT_MAX / 2, !maximizing);

        if ((maximizing && score > best_score) || (!maximizing && score < best_score)) {
            best_score = score;
            best_count = 0;
            best_moves[best_count++] = legal.items[i];
        } else if (score == best_score) {
            if (best_count < 256) best_moves[best_count++] = legal.items[i];
        }
    }

    if (best_count == 0) {
        *out_move = legal.items[0];
        return true;
    }

    /* Controlled tie-break: pick first for deterministic behavior on medium/hard,
       small variety on easy by alternating based on move count. */
    int pick = 0;
    if (g->difficulty == DIFF_EASY && best_count > 1) {
        /* simple deterministic variety: use board halfmove/fullmove as seed-ish */
        pick = (g->board.fullmove_number + g->board.halfmove_clock) % best_count;
    }
    *out_move = best_moves[pick];
    return true;
}
