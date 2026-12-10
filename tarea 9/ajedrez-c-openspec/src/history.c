#include "history.h"
#include <string.h>
#include <stdio.h>

static uint64_t xorshift64(uint64_t *state) {
    uint64_t x = *state;
    x ^= x << 13;
    x ^= x >> 7;
    x ^= x << 17;
    *state = x;
    return x;
}

static void zobrist_init(History *h) {
    if (h->zobrist_ready) return;
    uint64_t seed = 0xC0FFEE1234ABCDEFULL;
    for (int p = 0; p < 8; p++) {
        for (int c = 0; c < 2; c++) {
            for (int sq = 0; sq < 64; sq++) {
                h->zobrist_piece[p][c][sq] = xorshift64(&seed);
            }
        }
    }
    h->zobrist_side = xorshift64(&seed);
    for (int i = 0; i < 4; i++) h->zobrist_castle[i] = xorshift64(&seed);
    for (int i = 0; i < 8; i++) h->zobrist_ep_file[i] = xorshift64(&seed);
    h->zobrist_ready = true;
}

void history_init(History *h) {
    memset(h, 0, sizeof(*h));
    h->zobrist_ready = false;
    zobrist_init(h);
}

void history_clear(History *h) {
    h->count = 0;
    h->hash_count = 0;
}

void history_push(History *h, const HistoryEntry *e) {
    if (h->count >= 512) return;
    h->entries[h->count++] = *e;
}

bool history_pop(History *h, HistoryEntry *out) {
    if (h->count <= 0) return false;
    h->count--;
    if (out) *out = h->entries[h->count];
    return true;
}

static int color_index(Color c) {
    return (c == COLOR_WHITE) ? 0 : 1;
}

uint64_t history_hash_position(History *h, const Board *b) {
    zobrist_init(h);
    uint64_t hash = 0;
    for (int r = 0; r < 8; r++) {
        for (int c = 0; c < 8; c++) {
            Piece p = board_get(b, r, c);
            if (piece_is_empty(p)) continue;
            int sq = r * 8 + c;
            int ci = color_index(p.color);
            int pt = (int)p.type;
            if (pt < 0 || pt > 7) continue;
            hash ^= h->zobrist_piece[pt][ci][sq];
        }
    }
    if (b->side_to_move == COLOR_BLACK) hash ^= h->zobrist_side;
    if (b->castle_w_k) hash ^= h->zobrist_castle[0];
    if (b->castle_w_q) hash ^= h->zobrist_castle[1];
    if (b->castle_b_k) hash ^= h->zobrist_castle[2];
    if (b->castle_b_q) hash ^= h->zobrist_castle[3];
    if (b->en_passant_col >= 0 && b->en_passant_col < 8) {
        /* only include ep file when an en-passant capture is actually possible */
        /* But for simplicity and correctness we include file; spec says position includes en passant */
        hash ^= h->zobrist_ep_file[b->en_passant_col];
    }
    return hash;
}

void history_record_position(History *h, const Board *b) {
    if (h->hash_count >= 1024) return;
    h->hashes[h->hash_count++] = history_hash_position(h, b);
}

int history_repetition_count(const History *h, uint64_t hash) {
    int count = 0;
    for (int i = 0; i < h->hash_count; i++) {
        if (h->hashes[i] == hash) count++;
    }
    return count;
}

void history_remove_last_hash(History *h) {
    if (h->hash_count > 0) h->hash_count--;
}

int history_format(const History *h, char lines[][48], int max_lines) {
    if (max_lines <= 0) return 0;
    int line = 0;
    for (int i = 0; i < h->count && line < max_lines; i += 2) {
        int move_no = (i / 2) + 1;
        const char *white = h->entries[i].san;
        const char *black = (i + 1 < h->count) ? h->entries[i + 1].san : "";
        if (i + 1 < h->count) {
            snprintf(lines[line], 48, "%2d. %-7s %-7s", move_no, white, black);
        } else {
            snprintf(lines[line], 48, "%2d. %-7s", move_no, white);
        }
        line++;
    }
    return line;
}
