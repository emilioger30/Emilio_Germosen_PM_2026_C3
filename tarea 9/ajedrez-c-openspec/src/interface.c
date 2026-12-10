#include "interface.h"
#include "ai.h"
#include <curses.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>

/* Color pairs */
enum {
    CP_DEFAULT = 1,
    CP_LIGHT_SQ,
    CP_DARK_SQ,
    CP_LIGHT_SEL,
    CP_DARK_SEL,
    CP_LIGHT_MOVE,
    CP_DARK_MOVE,
    CP_LIGHT_CAPTURE,
    CP_DARK_CAPTURE,
    CP_WHITE_PIECE,
    CP_BLACK_PIECE,
    CP_WHITE_PIECE_LIGHT,
    CP_WHITE_PIECE_DARK,
    CP_BLACK_PIECE_LIGHT,
    CP_BLACK_PIECE_DARK,
    CP_WHITE_PIECE_SEL,
    CP_BLACK_PIECE_SEL,
    CP_WHITE_PIECE_MOVE,
    CP_BLACK_PIECE_MOVE,
    CP_WHITE_PIECE_CAPTURE,
    CP_BLACK_PIECE_CAPTURE,
    CP_TITLE,
    CP_STATUS,
    CP_HINT
};

static int g_colors_ready = 0;

static void init_colors_safe(void) {
    if (!has_colors()) {
        g_colors_ready = 0;
        return;
    }
    start_color();
#ifdef PDCURSES
    use_default_colors();
#endif
    /* Square backgrounds */
    init_pair(CP_LIGHT_SQ, COLOR_BLACK, COLOR_WHITE);
    init_pair(CP_DARK_SQ, COLOR_WHITE, COLOR_BLUE);

    init_pair(CP_LIGHT_SEL, COLOR_BLACK, COLOR_YELLOW);
    init_pair(CP_DARK_SEL, COLOR_BLACK, COLOR_YELLOW);

    init_pair(CP_LIGHT_MOVE, COLOR_BLACK, COLOR_GREEN);
    init_pair(CP_DARK_MOVE, COLOR_BLACK, COLOR_GREEN);

    init_pair(CP_LIGHT_CAPTURE, COLOR_WHITE, COLOR_RED);
    init_pair(CP_DARK_CAPTURE, COLOR_WHITE, COLOR_RED);

    /* Piece on square combinations */
    init_pair(CP_WHITE_PIECE_LIGHT, COLOR_RED, COLOR_WHITE);
    init_pair(CP_WHITE_PIECE_DARK, COLOR_RED, COLOR_BLUE);
    init_pair(CP_BLACK_PIECE_LIGHT, COLOR_BLACK, COLOR_WHITE);
    init_pair(CP_BLACK_PIECE_DARK, COLOR_CYAN, COLOR_BLUE);

    init_pair(CP_WHITE_PIECE_SEL, COLOR_RED, COLOR_YELLOW);
    init_pair(CP_BLACK_PIECE_SEL, COLOR_BLACK, COLOR_YELLOW);

    init_pair(CP_WHITE_PIECE_MOVE, COLOR_RED, COLOR_GREEN);
    init_pair(CP_BLACK_PIECE_MOVE, COLOR_BLACK, COLOR_GREEN);

    init_pair(CP_WHITE_PIECE_CAPTURE, COLOR_YELLOW, COLOR_RED);
    init_pair(CP_BLACK_PIECE_CAPTURE, COLOR_CYAN, COLOR_RED);

    init_pair(CP_TITLE, COLOR_CYAN, COLOR_BLACK);
    init_pair(CP_STATUS, COLOR_YELLOW, COLOR_BLACK);
    init_pair(CP_HINT, COLOR_GREEN, COLOR_BLACK);
    init_pair(CP_DEFAULT, COLOR_WHITE, COLOR_BLACK);

    g_colors_ready = 1;
}

int ui_init(void) {
    initscr();
    cbreak();
    noecho();
    keypad(stdscr, TRUE);
    curs_set(0);
    init_colors_safe();
    return 0;
}

void ui_shutdown(void) {
    endwin();
}

static void safe_attron(int pair) {
    if (g_colors_ready) attron(COLOR_PAIR(pair));
}
static void safe_attroff(int pair) {
    if (g_colors_ready) attroff(COLOR_PAIR(pair));
}

static bool is_light_square(int row, int col) {
    return ((row + col) % 2) == 0;
}

