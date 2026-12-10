#include <stdio.h>
#include <string.h>
#include <assert.h>

#include "board.h"
#include "pieces.h"
#include "moves.h"
#include "history.h"
#include "game.h"
#include "ai.h"

static int g_tests_run = 0;
static int g_tests_passed = 0;

#define TEST(name) static void name(void)
#define RUN_TEST(name) do { \
    printf("  - %s... ", #name); \
    name(); \
    g_tests_run++; \
    g_tests_passed++; \
    printf("OK\n"); \
} while(0)

#define ASSERT_TRUE(cond) do { \
    if (!(cond)) { \
        fprintf(stderr, "\n[FAIL] %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        assert(cond); \
    } \
} while(0)

#define ASSERT_EQ_INT(a,b) do { \
    int _a=(a), _b=(b); \
    if (_a != _b) { \
        fprintf(stderr, "\n[FAIL] %s:%d: %s == %d, esperado %d\n", __FILE__, __LINE__, #a, _a, _b); \
        assert(_a == _b); \
    } \
} while(0)

static Move make_move_simple(int fr,int fc,int tr,int tc, PieceType promo) {
    Move m; memset(&m,0,sizeof(m));
    m.from_row=fr; m.from_col=fc; m.to_row=tr; m.to_col=tc; m.promotion=promo;
    return m;
}

static bool can_find_move(const MoveList *list, int fr,int fc,int tr,int tc, PieceType promo) {
    for (int i=0;i<list->count;i++) {
        Move m=list->items[i];
        if (m.from_row==fr && m.from_col==fc && m.to_row==tr && m.to_col==tc && m.promotion==promo) return true;
    }
    return false;
}


TEST(test_startpos_piece_count_and_turn) {
    Board b; board_init_startpos(&b);
    int white=0, black=0;
    for(int r=0;r<8;r++) for(int c=0;c<8;c++){
        Piece p=board_get(&b,r,c);
        if (!piece_is_empty(p)) {
            if (p.color==COLOR_WHITE) white++; else black++;
        }
    }
    ASSERT_EQ_INT(white,16);
    ASSERT_EQ_INT(black,16);
    ASSERT_TRUE(b.side_to_move==COLOR_WHITE);
    ASSERT_TRUE(b.castle_w_k && b.castle_w_q && b.castle_b_k && b.castle_b_q);
}

TEST(test_initial_legal_moves_count) {
    Board b; board_init_startpos(&b);
    MoveList list; moves_generate_legal(&b, COLOR_WHITE, &list);
    ASSERT_EQ_INT(list.count, 20);
}

TEST(test_pawn_moves_and_double_push) {
    Board b; board_init_startpos(&b);
    MoveList list; moves_generate_legal(&b, COLOR_WHITE, &list);
    /* e2-e3 and e2-e4 */
    ASSERT_TRUE(can_find_move(&list,6,4,5,4,PIECE_NONE));
    ASSERT_TRUE(can_find_move(&list,6,4,4,4,PIECE_NONE));
    /* e2-e5 illegal */
    ASSERT_TRUE(!can_find_move(&list,6,4,3,4,PIECE_NONE));
}

TEST(test_knight_moves_initial) {
    Board b; board_init_startpos(&b);
    MoveList list; moves_generate_legal(&b, COLOR_WHITE, &list);
    /* Nb1-a3, Nb1-c3 */
    ASSERT_TRUE(can_find_move(&list,7,1,5,0,PIECE_NONE));
    ASSERT_TRUE(can_find_move(&list,7,1,5,2,PIECE_NONE));
}

TEST(test_illegal_move_blocked_by_own_piece) {
    Board b; board_init_startpos(&b);
    /* bishop cannot move at start */
    MoveList list; moves_generate_legal(&b, COLOR_WHITE, &list);
    ASSERT_TRUE(!can_find_move(&list,7,2,5,4,PIECE_NONE));
}

TEST(test_king_cannot_move_into_check) {
    Board b; board_init_empty(&b);
    b.side_to_move = COLOR_WHITE;
    board_set(&b,7,4,piece_make(PIECE_KING,COLOR_WHITE)); /* e1 */
    board_set(&b,0,0,piece_make(PIECE_KING,COLOR_BLACK)); /* a8 */
    board_set(&b,0,4,piece_make(PIECE_ROOK,COLOR_BLACK)); /* e8 attacks e-file */
    /* white king cannot go to e2 (6,4) because rook attacks file e */
    MoveList list; moves_generate_legal(&b, COLOR_WHITE, &list);
    ASSERT_TRUE(!can_find_move(&list,7,4,6,4,PIECE_NONE));
}

TEST(test_check_detection) {
    Board b; board_init_empty(&b);
    b.side_to_move = COLOR_WHITE;
    board_set(&b,7,4,piece_make(PIECE_KING,COLOR_WHITE));
    board_set(&b,0,4,piece_make(PIECE_KING,COLOR_BLACK));
    board_set(&b,1,4,piece_make(PIECE_ROOK,COLOR_BLACK));
    ASSERT_TRUE(moves_is_in_check(&b, COLOR_WHITE));
    ASSERT_TRUE(!moves_is_in_check(&b, COLOR_BLACK));
}

TEST(test_checkmate_fools_mate) {
    /* Fool's mate position */
    Game g; game_new(&g, MODE_PVP, DIFF_MEDIUM, COLOR_WHITE);
    ASSERT_TRUE(game_apply_move(&g, make_move_simple(6,5,5,5,PIECE_NONE))); /* f3 */
    ASSERT_TRUE(game_apply_move(&g, make_move_simple(1,4,3,4,PIECE_NONE))); /* e5 */
    ASSERT_TRUE(game_apply_move(&g, make_move_simple(6,6,4,6,PIECE_NONE))); /* g4 */
    ASSERT_TRUE(game_apply_move(&g, make_move_simple(0,3,4,7,PIECE_NONE))); /* Qh4# */
    ASSERT_TRUE(g.status == GAME_CHECKMATE_BLACK_WINS);
}

TEST(test_scholars_mate_pattern_legal) {
    /* not full mate but checkmate detection with a known mate */
    Board b; board_init_empty(&b);
    b.side_to_move = COLOR_WHITE;
    /* Simple back rank mate */
    board_set(&b,7,4,piece_make(PIECE_KING,COLOR_WHITE));
    board_set(&b,6,4,piece_make(PIECE_PAWN,COLOR_WHITE));
    board_set(&b,6,3,piece_make(PIECE_PAWN,COLOR_WHITE));
    board_set(&b,6,5,piece_make(PIECE_PAWN,COLOR_WHITE));
    board_set(&b,0,4,piece_make(PIECE_KING,COLOR_BLACK));
    board_set(&b,7,0,piece_make(PIECE_ROOK,COLOR_BLACK)); /* Ra1# */
    ASSERT_TRUE(moves_is_in_check(&b, COLOR_WHITE));
    MoveList legal; moves_generate_legal(&b, COLOR_WHITE, &legal);
    ASSERT_EQ_INT(legal.count, 0);
}

TEST(test_stalemate) {
    Board b; board_init_empty(&b);
    b.side_to_move = COLOR_BLACK;
    board_set(&b,0,0,piece_make(PIECE_KING,COLOR_BLACK)); /* a8 */
    board_set(&b,2,1,piece_make(PIECE_QUEEN,COLOR_WHITE));
    board_set(&b,1,2,piece_make(PIECE_KING,COLOR_WHITE));
    ASSERT_TRUE(!moves_is_in_check(&b, COLOR_BLACK));
    MoveList legal; moves_generate_legal(&b, COLOR_BLACK, &legal);
    ASSERT_EQ_INT(legal.count, 0);
}

TEST(test_castling_kingside_allowed) {
    Game g; game_new(&g, MODE_PVP, DIFF_MEDIUM, COLOR_WHITE);
    /* clear path for white king side: e2-e4, g1-f3, f1-c4 */
    ASSERT_TRUE(game_apply_move(&g, make_move_simple(6,4,4,4,PIECE_NONE))); /* e4 */
    ASSERT_TRUE(game_apply_move(&g, make_move_simple(1,0,2,0,PIECE_NONE))); /* a6 black dummy */
    ASSERT_TRUE(game_apply_move(&g, make_move_simple(7,6,5,5,PIECE_NONE))); /* Nf3 */
    ASSERT_TRUE(game_apply_move(&g, make_move_simple(1,1,2,1,PIECE_NONE))); /* b6 */
    ASSERT_TRUE(game_apply_move(&g, make_move_simple(7,5,4,2,PIECE_NONE))); /* Bc4 */
    ASSERT_TRUE(game_apply_move(&g, make_move_simple(1,2,2,2,PIECE_NONE))); /* c6 */
    /* castle */
    Move castle = make_move_simple(7,4,7,6,PIECE_NONE);
    ASSERT_TRUE(game_apply_move(&g, castle));
    Piece k = board_get(&g.board,7,6);
    Piece r = board_get(&g.board,7,5);
    ASSERT_TRUE(k.type==PIECE_KING && k.color==COLOR_WHITE);
    ASSERT_TRUE(r.type==PIECE_ROOK && r.color==COLOR_WHITE);
}

TEST(test_castling_blocked_by_check) {
    Board b; board_init_empty(&b);
    b.side_to_move = COLOR_WHITE;
    b.castle_w_k = true;
    board_set(&b,7,4,piece_make(PIECE_KING,COLOR_WHITE));
    board_set(&b,7,7,piece_make(PIECE_ROOK,COLOR_WHITE));
    board_set(&b,0,4,piece_make(PIECE_KING,COLOR_BLACK));
    board_set(&b,0,5,piece_make(PIECE_ROOK,COLOR_BLACK)); /* attacks e1 */
    MoveList list; moves_generate_legal(&b, COLOR_WHITE, &list);
    ASSERT_TRUE(!can_find_move(&list,7,4,7,6,PIECE_NONE));
}

TEST(test_en_passant) {
    Game g; game_new(&g, MODE_PVP, DIFF_MEDIUM, COLOR_WHITE);
    /* 1. e4 a6 2. e5 d5 3. exd6 ep */
    ASSERT_TRUE(game_apply_move(&g, make_move_simple(6,4,4,4,PIECE_NONE))); /* e4 */
    ASSERT_TRUE(game_apply_move(&g, make_move_simple(1,0,2,0,PIECE_NONE))); /* a6 */
    ASSERT_TRUE(game_apply_move(&g, make_move_simple(4,4,3,4,PIECE_NONE))); /* e5 */
    ASSERT_TRUE(game_apply_move(&g, make_move_simple(1,3,3,3,PIECE_NONE))); /* d5 */
    /* en passant exd6 */
    Move ep = make_move_simple(3,4,2,3,PIECE_NONE);
    ASSERT_TRUE(game_apply_move(&g, ep));
    /* pawn on d5 should be gone, white pawn on d6 */
    ASSERT_TRUE(piece_is_empty(board_get(&g.board,3,3)));
    Piece p = board_get(&g.board,2,3);
    ASSERT_TRUE(p.type==PIECE_PAWN && p.color==COLOR_WHITE);
}

TEST(test_promotion) {
    Board b; board_init_empty(&b);
    b.side_to_move = COLOR_WHITE;
    board_set(&b,7,4,piece_make(PIECE_KING,COLOR_WHITE));
    board_set(&b,0,4,piece_make(PIECE_KING,COLOR_BLACK));
    board_set(&b,1,0,piece_make(PIECE_PAWN,COLOR_WHITE)); /* a7 */
    MoveList list; moves_generate_legal(&b, COLOR_WHITE, &list);
    ASSERT_TRUE(can_find_move(&list,1,0,0,0,PIECE_QUEEN));
    ASSERT_TRUE(can_find_move(&list,1,0,0,0,PIECE_ROOK));
    ASSERT_TRUE(can_find_move(&list,1,0,0,0,PIECE_BISHOP));
    ASSERT_TRUE(can_find_move(&list,1,0,0,0,PIECE_KNIGHT));

    Game g; game_new(&g, MODE_PVP, DIFF_MEDIUM, COLOR_WHITE);
    /* set custom position */
    g.board = b;
    /* clear history hashes and record */
    history_clear(&g.history);
    history_record_position(&g.history, &g.board);
    ASSERT_TRUE(game_apply_move(&g, make_move_simple(1,0,0,0,PIECE_QUEEN)));
    Piece promoted = board_get(&g.board,0,0);
    ASSERT_TRUE(promoted.type==PIECE_QUEEN && promoted.color==COLOR_WHITE);
}

TEST(test_undo_restores_state) {
    Game g; game_new(&g, MODE_PVP, DIFF_MEDIUM, COLOR_WHITE);
    Board before; board_copy(&before, &g.board);
    ASSERT_TRUE(game_apply_move(&g, make_move_simple(6,4,4,4,PIECE_NONE))); /* e4 */
    ASSERT_TRUE(game_apply_move(&g, make_move_simple(1,4,3,4,PIECE_NONE))); /* e5 */
    ASSERT_TRUE(game_undo_ply(&g));
    ASSERT_TRUE(game_undo_ply(&g));
    /* compare key fields */
    ASSERT_TRUE(g.board.side_to_move == before.side_to_move);
    ASSERT_EQ_INT(g.board.en_passant_col, before.en_passant_col);
    ASSERT_EQ_INT(g.board.halfmove_clock, before.halfmove_clock);
    for(int r=0;r<8;r++) for(int c=0;c<8;c++){
        Piece a=board_get(&g.board,r,c);
        Piece b2=board_get(&before,r,c);
        ASSERT_TRUE(a.type==b2.type && a.color==b2.color);
    }
}

TEST(test_fifty_move_rule_counter) {
    Board b; board_init_empty(&b);
    b.side_to_move = COLOR_WHITE;
    b.halfmove_clock = 99;
    board_set(&b,7,4,piece_make(PIECE_KING,COLOR_WHITE));
    board_set(&b,0,4,piece_make(PIECE_KING,COLOR_BLACK));
    board_set(&b,6,0,piece_make(PIECE_ROOK,COLOR_WHITE));
    Game g; game_new(&g, MODE_PVP, DIFF_MEDIUM, COLOR_WHITE);
    g.board = b;
    history_clear(&g.history);
    history_record_position(&g.history, &g.board);
    /* a quiet king move by white makes it 100 */
    ASSERT_TRUE(game_apply_move(&g, make_move_simple(7,4,7,3,PIECE_NONE)));
    ASSERT_TRUE(g.status == GAME_DRAW_FIFTY);
}

TEST(test_insufficient_material_kk) {
    Board b; board_init_empty(&b);
    board_set(&b,7,4,piece_make(PIECE_KING,COLOR_WHITE));
    board_set(&b,0,4,piece_make(PIECE_KING,COLOR_BLACK));
    ASSERT_TRUE(game_is_insufficient_material(&b));
}

TEST(test_insufficient_material_kbk) {
    Board b; board_init_empty(&b);
    board_set(&b,7,4,piece_make(PIECE_KING,COLOR_WHITE));
    board_set(&b,0,4,piece_make(PIECE_KING,COLOR_BLACK));
    board_set(&b,7,2,piece_make(PIECE_BISHOP,COLOR_WHITE));
    ASSERT_TRUE(game_is_insufficient_material(&b));
}

TEST(test_triple_repetition) {
    Game g; game_new(&g, MODE_PVP, DIFF_MEDIUM, COLOR_WHITE);
    /* knights dance: Nf3 Nf6 Ng1 Ng8 Nf3 Nf6 Ng1 Ng8 -> position repeats */
    ASSERT_TRUE(game_apply_move(&g, make_move_simple(7,6,5,5,PIECE_NONE))); /* Nf3 */
    ASSERT_TRUE(game_apply_move(&g, make_move_simple(0,6,2,5,PIECE_NONE))); /* Nf6 */
    ASSERT_TRUE(game_apply_move(&g, make_move_simple(5,5,7,6,PIECE_NONE))); /* Ng1 */
    ASSERT_TRUE(game_apply_move(&g, make_move_simple(2,5,0,6,PIECE_NONE))); /* Ng8 */
    ASSERT_TRUE(game_apply_move(&g, make_move_simple(7,6,5,5,PIECE_NONE))); /* Nf3 */
    ASSERT_TRUE(game_apply_move(&g, make_move_simple(0,6,2,5,PIECE_NONE))); /* Nf6 */
    ASSERT_TRUE(game_apply_move(&g, make_move_simple(5,5,7,6,PIECE_NONE))); /* Ng1 */
    ASSERT_TRUE(game_apply_move(&g, make_move_simple(2,5,0,6,PIECE_NONE))); /* Ng8 -> 3rd time */
    ASSERT_TRUE(g.status == GAME_DRAW_REPETITION);
}

TEST(test_ai_returns_legal_move) {
    Game g; game_new(&g, MODE_PVC, DIFF_EASY, COLOR_WHITE);
    /* make white move first so it's black's turn? No, white starts. Set AI as white. */
    g.human_color = COLOR_BLACK;
    Move m;
    ASSERT_TRUE(ai_choose_move(&g, &m));
    MoveList legal; moves_generate_legal(&g.board, g.board.side_to_move, &legal);
    bool found=false;
    for(int i=0;i<legal.count;i++) if (move_equals(legal.items[i], m)) { found=true; break; }
    ASSERT_TRUE(found);
}

int main(void) {
    printf("=== Pruebas de logica de ajedrez ===\n");

    RUN_TEST(test_startpos_piece_count_and_turn);
    RUN_TEST(test_initial_legal_moves_count);
    RUN_TEST(test_pawn_moves_and_double_push);
    RUN_TEST(test_knight_moves_initial);
    RUN_TEST(test_illegal_move_blocked_by_own_piece);
    RUN_TEST(test_king_cannot_move_into_check);
    RUN_TEST(test_check_detection);
    RUN_TEST(test_checkmate_fools_mate);
    RUN_TEST(test_scholars_mate_pattern_legal);
    RUN_TEST(test_stalemate);
    RUN_TEST(test_castling_kingside_allowed);
    RUN_TEST(test_castling_blocked_by_check);
    RUN_TEST(test_en_passant);
    RUN_TEST(test_promotion);
    RUN_TEST(test_undo_restores_state);
    RUN_TEST(test_fifty_move_rule_counter);
    RUN_TEST(test_insufficient_material_kk);
    RUN_TEST(test_insufficient_material_kbk);
    RUN_TEST(test_triple_repetition);
    RUN_TEST(test_ai_returns_legal_move);

    printf("\nResultado: %d/%d pruebas pasaron.\n", g_tests_passed, g_tests_run);
    if (g_tests_passed == g_tests_run) {
        printf("TODAS LAS PRUEBAS PASARON.\n");
        return 0;
    }
    printf("HAY PRUEBAS FALLIDAS.\n");
    return 1;
}



