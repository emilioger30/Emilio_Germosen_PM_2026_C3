#ifndef HISTORY_H
#define HISTORY_H

#include "board.h"
#include "moves.h"
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

typedef struct {
    Move move;
    Piece captured_piece;
    bool prev_castle_w_k;
    bool prev_castle_w_q;
    bool prev_castle_b_k;
    bool prev_castle_b_q;
    int prev_en_passant_col;
    int prev_en_passant_row;
    int prev_halfmove_clock;
    char san[16];
    uint64_t position_hash; /* hash after move */
} HistoryEntry;

typedef struct {
    HistoryEntry entries[512];
    int count;
    uint64_t hashes[1024];
    int hash_count;
    bool zobrist_ready;
    uint64_t zobrist_piece[8][2][64]; /* piece type 0-6, color 0-1 (white=0,black=1), square 0-63 */
    uint64_t zobrist_side;
    uint64_t zobrist_castle[4]; /* wk,wq,bk,bq */
    uint64_t zobrist_ep_file[8];
} History;

void history_init(History *h);
void history_clear(History *h);
void history_push(History *h, const HistoryEntry *e);
bool history_pop(History *h, HistoryEntry *out);

uint64_t history_hash_position(History *h, const Board *b);
void history_record_position(History *h, const Board *b);
int history_repetition_count(const History *h, uint64_t hash);
void history_remove_last_hash(History *h);

/* Format moves for display: returns number of lines written */
int history_format(const History *h, char lines[][48], int max_lines);

#endif /* HISTORY_H */