static int square_color_pair(int row, int col, bool selected, bool is_move, bool is_capture) {
    bool light = is_light_square(row, col);
    if (selected) return light ? CP_LIGHT_SEL : CP_DARK_SEL;
    if (is_capture) return light ? CP_LIGHT_CAPTURE : CP_DARK_CAPTURE;
    if (is_move) return light ? CP_LIGHT_MOVE : CP_DARK_MOVE;
    return light ? CP_LIGHT_SQ : CP_DARK_SQ;
}

static int piece_color_pair(Piece p, int row, int col, bool selected, bool is_move, bool is_capture) {
    bool light = is_light_square(row, col);
    if (p.color == COLOR_WHITE) {
        if (selected) return CP_WHITE_PIECE_SEL;
        if (is_capture) return CP_WHITE_PIECE_CAPTURE;
        if (is_move) return CP_WHITE_PIECE_MOVE;
        return light ? CP_WHITE_PIECE_LIGHT : CP_WHITE_PIECE_DARK;
    } else {
        if (selected) return CP_BLACK_PIECE_SEL;
        if (is_capture) return CP_BLACK_PIECE_CAPTURE;
        if (is_move) return CP_BLACK_PIECE_MOVE;
        return light ? CP_BLACK_PIECE_LIGHT : CP_BLACK_PIECE_DARK;
    }
}

static char piece_display_char(Piece p) {
    char c = piece_letter(p.type);
    if (p.color == COLOR_BLACK) {
        /* lowercase for black for extra distinction */
        if (c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a');
    }
    return c;
}

static bool move_list_contains(const MoveList *list, int row, int col, bool *out_capture) {
    for (int i = 0; i < list->count; i++) {
        if (list->items[i].to_row == row && list->items[i].to_col == col) {
            if (out_capture) *out_capture = (list->items[i].captured != PIECE_NONE || list->items[i].is_en_passant);
            return true;
        }
    }
    return false;
}

static void draw_box(int y, int x, int h, int w) {
    /* simple box */
    mvaddch(y, x, '+');
    mvaddch(y, x + w - 1, '+');
    mvaddch(y + h - 1, x, '+');
    mvaddch(y + h - 1, x + w - 1, '+');
    for (int i = 1; i < w - 1; i++) {
        mvaddch(y, x + i, '-');
        mvaddch(y + h - 1, x + i, '-');
    }
    for (int j = 1; j < h - 1; j++) {
        mvaddch(y + j, x, '|');
        mvaddch(y + j, x + w - 1, '|');
    }
}

static void draw_board(const Game *g, int top, int left, int cur_row, int cur_col,
                       bool has_sel, int sel_row, int sel_col, const MoveList *legal_moves) {
    /* Column labels */
    mvprintw(top, left + 4, "  a   b   c   d   e   f   g   h");

    for (int r = 0; r < 8; r++) {
        int rank = 8 - r;
        int y = top + 1 + r * 2;
        mvprintw(y, left, "%d ", rank);
        mvprintw(y + 1, left, "  ");

        for (int c = 0; c < 8; c++) {
            int x = left + 2 + c * 4;
            bool selected = has_sel && sel_row == r && sel_col == c;
            bool is_cursor = (cur_row == r && cur_col == c);
            bool is_cap = false;
            bool is_move = (!selected && has_sel && move_list_contains(legal_moves, r, c, &is_cap));
            if (!is_move) is_cap = false;

            Piece p = board_get(&g->board, r, c);
            int sq_pair = square_color_pair(r, c, selected, is_move, is_cap);
            int pair = piece_is_empty(p) ? sq_pair : piece_color_pair(p, r, c, selected, is_move, is_cap);

            safe_attron(pair);
            /* top half of cell */
            mvaddch(y, x, ' ');
            mvaddch(y, x + 1, ' ');
            mvaddch(y, x + 2, ' ');
            mvaddch(y, x + 3, ' ');

            /* middle: show piece or dot for move */
            char disp = ' ';
            if (!piece_is_empty(p)) disp = piece_display_char(p);
            else if (is_move) disp = '.';

            mvaddch(y + 1, x, ' ');
            if (is_cursor) mvaddch(y + 1, x + 1, '[');
            else mvaddch(y + 1, x + 1, ' ');

            /* bold for white pieces */
            if (!piece_is_empty(p) && p.color == COLOR_WHITE) attron(A_BOLD);
            mvaddch(y + 1, x + 2, disp);
            if (!piece_is_empty(p) && p.color == COLOR_WHITE) attroff(A_BOLD);

            if (is_cursor) mvaddch(y + 1, x + 3, ']');
            else mvaddch(y + 1, x + 3, ' ');
            safe_attroff(pair);
        }

        safe_attron(CP_DEFAULT);
        mvprintw(y, left + 2 + 8 * 4 + 1, " %d", rank);
        safe_attroff(CP_DEFAULT);
    }

    safe_attron(CP_DEFAULT);
    mvprintw(top + 1 + 8 * 2, left + 4, "  a   b   c   d   e   f   g   h");
    safe_attroff(CP_DEFAULT);
}

static const char *mode_text(GameMode m) {
    return (m == MODE_PVP) ? "Jugador vs Jugador" : "Jugador vs Computadora";
}
static const char *diff_text(Difficulty d) {
    switch (d) {
        case DIFF_EASY: return "Facil";
        case DIFF_MEDIUM: return "Medio";
        case DIFF_HARD: return "Dificil";
        default: return "-";
    }
}
static const char *color_text(Color c) {
    return (c == COLOR_WHITE) ? "Blancas" : "Negras";
}

static void draw_panel(const Game *g, int top, int left) {
    safe_attron(CP_TITLE);
    mvprintw(top, left, "=== AJEDREZ ===");
    safe_attroff(CP_TITLE);

    safe_attron(CP_DEFAULT);
    mvprintw(top + 2, left, "Modo: %s", mode_text(g->mode));
    if (g->mode == MODE_PVC) {
        mvprintw(top + 3, left, "Dificultad: %s", diff_text(g->difficulty));
        mvprintw(top + 4, left, "Tu color: %s", color_text(g->human_color));
    } else {
        mvprintw(top + 3, left, "Dificultad: -");
        mvprintw(top + 4, left, "Turno de ambos jugadores");
    }

    mvprintw(top + 6, left, "Turno: %s", color_text(g->board.side_to_move));
    safe_attron(CP_STATUS);
    mvprintw(top + 7, left, "Estado: %s", game_status_text(g));
    safe_attroff(CP_STATUS);

    mvprintw(top + 9, left, "Controles:");
    mvprintw(top + 10, left, " Flechas: mover cursor");
    mvprintw(top + 11, left, " Enter: seleccionar/mover");
    mvprintw(top + 12, left, " Esc: cancelar seleccion");
    mvprintw(top + 13, left, " U: deshacer   N: nueva");
    mvprintw(top + 14, left, " H: ayuda      M: menu");
    mvprintw(top + 15, left, " Q: salir");

    /* Move history */
    mvprintw(top + 17, left, "Historial:");
    /* show last 10 lines */
    char all_lines[256][48];
    int total = history_format(&g->history, all_lines, 256);
    int start = 0;
    if (total > 10) start = total - 10;
    int shown = 0;
    for (int i = start; i < total && shown < 10; i++) {
        mvprintw(top + 18 + shown, left, "%-24s", all_lines[i]);
        shown++;
    }
    for (int i = shown; i < 10; i++) {
        mvprintw(top + 18 + i, left, "                        ");
    }
    safe_attroff(CP_DEFAULT);
}

static void draw_help(int top, int left) {
    draw_box(top, left, 15, 54);
    safe_attron(CP_TITLE);
    mvprintw(top + 1, left + 2, "Ayuda - Controles");
    safe_attroff(CP_TITLE);
    mvprintw(top + 3, left + 2, "Flechas : mover el cursor por el tablero");
    mvprintw(top + 4, left + 2, "Enter   : seleccionar pieza / confirmar destino");
    mvprintw(top + 5, left + 2, "Esc     : cancelar seleccion actual");
    mvprintw(top + 6, left + 2, "U       : deshacer jugada");
    mvprintw(top + 7, left + 2, "N       : nueva partida");
    mvprintw(top + 8, left + 2, "M       : volver al menu principal");
    mvprintw(top + 9, left + 2, "H       : mostrar/ocultar esta ayuda");
    mvprintw(top + 10, left + 2, "Q      : salir del juego");
    mvprintw(top + 12, left + 2, "Promocion: elige D/T/A/C al coronar");
    mvprintw(top + 13, left + 2, "Pulsa cualquier tecla para cerrar...");
}

static PieceType prompt_promotion(void) {
    int h = 9, w = 40;
    int top = 6, left = 10;
    draw_box(top, left, h, w);
    safe_attron(CP_TITLE);
    mvprintw(top + 1, left + 2, "Promocion de peon");
    safe_attroff(CP_TITLE);
    mvprintw(top + 3, left + 2, "Elige pieza:");
    mvprintw(top + 4, left + 2, "Q - Dama   R - Torre");
    mvprintw(top + 5, left + 2, "B - Alfil  N - Caballo");
    mvprintw(top + 7, left + 2, "(Por defecto: Dama)");
    refresh();
    while (1) {
        int ch = getch();
        switch (ch) {
            case 'q': case 'Q': return PIECE_QUEEN;
            case 'r': case 'R': return PIECE_ROOK;
            case 'b': case 'B': return PIECE_BISHOP;
            case 'n': case 'N': return PIECE_KNIGHT;
            case 27: case '\n': case KEY_ENTER: return PIECE_QUEEN;
            default: break;
        }
    }
}

static int menu_select(const char *title, const char *items[], int count) {
    int sel = 0;
    while (1) {
        erase();
        safe_attron(CP_TITLE);
        mvprintw(2, 4, "%s", title);
        safe_attroff(CP_TITLE);
        mvprintw(3, 4, "Usa flechas y Enter. Esc para salir/cancelar.");
        for (int i = 0; i < count; i++) {
            if (i == sel) {
                safe_attron(A_REVERSE);
                mvprintw(5 + i, 6, "> %s", items[i]);
                safe_attroff(A_REVERSE);
            } else {
                mvprintw(5 + i, 6, "  %s", items[i]);
            }
        }
        refresh();
        int ch = getch();
        if (ch == KEY_UP) { sel--; if (sel < 0) sel = count - 1; }
        else if (ch == KEY_DOWN) { sel++; if (sel >= count) sel = 0; }
        else if (ch == '\n' || ch == KEY_ENTER || ch == 10 || ch == 13) { return sel; }
        else if (ch == 27) { return -1; }
        else if (ch == 'q' || ch == 'Q') { return -1; }
    }
}

static Difficulty prompt_difficulty(void) {
    const char *items[] = {"Facil (profundidad 1)", "Medio (profundidad 2)", "Dificil (profundidad 4)"};
    int sel = menu_select("Selecciona dificultad", items, 3);
    if (sel == 0) return DIFF_EASY;
    if (sel == 2) return DIFF_HARD;
    return DIFF_MEDIUM;
}

static Color prompt_color(void) {
    const char *items[] = {"Blancas (mueves primero)", "Negras (la IA mueve primero)"};
    int sel = menu_select("Selecciona tu color", items, 2);
    if (sel == 1) return COLOR_BLACK;
    return COLOR_WHITE;
}

UiAction ui_run_main_menu(Game *g) {
    const char *items[] = {
        "Jugador vs Jugador",
        "Jugador vs Computadora",
        "Salir"
    };
    while (1) {
        int sel = menu_select("AJEDREZ - Menu Principal", items, 3);
        if (sel == 0) {
            game_new(g, MODE_PVP, DIFF_MEDIUM, COLOR_WHITE);
            return UI_ACTION_NEW_GAME;
        } else if (sel == 1) {
            Difficulty d = prompt_difficulty();
            Color hc = prompt_color();
            game_new(g, MODE_PVC, d, hc);
            return UI_ACTION_NEW_GAME;
        } else {
            return UI_ACTION_QUIT;
        }
    }
}

void ui_show_message(const char *title, const char *msg) {
    erase();
    safe_attron(CP_TITLE);
    mvprintw(4, 4, "%s", title);
    safe_attroff(CP_TITLE);
    mvprintw(6, 4, "%s", msg);
    mvprintw(8, 4, "Pulsa una tecla para continuar...");
    refresh();
    getch();
}

static void draw_game_screen(const Game *g, int cur_row, int cur_col,
                             bool has_sel, int sel_row, int sel_col, const MoveList *legal_moves,
                             bool show_help) {
    erase();
    draw_board(g, 1, 2, cur_row, cur_col, has_sel, sel_row, sel_col, legal_moves);
    draw_panel(g, 2, 44);
    if (show_help) {
        draw_help(6, 8);
    }
    refresh();
}


UiAction ui_run_game(Game *g) {
    int cur_row = (g->human_color == COLOR_WHITE) ? 7 : 0;
    int cur_col = 4; /* start near king file */
    bool has_sel = false;
    int sel_row = -1, sel_col = -1;
    MoveList sel_moves;
    movelist_init(&sel_moves);
    bool show_help = false;

    /* If human is black in PVC, AI moves first */
    while (1) {
        /* AI turn */
        if (!game_is_over(g) && g->mode == MODE_PVC && g->board.side_to_move != g->human_color) {
            draw_game_screen(g, cur_row, cur_col, has_sel, sel_row, sel_col, &sel_moves, show_help);
            mvprintw(20, 44, "La computadora esta pensando...");
            refresh();
            napms(150);
            Move ai_move;
            if (ai_choose_move(g, &ai_move)) {
                game_apply_move(g, ai_move);
            } else {
                /* no move */
            }
            /* after AI move, continue loop to redraw */
            continue;
        }

        draw_game_screen(g, cur_row, cur_col, has_sel, sel_row, sel_col, &sel_moves, show_help);

        if (game_is_over(g)) {
            mvprintw(20, 44, "Partida terminada. N=nueva M=menu Q=salir");
            refresh();
        }

        int ch = getch();
        if (ch == 'q' || ch == 'Q') return UI_ACTION_QUIT;
        if (ch == 'm' || ch == 'M') return UI_ACTION_BACK_TO_MENU;
        if (ch == 'h' || ch == 'H') { show_help = !show_help; continue; }
        if (ch == 'n' || ch == 'N') {
            /* restart same mode */
            game_new(g, g->mode, g->difficulty, g->human_color);
            has_sel = false; movelist_init(&sel_moves);
            cur_row = (g->human_color == COLOR_WHITE) ? 7 : 0;
            cur_col = 4;
            continue;
        }
        if (ch == 'u' || ch == 'U') {
            game_undo(g);
            has_sel = false; movelist_init(&sel_moves);
            continue;
        }

        if (show_help) {
            show_help = false;
            continue;
        }

        if (game_is_over(g)) {
            continue;
        }

        /* If it's not human's turn in PVC, ignore input */
        if (g->mode == MODE_PVC && g->board.side_to_move != g->human_color) {
            continue;
        }

        switch (ch) {
            case KEY_UP:    if (cur_row > 0) cur_row--; break;
            case KEY_DOWN:  if (cur_row < 7) cur_row++; break;
            case KEY_LEFT:  if (cur_col > 0) cur_col--; break;
            case KEY_RIGHT: if (cur_col < 7) cur_col++; break;
            case 27: /* Esc */
                has_sel = false;
                movelist_init(&sel_moves);
                break;
            case '\n':
            case '\r':
            case KEY_ENTER: {
                if (!has_sel) {
                    Piece p = board_get(&g->board, cur_row, cur_col);
                    if (!piece_is_empty(p) && p.color == g->board.side_to_move) {
                        game_legal_moves_from(g, cur_row, cur_col, &sel_moves);
                        if (sel_moves.count > 0) {
                            has_sel = true;
                            sel_row = cur_row;
                            sel_col = cur_col;
                        } else {
                            /* no legal moves */
                            movelist_init(&sel_moves);
                        }
                    }
                } else {
                    /* try to move */
                    if (cur_row == sel_row && cur_col == sel_col) {
                        has_sel = false; movelist_init(&sel_moves); break;
                    }
                    /* see if destination is in legal moves */
                    bool found = false;
                    Move chosen;
                    memset(&chosen, 0, sizeof(chosen));
                    for (int i = 0; i < sel_moves.count; i++) {
                        Move mm = sel_moves.items[i];
                        if (mm.to_row == cur_row && mm.to_col == cur_col) {
                            found = true;
                            chosen = mm;
                            if (mm.promotion != PIECE_NONE) {
                                /* ask promotion */
                                PieceType promo = prompt_promotion();
                                /* find the matching promo move */
                                for (int j = 0; j < sel_moves.count; j++) {
                                    Move pm = sel_moves.items[j];
                                    if (pm.to_row == cur_row && pm.to_col == cur_col && pm.promotion == promo) {
                                        chosen = pm; break;
                                    }
                                }
                            }
                            break;
                        }
                    }
                    if (found) {
                        game_apply_move(g, chosen);
                        has_sel = false;
                        movelist_init(&sel_moves);
                    } else {
                        /* maybe select another own piece */
                        Piece p = board_get(&g->board, cur_row, cur_col);
                        if (!piece_is_empty(p) && p.color == g->board.side_to_move) {
                            game_legal_moves_from(g, cur_row, cur_col, &sel_moves);
                            if (sel_moves.count > 0) {
                                has_sel = true; sel_row = cur_row; sel_col = cur_col;
                            } else {
                                has_sel = false; movelist_init(&sel_moves);
                            }
                        } else {
                            has_sel = false;
                            movelist_init(&sel_moves);
                        }
                    }
                }
                break;
            }
            default:
                break;
        }
    }
}






