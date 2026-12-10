/*
 * ============================================================================
 *  PING PONG - PDCurses
 * ============================================================================
 *  Juego completo de ping pong para dos jugadores (o contra la IA).
 *
 *  Compilador : GCC (MinGW) / Code::Blocks
 *  Biblioteca : PDCurses (puerto wincon)
 *  Plataforma : Windows 10/11
 *  Lenguaje   : C (C11)
 *
 *  Controles:
 *      Jugador 1 : W / S
 *      Jugador 2 : O / L
 *      P         : Pausa
 *      ESC       : Pausa (desde el juego) / Salir (desde el menu)
 *      R         : Reiniciar (desde la pausa)
 *      M         : Menu principal (desde la pausa)
 * ============================================================================
 */

#define _CRT_SECURE_NO_WARNINGS
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX

#include <curses.h>

#undef MOUSE_MOVED
#include <windows.h>

#include <direct.h>
#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* ------------------------------------------------------------------------- */
/* Constantes                                                                */
/* ------------------------------------------------------------------------- */

#define GAME_MIN_COLS       80
#define GAME_MIN_ROWS       24
#define UI_MAX_WIDTH        104

#define HEADER_HEIGHT       5
#define FOOTER_HEIGHT       4

#define WIN_SCORE           10
#define PHYSICS_STEP        (1.0 / 240.0)
#define FRAME_TIME          (1.0 / 60.0)
#define MAX_FRAME_TIME      0.10

#define VFIELD_W            1000.0f
#define VFIELD_H            600.0f
#define PADDLE_W            16.0f
#define PADDLE_H            115.0f
#define PADDLE_MARGIN       30.0f
#define PADDLE_SPEED        720.0f
#define BALL_RADIUS         10.0f
#define BALL_BASE_SPEED     350.0f
#define BALL_MAX_SPEED      620.0f
#define BALL_SPEED_STEP     13.0f
#define BALL_MAX_ANGLE      (55.0f * 3.14159265358979323846f / 180.0f)
#define SERVE_DELAY         1.00f

#define PATH_BUF            1024

#define PI_F                3.14159265358979323846f

/* ------------------------------------------------------------------------- */
/* Tipos                                                                     */
/* ------------------------------------------------------------------------- */

typedef enum
{
    MODE_PVP = 0,
    MODE_AI  = 1
} GameMode;

typedef enum
{
    DIFF_EASY = 0,
    DIFF_NORMAL,
    DIFF_HARD
} Difficulty;

typedef enum
{
    MENU_PLAY_PVP = 1,
    MENU_PLAY_AI,
    MENU_EXIT
} MenuAction;

typedef enum
{
    MATCH_WIN = 0,
    MATCH_MENU,
    MATCH_EXIT
} MatchOutcome;

typedef enum
{
    VICTORY_REPLAY = 0,
    VICTORY_MENU
} VictoryChoice;

typedef enum
{
    PAUSE_RESUME = 0,
    PAUSE_RESTART,
    PAUSE_MENU,
    PAUSE_EXIT
} PauseAction;

typedef struct
{
    float x;
    float y;
    float w;
    float h;
    float vy;
} Paddle;

typedef struct
{
    float x;
    float y;
    float vx;
    float vy;
    float radius;
} Ball;

typedef struct
{
    char  name[32];
    int   score;
    int   is_ai;
    Paddle paddle;
} Player;

typedef struct
{
    float target_center;
    float reaction_timer;
    float error;
} AIState;

typedef struct
{
    GameMode   mode;
    Difficulty difficulty;
    Player     players[2];
    Ball       ball;
    AIState    ai;

    float      ball_speed;
    float      serve_timer;
    int        serve_direction;
    int        rally_hits;
    int        finished;
    int        winner;
    int        points_played;
} Game;

typedef struct
{
    int p1_up;
    int p1_down;
    int p2_up;
    int p2_down;
} Controls;

typedef struct
{
    WINDOW *header;
    WINDOW *field;
    WINDOW *footer;

    int rows;
    int cols;
    int width;
    int x;
    int field_h;
    int inner_w;
    int inner_h;
    int valid;
} GameUI;

typedef struct
{
    int pvp_p1_wins;
    int pvp_p2_wins;
    int human_vs_ai_wins;
    int ai_wins;
    int matches_played;
    int total_points_p1;
    int total_points_p2;
} Records;

typedef struct
{
    const char *name;
    float speed;
    float reaction;
    float error;
    float anticipation;
    float lapse_chance;
} AIProfile;

/* Indices de parejas de color de PDCurses. */
enum
{
    CP_DEFAULT = 1,
    CP_BORDER,
    CP_TITLE,
    CP_P1,
    CP_P2,
    CP_BALL,
    CP_NET,
    CP_TEXT,
    CP_ACCENT,
    CP_SELECTED,
    CP_WARN,
    CP_P1_BLOCK,
    CP_P2_BLOCK
};

/* ------------------------------------------------------------------------- */
/* Variables globales                                                        */
/* ------------------------------------------------------------------------- */

static const AIProfile AI_PROFILES[3] =
{
    { "FACIL",   320.0f, 0.24f, 78.0f, 0.30f, 0.18f },
    { "NORMAL",  510.0f, 0.10f, 34.0f, 0.72f, 0.07f },
    { "DIFICIL", 650.0f, 0.04f, 12.0f, 0.95f, 0.01f }
};

static char g_records_path[PATH_BUF];
static char g_records_tmp_path[PATH_BUF];

/* ------------------------------------------------------------------------- */
/* Prototipos                                                                */
/* ------------------------------------------------------------------------- */

static int  init_pdcurses(void);
static void init_colors(void);
static void shutdown_pdcurses(void);
static int  sync_terminal_size(void);

static void init_records_path(void);
static void records_defaults(Records *records);
static int  load_records(Records *records);
static int  save_records(const Records *records);
static void update_records(Records *records, const Game *game);

static MenuAction show_main_menu(Difficulty *difficulty, const Records *records);
static int  show_difficulty_screen(Difficulty *difficulty);
static void show_records_screen(const Records *records);

static void init_game(Game *game, GameMode mode, Difficulty difficulty);
static void reset_ball(Game *game, int direction);
static void launch_ball(Game *game);
static void update_paddles(Game *game, const Controls *controls, float dt);
static void update_ai(Game *game, float dt);
static void update_ball(Game *game, float dt);
static void handle_wall_collision(Ball *ball);
static int  handle_paddle_collision(Game *game, int player_index,
                                    float old_x, float old_y);
static int  check_point(const Game *game);
static int  check_win(const Game *game);
static void award_point(Game *game, int scorer);
static void game_update(Game *game, const Controls *controls, float dt);

static MatchOutcome run_match(Game *game);
static PauseAction handle_pause(GameUI *ui, const Game *game);
static VictoryChoice show_victory_screen(const Game *game, const Records *records,
                                         int save_ok);

static void ui_destroy(GameUI *ui);
static int  ui_sync(GameUI *ui);
static void draw_game(GameUI *ui, const Game *game);
static void draw_scoreboard(GameUI *ui, const Game *game);
static void draw_field(GameUI *ui, const Game *game);
static void draw_paddles(GameUI *ui, const Game *game);
static void draw_ball(GameUI *ui, const Game *game);
static void draw_footer(GameUI *ui, const Game *game);
static void draw_too_small_screen(void);
static void draw_pause_modal(void);

/* ------------------------------------------------------------------------- */
/* Utilidades generales                                                      */
/* ------------------------------------------------------------------------- */

static float clampf(float value, float low, float high)
{
    if (value < low)
        return low;
    if (value > high)
        return high;
    return value;
}

static float random_float(float low, float high)
{
    float t = (float)rand() / (float)RAND_MAX;
    return low + (high - low) * t;
}

static double now_seconds(void)
{
    static LARGE_INTEGER frequency;
    static int initialized = 0;
    LARGE_INTEGER counter;

    if (!initialized)
    {
        QueryPerformanceFrequency(&frequency);
        initialized = 1;
    }

    QueryPerformanceCounter(&counter);
    return (double)counter.QuadPart / (double)frequency.QuadPart;
}

static int key_is_down(int virtual_key)
{
    return (GetAsyncKeyState(virtual_key) & 0x8000) != 0;
}

static int file_exists(const char *path)
{
    FILE *file = fopen(path, "r");
    if (file != NULL)
    {
        fclose(file);
        return 1;
    }
    return 0;
}

static int join_path(char *destination, size_t destination_size,
                     const char *left, const char *right)
{
    size_t left_length = strlen(left);
    size_t right_length = strlen(right);

    if (left_length + right_length + 1 > destination_size)
        return 0;

    memcpy(destination, left, left_length);
    memcpy(destination + left_length, right, right_length + 1);
    return 1;
}

static int is_enter_key(int ch)
{
    return ch == '\n' || ch == '\r' || ch == KEY_ENTER || ch == PADENTER;
}

static const char *difficulty_name(Difficulty difficulty)
{
    switch (difficulty)
    {
        case DIFF_EASY:   return "FACIL";
        case DIFF_HARD:   return "DIFICIL";
        case DIFF_NORMAL:
        default:          return "NORMAL";
    }
}

static const char *difficulty_description(Difficulty difficulty)
{
    switch (difficulty)
    {
        case DIFF_EASY:
            return "Reacciona despacio y comete errores frecuentes.";
        case DIFF_HARD:
            return "Reacciona rapido y anticipa muy bien la trayectoria.";
        case DIFF_NORMAL:
        default:
            return "Velocidad y precision equilibradas.";
    }
}

static const char *mode_name(const Game *game)
{
    if (game->mode == MODE_AI)
        return "JUGADOR VS IA";
    return "JUGADOR VS JUGADOR";
}

/* ------------------------------------------------------------------------- */
/* PDCurses                                                                  */
/* ------------------------------------------------------------------------- */

static int init_pdcurses(void)
{
    SetConsoleTitleA("Ping Pong - PDCurses");

    initscr();
    if (stdscr == NULL)
        return 0;

    if (!has_colors())
    {
        endwin();
        fprintf(stderr, "PDCurses no detecto soporte de color en esta consola.\n");
        return 0;
    }

    start_color();
    cbreak();
    noecho();
    keypad(stdscr, TRUE);
    nodelay(stdscr, TRUE);
    curs_set(0);
    return 1;
}

static void init_colors(void)
{
    init_pair(CP_DEFAULT,  COLOR_WHITE,   COLOR_BLACK);
    init_pair(CP_BORDER,   COLOR_CYAN,    COLOR_BLACK);
    init_pair(CP_TITLE,    COLOR_MAGENTA, COLOR_BLACK);
    init_pair(CP_P1,       COLOR_GREEN,   COLOR_BLACK);
    init_pair(CP_P2,       COLOR_RED,     COLOR_BLACK);
    init_pair(CP_BALL,     COLOR_YELLOW,  COLOR_BLACK);
    init_pair(CP_NET,      COLOR_BLUE,    COLOR_BLACK);
    init_pair(CP_TEXT,     COLOR_WHITE,   COLOR_BLACK);
    init_pair(CP_ACCENT,   COLOR_CYAN,    COLOR_BLACK);
    init_pair(CP_SELECTED, COLOR_BLACK,   COLOR_CYAN);
    init_pair(CP_WARN,     COLOR_RED,     COLOR_BLACK);
    init_pair(CP_P1_BLOCK, COLOR_GREEN,   COLOR_GREEN);
    init_pair(CP_P2_BLOCK, COLOR_RED,     COLOR_RED);

    bkgd(COLOR_PAIR(CP_DEFAULT));
    wbkgd(stdscr, COLOR_PAIR(CP_DEFAULT));
}

static void shutdown_pdcurses(void)
{
    curs_set(1);
    endwin();
}

static int sync_terminal_size(void)
{
    if (!is_termresized())
        return 0;

    resize_term(0, 0);
    clearok(curscr, TRUE);
    return 1;
}

/* ------------------------------------------------------------------------- */
/* Archivo de records                                                        */
/* ------------------------------------------------------------------------- */

static void init_records_path(void)
{
    char exe_path[PATH_BUF];
    char exe_dir[PATH_BUF];
    char candidate[PATH_BUF];
    DWORD length;
    char *slash;

    strcpy(g_records_path, "records/records.txt");

    if (file_exists(g_records_path))
        return;

    length = GetModuleFileNameA(NULL, exe_path, (DWORD)sizeof(exe_path));
    if (length == 0 || length >= sizeof(exe_path))
        return;

    strcpy(exe_dir, exe_path);
    slash = strrchr(exe_dir, '\\');
    if (slash == NULL)
        slash = strrchr(exe_dir, '/');
    if (slash == NULL)
        return;
    *slash = '\0';

    if (join_path(candidate, sizeof(candidate), exe_dir,
                  "\\records\\records.txt") &&
        file_exists(candidate))
    {
        strcpy(g_records_path, candidate);
        return;
    }

    if (join_path(candidate, sizeof(candidate), exe_dir,
                  "\\..\\records\\records.txt") &&
        file_exists(candidate))
    {
        strcpy(g_records_path, candidate);
    }
}

static void records_defaults(Records *records)
{
    memset(records, 0, sizeof(*records));
}

static int load_records(Records *records)
{
    FILE *file;
    char line[256];

    records_defaults(records);

    file = fopen(g_records_path, "r");
    if (file == NULL)
        return 0;

    while (fgets(line, sizeof(line), file) != NULL)
    {
        char key[64];
        int value;

        if (line[0] == '#' || line[0] == '\n' || line[0] == '\r')
            continue;

        if (sscanf(line, " %63[^=]=%d", key, &value) != 2)
            continue;

        if (value < 0)
            value = 0;

        if (strcmp(key, "pvp_p1_wins") == 0)
            records->pvp_p1_wins = value;
        else if (strcmp(key, "pvp_p2_wins") == 0)
            records->pvp_p2_wins = value;
        else if (strcmp(key, "human_vs_ai_wins") == 0)
            records->human_vs_ai_wins = value;
        else if (strcmp(key, "ai_wins") == 0)
            records->ai_wins = value;
        else if (strcmp(key, "matches_played") == 0)
            records->matches_played = value;
        else if (strcmp(key, "total_points_p1") == 0)
            records->total_points_p1 = value;
        else if (strcmp(key, "total_points_p2") == 0)
            records->total_points_p2 = value;
    }

    fclose(file);

    if (records->matches_played <
        records->pvp_p1_wins + records->pvp_p2_wins +
        records->human_vs_ai_wins + records->ai_wins)
    {
        records->matches_played =
            records->pvp_p1_wins + records->pvp_p2_wins +
            records->human_vs_ai_wins + records->ai_wins;
    }

    return 1;
}

static int write_records_to_stream(FILE *file, const Records *records)
{
    int ok;

    ok = fprintf(file,
        "# PingPong records v1\n"
        "pvp_p1_wins=%d\n"
        "pvp_p2_wins=%d\n"
        "human_vs_ai_wins=%d\n"
        "ai_wins=%d\n"
        "matches_played=%d\n"
        "total_points_p1=%d\n"
        "total_points_p2=%d\n",
        records->pvp_p1_wins,
        records->pvp_p2_wins,
        records->human_vs_ai_wins,
        records->ai_wins,
        records->matches_played,
        records->total_points_p1,
        records->total_points_p2);

    return ok >= 0;
}

static void make_parent_directory(const char *path)
{
    char dir[PATH_BUF];
    char *slash;

    if (strlen(path) >= sizeof(dir))
        return;

    strcpy(dir, path);
    slash = strrchr(dir, '\\');
    if (slash == NULL)
        slash = strrchr(dir, '/');
    if (slash == NULL)
        return;

    *slash = '\0';
    if (dir[0] == '\0')
        return;

    if (_mkdir(dir) != 0 && errno != EEXIST)
    {
        /* Si falla, fopen dara el error definitivo. */
    }
}

static int save_records(const Records *records)
{
    FILE *file;
    int ok;

    make_parent_directory(g_records_path);

    if (!join_path(g_records_tmp_path, sizeof(g_records_tmp_path),
                   g_records_path, ".tmp"))
        return 0;

    file = fopen(g_records_tmp_path, "w");
    if (file == NULL)
        return 0;

    ok = write_records_to_stream(file, records);
    if (fclose(file) != 0)
        ok = 0;

    if (!ok)
    {
        remove(g_records_tmp_path);
        return 0;
    }

    remove(g_records_path);
    if (rename(g_records_tmp_path, g_records_path) == 0)
        return 1;

    /* Respaldo: escribir directamente el archivo definitivo. */
    file = fopen(g_records_path, "w");
    if (file == NULL)
    {
        remove(g_records_tmp_path);
        return 0;
    }

    ok = write_records_to_stream(file, records);
    if (fclose(file) != 0)
        ok = 0;

    remove(g_records_tmp_path);
    return ok;
}

static void update_records(Records *records, const Game *game)
{
    if (game->mode == MODE_PVP)
    {
        if (game->winner == 0)
            records->pvp_p1_wins++;
        else
            records->pvp_p2_wins++;
    }
    else
    {
        if (game->winner == 0)
            records->human_vs_ai_wins++;
        else
            records->ai_wins++;
    }

    records->matches_played++;
    records->total_points_p1 += game->players[0].score;
    records->total_points_p2 += game->players[1].score;
}

/* ------------------------------------------------------------------------- */
/* Dibujo de texto auxiliar                                                  */
/* ------------------------------------------------------------------------- */

static void draw_centered_text(WINDOW *window, int row, const char *text,
                               int pair, int attributes)
{
    int height;
    int width;
    int length;
    int x;

    getmaxyx(window, height, width);
    if (row < 0 || row >= height)
        return;

    length = (int)strlen(text);
    x = (width - length) / 2;
    if (x < 0)
        x = 0;

    wattrset(window, COLOR_PAIR(pair) | (chtype)attributes);
    mvwaddnstr(window, row, x, text, width - x);
}

static void draw_centered_region(WINDOW *window, int row, int start_x,
                                 int region_width, const char *text,
                                 int pair, int attributes)
{
    int height;
    int width;
    int length;
    int x;

    getmaxyx(window, height, width);
    if (row < 0 || row >= height || region_width <= 0)
        return;

    length = (int)strlen(text);
    x = start_x + (region_width - length) / 2;
    if (x < 0)
        x = 0;
    if (x >= width)
        return;

    if (x + length >= width)
        length = width - x - 1;
    if (length <= 0)
        return;

    wattrset(window, COLOR_PAIR(pair) | (chtype)attributes);
    mvwaddnstr(window, row, x, text, length);
}

/* ------------------------------------------------------------------------- */
/* Logica del juego                                                          */
/* ------------------------------------------------------------------------- */

static void init_game(Game *game, GameMode mode, Difficulty difficulty)
{
    memset(game, 0, sizeof(*game));

    game->mode = mode;
    game->difficulty = difficulty;
    game->ball.radius = BALL_RADIUS;
    game->ball_speed = BALL_BASE_SPEED;
    game->serve_timer = SERVE_DELAY;
    game->serve_direction = (rand() & 1) ? 1 : -1;
    game->winner = -1;

    snprintf(game->players[0].name, sizeof(game->players[0].name),
             "JUGADOR 1");
    game->players[0].is_ai = 0;

    if (mode == MODE_AI)
    {
        snprintf(game->players[1].name, sizeof(game->players[1].name),
                 "IA - %s", difficulty_name(difficulty));
        game->players[1].is_ai = 1;
    }
    else
    {
        snprintf(game->players[1].name, sizeof(game->players[1].name),
                 "JUGADOR 2");
        game->players[1].is_ai = 0;
    }

    game->players[0].paddle.x = PADDLE_MARGIN;
    game->players[0].paddle.w = PADDLE_W;
    game->players[0].paddle.h = PADDLE_H;
    game->players[0].paddle.y = (VFIELD_H - PADDLE_H) * 0.5f;

    game->players[1].paddle.x = VFIELD_W - PADDLE_MARGIN - PADDLE_W;
    game->players[1].paddle.w = PADDLE_W;
    game->players[1].paddle.h = PADDLE_H;
    game->players[1].paddle.y = (VFIELD_H - PADDLE_H) * 0.5f;

    game->ai.target_center = VFIELD_H * 0.5f;
    game->ai.reaction_timer = 0.0f;
    game->ai.error = 0.0f;

    game->ball.x = VFIELD_W * 0.5f;
    game->ball.y = VFIELD_H * 0.5f;
    game->ball.vx = 0.0f;
    game->ball.vy = 0.0f;
}

static void reset_ball(Game *game, int direction)
{
    game->ball.x = VFIELD_W * 0.5f;
    game->ball.y = VFIELD_H * 0.5f;
    game->ball.vx = 0.0f;
    game->ball.vy = 0.0f;
    game->serve_direction = (direction < 0) ? -1 : 1;
    game->serve_timer = SERVE_DELAY;
    game->rally_hits = 0;
}

static void launch_ball(Game *game)
{
    float angle;
    float speed;

    angle = (18.0f + random_float(0.0f, 20.0f)) * (PI_F / 180.0f);
    if ((rand() & 1) != 0)
        angle = -angle;

    speed = game->ball_speed;
    game->ball.vx = (float)game->serve_direction * speed * cosf(angle);
    game->ball.vy = speed * sinf(angle);
    game->ball.x = VFIELD_W * 0.5f;
    game->ball.y = VFIELD_H * 0.5f + random_float(-35.0f, 35.0f);
}

static void update_paddles(Game *game, const Controls *controls, float dt)
{
    Player *p1 = &game->players[0];
    Player *p2 = &game->players[1];
    int direction;

    direction = (controls->p1_down ? 1 : 0) - (controls->p1_up ? 1 : 0);
    p1->paddle.vy = (float)direction * PADDLE_SPEED;

    if (game->mode == MODE_AI)
    {
        update_ai(game, dt);
    }
    else
    {
        direction = (controls->p2_down ? 1 : 0) - (controls->p2_up ? 1 : 0);
        p2->paddle.vy = (float)direction * PADDLE_SPEED;
    }

    p1->paddle.y += p1->paddle.vy * dt;
    if (p1->paddle.y < 0.0f)
    {
        p1->paddle.y = 0.0f;
        if (p1->paddle.vy < 0.0f)
            p1->paddle.vy = 0.0f;
    }
    if (p1->paddle.y + p1->paddle.h > VFIELD_H)
    {
        p1->paddle.y = VFIELD_H - p1->paddle.h;
        if (p1->paddle.vy > 0.0f)
            p1->paddle.vy = 0.0f;
    }

    p2->paddle.y += p2->paddle.vy * dt;
    if (p2->paddle.y < 0.0f)
    {
        p2->paddle.y = 0.0f;
        if (p2->paddle.vy < 0.0f)
            p2->paddle.vy = 0.0f;
    }
    if (p2->paddle.y + p2->paddle.h > VFIELD_H)
    {
        p2->paddle.y = VFIELD_H - p2->paddle.h;
        if (p2->paddle.vy > 0.0f)
            p2->paddle.vy = 0.0f;
    }
}

static float reflect_coordinate(float value, float low, float high)
{
    float span = high - low;
    float period;
    float position;

    if (span <= 0.0f)
        return low;

    period = span * 2.0f;
    position = fmodf(value - low, period);
    if (position < 0.0f)
        position += period;
    if (position > span)
        position = period - position;

    return low + position;
}

static void update_ai(Game *game, float dt)
{
    const AIProfile *profile = &AI_PROFILES[game->difficulty];
    Player *ai_player = &game->players[1];
    Paddle *paddle = &ai_player->paddle;
    float paddle_center;
    float target_center;
    float delta;
    float dead_zone = 2.0f;

    if (!ai_player->is_ai)
        return;

    game->ai.reaction_timer -= dt;

    if (game->ai.reaction_timer <= 0.0f)
    {
        game->ai.reaction_timer += profile->reaction;

        if (game->ball.vx > 0.0f)
        {
            float time_to_paddle;
            float face_x = paddle->x - game->ball.radius;
            float predicted_y;

            time_to_paddle = (face_x - game->ball.x) / game->ball.vx;
            if (time_to_paddle < 0.0f)
                time_to_paddle = 0.0f;

            predicted_y = game->ball.y + game->ball.vy * time_to_paddle;
            predicted_y = reflect_coordinate(predicted_y,
                                             game->ball.radius,
                                             VFIELD_H - game->ball.radius);

            target_center = game->ball.y +
                            (predicted_y - game->ball.y) * profile->anticipation;
        }
        else
        {
            target_center = VFIELD_H * 0.5f;
        }

        game->ai.error = random_float(-profile->error, profile->error);
        if (random_float(0.0f, 1.0f) < profile->lapse_chance)
        {
            float extra = profile->error * random_float(1.0f, 2.0f);
            game->ai.error += ((rand() & 1) ? extra : -extra);
        }

        target_center += game->ai.error;
        target_center = clampf(target_center,
                               paddle->h * 0.5f,
                               VFIELD_H - paddle->h * 0.5f);
        game->ai.target_center = target_center;
    }

    paddle_center = paddle->y + paddle->h * 0.5f;
    delta = game->ai.target_center - paddle_center;

    if (fabsf(delta) <= dead_zone)
        paddle->vy = 0.0f;
    else
        paddle->vy = (delta > 0.0f ? 1.0f : -1.0f) * profile->speed;
}

static void handle_wall_collision(Ball *ball)
{
    if (ball->y - ball->radius < 0.0f)
    {
        ball->y = ball->radius + 0.01f;
        ball->vy = fabsf(ball->vy);
    }

    if (ball->y + ball->radius > VFIELD_H)
    {
        ball->y = VFIELD_H - ball->radius - 0.01f;
        ball->vy = -fabsf(ball->vy);
    }
}

static int handle_paddle_collision(Game *game, int player_index,
                                   float old_x, float old_y)
{
    Ball *ball = &game->ball;
    Paddle *paddle = &game->players[player_index].paddle;
    float face;
    float t;
    float impact_y;
    float relative;
    float angle;
    float speed;

    if (player_index == 0)
    {
        if (ball->vx >= 0.0f)
            return 0;

        face = paddle->x + paddle->w;

        if (!((old_x - ball->radius >= face - 0.01f &&
               ball->x - ball->radius <= face) ||
              (ball->x - ball->radius <= face &&
               ball->x + ball->radius >= paddle->x)))
            return 0;

        if (old_x - ball->x > 0.00001f)
            t = (old_x - ball->radius - face) / (old_x - ball->x);
        else
            t = 1.0f;
        if (t < 0.0f)
            t = 0.0f;
        if (t > 1.0f)
            t = 1.0f;

        impact_y = old_y + (ball->y - old_y) * t;
        if (impact_y + ball->radius < paddle->y ||
            impact_y - ball->radius > paddle->y + paddle->h)
            return 0;

        ball->y = impact_y;
        relative = (impact_y - (paddle->y + paddle->h * 0.5f)) /
                   (paddle->h * 0.5f + ball->radius);
        relative = clampf(relative, -1.0f, 1.0f);
        angle = relative * BALL_MAX_ANGLE;

        game->ball_speed += BALL_SPEED_STEP;
        if (game->ball_speed > BALL_MAX_SPEED)
            game->ball_speed = BALL_MAX_SPEED;

        speed = game->ball_speed;
        ball->vx = speed * cosf(angle);
        ball->vy = speed * sinf(angle);
        ball->x = face + ball->radius + 0.5f;
        game->rally_hits++;
        return 1;
    }
    else
    {
        if (ball->vx <= 0.0f)
            return 0;

        face = paddle->x;

        if (!((old_x + ball->radius <= face + 0.01f &&
               ball->x + ball->radius >= face) ||
              (ball->x + ball->radius >= face &&
               ball->x - ball->radius <= paddle->x + paddle->w)))
            return 0;

        if (ball->x - old_x > 0.00001f)
            t = (face - (old_x + ball->radius)) / (ball->x - old_x);
        else
            t = 1.0f;
        if (t < 0.0f)
            t = 0.0f;
        if (t > 1.0f)
            t = 1.0f;

        impact_y = old_y + (ball->y - old_y) * t;
        if (impact_y + ball->radius < paddle->y ||
            impact_y - ball->radius > paddle->y + paddle->h)
            return 0;

        ball->y = impact_y;
        relative = (impact_y - (paddle->y + paddle->h * 0.5f)) /
                   (paddle->h * 0.5f + ball->radius);
        relative = clampf(relative, -1.0f, 1.0f);
        angle = relative * BALL_MAX_ANGLE;

        game->ball_speed += BALL_SPEED_STEP;
        if (game->ball_speed > BALL_MAX_SPEED)
            game->ball_speed = BALL_MAX_SPEED;

        speed = game->ball_speed;
        ball->vx = -speed * cosf(angle);
        ball->vy = speed * sinf(angle);
        ball->x = face - ball->radius - 0.5f;
        game->rally_hits++;
        return 1;
    }
}

static int check_point(const Game *game)
{
    if (game->ball.x + game->ball.radius < 0.0f)
        return 1;

    if (game->ball.x - game->ball.radius > VFIELD_W)
        return 0;

    return -1;
}

static int check_win(const Game *game)
{
    return game->players[0].score >= WIN_SCORE ||
           game->players[1].score >= WIN_SCORE;
}

static void award_point(Game *game, int scorer)
{
    game->players[scorer].score++;
    game->points_played++;

    if (check_win(game))
    {
        game->finished = 1;
        game->winner = scorer;
        game->ball.x = VFIELD_W * 0.5f;
        game->ball.y = VFIELD_H * 0.5f;
        game->ball.vx = 0.0f;
        game->ball.vy = 0.0f;
        game->serve_timer = 0.0f;
        return;
    }

    reset_ball(game, scorer == 0 ? 1 : -1);
}

static void update_ball(Game *game, float dt)
{
    Ball *ball = &game->ball;
    float old_x = ball->x;
    float old_y = ball->y;
    int scorer;

    ball->x += ball->vx * dt;
    ball->y += ball->vy * dt;

    handle_wall_collision(ball);

    if (ball->vx < 0.0f)
        handle_paddle_collision(game, 0, old_x, old_y);
    else if (ball->vx > 0.0f)
        handle_paddle_collision(game, 1, old_x, old_y);

    scorer = check_point(game);
    if (scorer >= 0)
        award_point(game, scorer);
}

static void game_update(Game *game, const Controls *controls, float dt)
{
    if (game->finished)
        return;

    update_paddles(game, controls, dt);

    if (game->serve_timer > 0.0f)
    {
        game->serve_timer -= dt;
        if (game->serve_timer <= 0.0f)
        {
            game->serve_timer = 0.0f;
            launch_ball(game);
        }
        return;
    }

    update_ball(game, dt);
}

/* ------------------------------------------------------------------------- */
/* Interfaz de la partida                                                    */
/* ------------------------------------------------------------------------- */

static void ui_destroy(GameUI *ui)
{
    if (ui->header != NULL)
        delwin(ui->header);
    if (ui->field != NULL)
        delwin(ui->field);
    if (ui->footer != NULL)
        delwin(ui->footer);

    ui->header = NULL;
    ui->field = NULL;
    ui->footer = NULL;
    ui->valid = 0;
}

static int ui_sync(GameUI *ui)
{
    int rows;
    int cols;
    int field_h;

    if (is_termresized())
    {
        resize_term(0, 0);
        clearok(curscr, TRUE);
    }

    getmaxyx(stdscr, rows, cols);

    if (ui->valid && rows == ui->rows && cols == ui->cols)
        return 1;

    ui_destroy(ui);
    ui->rows = rows;
    ui->cols = cols;

    if (rows < GAME_MIN_ROWS || cols < GAME_MIN_COLS)
        return 0;

    field_h = rows - HEADER_HEIGHT - FOOTER_HEIGHT;
    if (field_h < 10)
        return 0;

    ui->width = (cols > UI_MAX_WIDTH) ? UI_MAX_WIDTH : cols;
    ui->x = (cols - ui->width) / 2;
    ui->field_h = field_h;
    ui->inner_w = ui->width - 2;
    ui->inner_h = field_h - 2;

    erase();
    wnoutrefresh(stdscr);

    ui->header = newwin(HEADER_HEIGHT, ui->width, 0, ui->x);
    ui->field = newwin(field_h, ui->width, HEADER_HEIGHT, ui->x);
    ui->footer = newwin(FOOTER_HEIGHT, ui->width,
                        rows - FOOTER_HEIGHT, ui->x);

    if (ui->header == NULL || ui->field == NULL || ui->footer == NULL)
    {
        ui_destroy(ui);
        return 0;
    }

    wbkgd(ui->header, COLOR_PAIR(CP_DEFAULT));
    wbkgd(ui->field, COLOR_PAIR(CP_DEFAULT));
    wbkgd(ui->footer, COLOR_PAIR(CP_DEFAULT));

    ui->valid = 1;
    clearok(curscr, TRUE);
    return 1;
}

static void draw_scoreboard(GameUI *ui, const Game *game)
{
    WINDOW *window = ui->header;
    int height;
    int width;
    int half;
    char buffer[64];
    char score[16];

    getmaxyx(window, height, width);
    (void)height;

    werase(window);
    wattrset(window, COLOR_PAIR(CP_BORDER));
    box(window, 0, 0);

    draw_centered_text(window, 1, "PING PONG", CP_TITLE, A_BOLD);

    if (game->mode == MODE_AI)
        snprintf(buffer, sizeof(buffer), "MODO: VS IA - %s",
                 difficulty_name(game->difficulty));
    else
        snprintf(buffer, sizeof(buffer), "MODO: 1 VS 1");

    wattrset(window, COLOR_PAIR(CP_ACCENT) | A_BOLD);
    mvwaddnstr(window, 1, width - 2 - (int)strlen(buffer), buffer,
               (int)strlen(buffer));

    half = width / 2;

    draw_centered_region(window, 2, 1, half - 1,
                         game->players[0].name, CP_P1, A_BOLD);
    draw_centered_region(window, 2, half, width - half - 1,
                         game->players[1].name, CP_P2, A_BOLD);

    snprintf(score, sizeof(score), "%d", game->players[0].score);
    draw_centered_region(window, 3, 1, half - 1, score, CP_P1, A_BOLD);

    snprintf(score, sizeof(score), "%d", game->players[1].score);
    draw_centered_region(window, 3, half, width - half - 1, score,
                         CP_P2, A_BOLD);

    draw_centered_text(window, 3, ":", CP_TEXT, A_BOLD);
}

static void draw_paddles(GameUI *ui, const Game *game)
{
    int i;
    int inner_w = ui->inner_w;
    int inner_h = ui->inner_h;

    for (i = 0; i < 2; i++)
    {
        const Paddle *paddle = &game->players[i].paddle;
        int cells;
        int top;
        int column;
        int row;
        int pair = (i == 0) ? CP_P1_BLOCK : CP_P2_BLOCK;

        cells = (int)lroundf((paddle->h / VFIELD_H) * (float)inner_h);
        if (cells < 3)
            cells = 3;
        if (cells > inner_h)
            cells = inner_h;

        top = (int)lroundf((paddle->y / VFIELD_H) * (float)(inner_h - cells));
        if (top < 0)
            top = 0;

        column = (int)lroundf((paddle->x / VFIELD_W) * (float)(inner_w - 1));
        if (column < 0)
            column = 0;
        if (column >= inner_w)
            column = inner_w - 1;

        for (row = 0; row < cells; row++)
        {
            mvwaddch(ui->field, 1 + top + row, 1 + column,
                     (chtype)' ' | COLOR_PAIR(pair));
        }
    }
}

static void draw_ball(GameUI *ui, const Game *game)
{
    int column;
    int row;

    column = (int)lroundf((game->ball.x / VFIELD_W) *
                          (float)(ui->inner_w - 1));
    row = (int)lroundf((game->ball.y / VFIELD_H) *
                       (float)(ui->inner_h - 1));

    if (column < 0)
        column = 0;
    if (column >= ui->inner_w)
        column = ui->inner_w - 1;
    if (row < 0)
        row = 0;
    if (row >= ui->inner_h)
        row = ui->inner_h - 1;

    wattrset(ui->field, COLOR_PAIR(CP_BALL) | A_BOLD);
    mvwaddch(ui->field, 1 + row, 1 + column, 'O');
}

static void draw_field(GameUI *ui, const Game *game)
{
    WINDOW *window = ui->field;
    int row;
    int net_column;

    werase(window);

    wattrset(window, COLOR_PAIR(CP_BORDER));
    box(window, 0, 0);

    net_column = 1 + ui->inner_w / 2;
    wattrset(window, COLOR_PAIR(CP_NET));
    for (row = 1; row < ui->field_h - 1; row++)
    {
        if ((row & 1) != 0)
            mvwaddch(window, row, net_column, ACS_VLINE);
    }

    draw_paddles(ui, game);
    draw_ball(ui, game);

    if (game->serve_timer > 0.0f)
    {
        draw_centered_region(window, 2, 1, ui->inner_w,
                             "S A Q U E", CP_BALL, A_BOLD);
    }

    wnoutrefresh(window);
}

static void draw_footer(GameUI *ui, const Game *game)
{
    WINDOW *window = ui->footer;
    char line[160];
    float speed_factor;

    werase(window);
    wattrset(window, COLOR_PAIR(CP_BORDER));
    box(window, 0, 0);

    draw_centered_text(window, 1,
                       game->mode == MODE_AI
                           ? "W/S: JUGADOR 1    IA: PALA DERECHA    P/ESC: PAUSA"
                           : "W/S: JUGADOR 1    O/L: JUGADOR 2    P/ESC: PAUSA",
                       CP_TEXT, A_BOLD);

    speed_factor = game->ball_speed / BALL_BASE_SPEED;
    if (game->mode == MODE_AI)
    {
        snprintf(line, sizeof(line),
                 "PRIMERO A %d  |  VELOCIDAD: %.2fx  |  IA: %s",
                 WIN_SCORE, speed_factor,
                 difficulty_name(game->difficulty));
    }
    else
    {
        snprintf(line, sizeof(line),
                 "PRIMERO A %d  |  VELOCIDAD: %.2fx  |  MODO: 2 JUGADORES",
                 WIN_SCORE, speed_factor);
    }

    draw_centered_text(window, 2, line, CP_ACCENT, A_BOLD);
}

static void draw_game(GameUI *ui, const Game *game)
{
    if (!ui->valid)
        return;

    draw_scoreboard(ui, game);
    draw_field(ui, game);
    draw_footer(ui, game);

    wnoutrefresh(ui->header);
    wnoutrefresh(ui->footer);
    doupdate();
}

static void draw_too_small_screen(void)
{
    int rows;
    int cols;
    char line[128];

    getmaxyx(stdscr, rows, cols);
    erase();
    wattrset(stdscr, COLOR_PAIR(CP_WARN) | A_BOLD);
    box(stdscr, 0, 0);

    if (rows > 1)
        draw_centered_text(stdscr, 1, "VENTANA DEMASIADO PEQUENA",
                           CP_WARN, A_BOLD);

    if (rows > 3)
    {
        snprintf(line, sizeof(line),
                 "Se necesitan al menos %d columnas x %d filas.",
                 GAME_MIN_COLS, GAME_MIN_ROWS);
        draw_centered_text(stdscr, 3, line, CP_TEXT, A_BOLD);
    }

    if (rows > 5)
    {
        snprintf(line, sizeof(line), "Tamano actual: %d x %d",
                 cols, rows);
        draw_centered_text(stdscr, 5, line, CP_ACCENT, A_BOLD);
    }

    if (rows > 7)
        draw_centered_text(stdscr, 7,
                           "Amplia la ventana de la consola para continuar.",
                           CP_TEXT, A_NORMAL);

    if (rows > 2)
        draw_centered_text(stdscr, rows - 2, "ESC: VOLVER AL MENU",
                           CP_ACCENT, A_BOLD);

    refresh();
}

/* ------------------------------------------------------------------------- */
/* Pausa                                                                     */
/* ------------------------------------------------------------------------- */

static void draw_pause_modal(void)
{
    int rows;
    int cols;
    int width;
    int height;
    int y;
    int x;
    WINDOW *modal;
    int key_row;

    getmaxyx(stdscr, rows, cols);

    width = 58;
    height = 13;
    if (width > cols - 2)
        width = cols - 2;
    if (height > rows - 2)
        height = rows - 2;

    y = (rows - height) / 2;
    x = (cols - width) / 2;

    if (y < 0)
        y = 0;
    if (x < 0)
        x = 0;

    modal = newwin(height, width, y, x);
    if (modal == NULL)
        return;

    wbkgd(modal, COLOR_PAIR(CP_DEFAULT));
    werase(modal);

    wattrset(modal, COLOR_PAIR(CP_ACCENT) | A_BOLD);
    box(modal, 0, 0);

    draw_centered_text(modal, 1, "P A U S A", CP_BALL, A_BOLD);
    draw_centered_text(modal, 3, "La partida esta detenida.", CP_TEXT,
                       A_NORMAL);

    key_row = 5;
    draw_centered_text(modal, key_row,
                       "P / ENTER : CONTINUAR", CP_P1, A_BOLD);
    draw_centered_text(modal, key_row + 1,
                       "R         : REINICIAR PARTIDA", CP_ACCENT, A_BOLD);
    draw_centered_text(modal, key_row + 2,
                       "M         : MENU PRINCIPAL", CP_ACCENT, A_BOLD);
    draw_centered_text(modal, key_row + 3,
                       "ESC       : SALIR DEL JUEGO", CP_WARN, A_BOLD);

    wnoutrefresh(modal);
    doupdate();
    delwin(modal);
}

static PauseAction handle_pause(GameUI *ui, const Game *game)
{
    int ch;
    int old_rows;
    int old_cols;

    for (;;)
    {
        old_rows = ui->rows;
        old_cols = ui->cols;

        ui_sync(ui);

        if (!ui->valid)
        {
            draw_too_small_screen();
            timeout(200);
            ch = getch();
            timeout(-1);
            if (ch == 27)
                return PAUSE_EXIT;
            continue;
        }

        draw_game(ui, game);
        draw_pause_modal();

        timeout(200);
        ch = getch();
        timeout(-1);

        if (ch == ERR)
        {
            int rows;
            int cols;

            getmaxyx(stdscr, rows, cols);
            if (rows != old_rows || cols != old_cols ||
                rows != ui->rows || cols != ui->cols)
            {
                clearok(curscr, TRUE);
            }
            continue;
        }

        if (ch == KEY_RESIZE)
            continue;

        switch (ch)
        {
            case 'p':
            case 'P':
            case '\n':
            case '\r':
            case KEY_ENTER:
            case PADENTER:
            case ' ':
                return PAUSE_RESUME;

            case 'r':
            case 'R':
                return PAUSE_RESTART;

            case 'm':
            case 'M':
                return PAUSE_MENU;

            case 27:
                return PAUSE_EXIT;

            default:
                break;
        }
    }
}

/* ------------------------------------------------------------------------- */
/* Bucle de partida                                                          */
/* ------------------------------------------------------------------------- */

static void read_controls(Controls *controls)
{
    controls->p1_up   = key_is_down('W');
    controls->p1_down = key_is_down('S');
    controls->p2_up   = key_is_down('O');
    controls->p2_down = key_is_down('L');
}

static MatchOutcome run_match(Game *game)
{
    GameUI ui;
    Controls controls;
    double previous_time;
    double accumulator = 0.0;

    memset(&ui, 0, sizeof(ui));
    ui.rows = -1;
    ui.cols = -1;

    nodelay(stdscr, TRUE);
    previous_time = now_seconds();

    while (!game->finished)
    {
        int ch;
        int pause_requested = 0;

        ui_sync(&ui);

        if (!ui.valid)
        {
            draw_too_small_screen();
            ch = getch();
            if (ch == 27)
            {
                ui_destroy(&ui);
                return MATCH_MENU;
            }
            napms(120);
            continue;
        }

        while ((ch = getch()) != ERR)
        {
            if (ch == 'p' || ch == 'P' || ch == 27)
            {
                pause_requested = 1;
                break;
            }
        }

        if (pause_requested)
        {
            PauseAction action = handle_pause(&ui, game);
            flushinp();
            timeout(-1);
            nodelay(stdscr, TRUE);

            if (action == PAUSE_MENU)
            {
                ui_destroy(&ui);
                return MATCH_MENU;
            }
            if (action == PAUSE_EXIT)
            {
                ui_destroy(&ui);
                return MATCH_EXIT;
            }
            if (action == PAUSE_RESTART)
            {
                init_game(game, game->mode, game->difficulty);
            }

            previous_time = now_seconds();
            accumulator = 0.0;
            continue;
        }

        if (game->finished)
            break;

        read_controls(&controls);

        {
            double current_time = now_seconds();
            double frame_dt = current_time - previous_time;
            double frame_start = current_time;
            int steps = 0;

            previous_time = current_time;
            if (frame_dt < 0.0)
                frame_dt = 0.0;
            if (frame_dt > MAX_FRAME_TIME)
                frame_dt = MAX_FRAME_TIME;

            accumulator += frame_dt;

            while (accumulator >= PHYSICS_STEP && steps < 32)
            {
                game_update(game, &controls, (float)PHYSICS_STEP);
                accumulator -= PHYSICS_STEP;
                steps++;

                if (game->finished)
                    break;
            }

            if (steps == 32)
                accumulator = 0.0;

            draw_game(&ui, game);

            {
                double elapsed = now_seconds() - frame_start;
                int sleep_ms = (int)((FRAME_TIME - elapsed) * 1000.0);
                if (sleep_ms > 0)
                    napms(sleep_ms);
            }
        }
    }

    if (ui.valid)
        draw_game(&ui, game);

    ui_destroy(&ui);
    return MATCH_WIN;
}

/* ------------------------------------------------------------------------- */
/* Pantalla de victoria                                                      */
/* ------------------------------------------------------------------------- */

static VictoryChoice show_victory_screen(const Game *game, const Records *records,
                                         int save_ok)
{
    int rows;
    int cols;
    int dirty = 1;
    int last_rows = -1;
    int last_cols = -1;

    for (;;)
    {
        int ch;
        char line[160];
        const Player *winner = &game->players[game->winner];
        const Player *loser = &game->players[game->winner == 0 ? 1 : 0];

        if (sync_terminal_size())
            dirty = 1;

        getmaxyx(stdscr, rows, cols);

        if (rows < GAME_MIN_ROWS || cols < GAME_MIN_COLS)
        {
            draw_too_small_screen();
            timeout(200);
            ch = getch();
            timeout(-1);
            if (ch == 27)
                return VICTORY_MENU;
            continue;
        }

        if (dirty || rows != last_rows || cols != last_cols)
        {
            erase();
            wattrset(stdscr, COLOR_PAIR(CP_BORDER));
            box(stdscr, 0, 0);

            draw_centered_text(stdscr, 2, "*  *  *   V I C T O R I A   *  *  *",
                               CP_BALL, A_BOLD);

            wattrset(stdscr, COLOR_PAIR(game->winner == 0 ? CP_P1 : CP_P2) |
                               A_BOLD);
            draw_centered_text(stdscr, 4, winner->name,
                               game->winner == 0 ? CP_P1 : CP_P2, A_BOLD);

            snprintf(line, sizeof(line), "%d  -  %d",
                     game->players[0].score, game->players[1].score);
            draw_centered_text(stdscr, 6, line, CP_TEXT, A_BOLD);

            snprintf(line, sizeof(line), "Ganador: %s   |   %s",
                     winner->name, mode_name(game));
            draw_centered_text(stdscr, 8, line, CP_ACCENT, A_BOLD);

            if (game->mode == MODE_AI)
            {
                snprintf(line, sizeof(line), "Dificultad de la IA: %s",
                         difficulty_name(game->difficulty));
                draw_centered_text(stdscr, 9, line, CP_ACCENT, A_NORMAL);
            }

            snprintf(line, sizeof(line), "Perdedor: %s  -  %d puntos",
                     loser->name, loser->score);
            draw_centered_text(stdscr, 11, line, CP_TEXT, A_NORMAL);

            if (save_ok)
                draw_centered_text(stdscr, 13,
                                   "RECORD GUARDADO CORRECTAMENTE",
                                   CP_P1, A_BOLD);
            else
                draw_centered_text(stdscr, 13,
                                   "AVISO: no se pudo guardar el archivo de records.",
                                   CP_WARN, A_BOLD);

            snprintf(line, sizeof(line),
                     "Records: partidas %d  |  1v1 %d-%d  |  vs IA %d-%d",
                     records->matches_played,
                     records->pvp_p1_wins, records->pvp_p2_wins,
                     records->human_vs_ai_wins, records->ai_wins);
            draw_centered_text(stdscr, 15, line, CP_TEXT, A_NORMAL);

            draw_centered_text(stdscr, rows - 3,
                               "ENTER / R : REVANCHA      M / ESC : MENU PRINCIPAL",
                               CP_ACCENT, A_BOLD);

            refresh();
            dirty = 0;
            last_rows = rows;
            last_cols = cols;
        }

        timeout(200);
        ch = getch();
        timeout(-1);

        if (ch == ERR)
            continue;

        if (ch == KEY_RESIZE)
        {
            clearok(curscr, TRUE);
            dirty = 1;
            continue;
        }

        if (is_enter_key(ch) || ch == 'r' || ch == 'R')
            return VICTORY_REPLAY;

        if (ch == 'm' || ch == 'M' || ch == 27)
            return VICTORY_MENU;
    }
}

/* ------------------------------------------------------------------------- */
/* Menu principal                                                            */
/* ------------------------------------------------------------------------- */

static void draw_main_menu_banner(void)
{
    static const char *banner[5] =
    {
        "  PPPP   IIIII  N   N  GGGG     PPPP    OOO   N   N  GGGG ",
        "  P   P    I    NN  N  G        P   P  O   O  NN  N  G    ",
        "  PPPP     I    N N N  G  GG     PPPP   O   O  N N N  G  GG",
        "  P        I    N  N N  G   G    P      O   O  N  N N  G   G",
        "  P      IIIII  N   N  GGGG      P       OOO   N   N  GGGG "
    };
    int rows;
    int cols;
    int start_y;
    int i;

    getmaxyx(stdscr, rows, cols);
    (void)cols;
    start_y = 2;
    if (rows < 28)
        start_y = 1;

    for (i = 0; i < 5; i++)
    {
        if (start_y + i < rows)
            draw_centered_text(stdscr, start_y + i, banner[i],
                               CP_TITLE, A_BOLD);
    }

    if (start_y + 6 < rows)
        draw_centered_text(stdscr, start_y + 6,
                           "PRIMERO A 10 PUNTOS   |   PDCURSES EDITION",
                           CP_ACCENT, A_BOLD);
}

static MenuAction show_main_menu(Difficulty *difficulty, const Records *records)
{
    int selected = 0;
    int dirty = 1;
    int last_rows = -1;
    int last_cols = -1;
    char labels[5][96];

    for (;;)
    {
        int rows;
        int cols;
        int ch;
        int i;
        int panel_h = 13;
        int panel_w = 64;
        int panel_y;
        int panel_x;
        int banner_y;
        WINDOW *panel;

        if (sync_terminal_size())
            dirty = 1;

        getmaxyx(stdscr, rows, cols);

        if (rows < GAME_MIN_ROWS || cols < GAME_MIN_COLS)
        {
            draw_too_small_screen();
            timeout(200);
            ch = getch();
            timeout(-1);
            if (ch == 27)
                return MENU_EXIT;
            continue;
        }

        snprintf(labels[0], sizeof(labels[0]), "JUGAR 1 VS 1");
        snprintf(labels[1], sizeof(labels[1]), "JUGAR CONTRA LA IA");
        snprintf(labels[2], sizeof(labels[2]),
                 "CONFIGURAR DIFICULTAD  [%s]", difficulty_name(*difficulty));
        snprintf(labels[3], sizeof(labels[3]), "VER RECORD DE VICTORIAS");
        snprintf(labels[4], sizeof(labels[4]), "SALIR");

        if (panel_w > cols - 4)
            panel_w = cols - 4;
        if (panel_h > rows - 6)
            panel_h = rows - 6;

        banner_y = 2;
        if (rows < 28)
            banner_y = 1;

        panel_y = banner_y + 8;
        if (panel_y + panel_h > rows - 2)
            panel_y = rows - 2 - panel_h;
        if (panel_y < banner_y + 7)
            panel_y = banner_y + 7;

        panel_x = (cols - panel_w) / 2;

        if (dirty || rows != last_rows || cols != last_cols)
        {
            erase();
            wattrset(stdscr, COLOR_PAIR(CP_BORDER));
            box(stdscr, 0, 0);

            draw_main_menu_banner();

            draw_centered_text(stdscr, banner_y + 7,
                               "SELECCIONA UNA OPCION",
                               CP_ACCENT, A_BOLD);

            draw_centered_text(stdscr, rows - 2,
                               "FLECHAS / W,S: NAVEGAR    ENTER: ELEGIR    ESC: SALIR",
                               CP_ACCENT, A_BOLD);

            wnoutrefresh(stdscr);

            panel = newwin(panel_h, panel_w, panel_y, panel_x);
            if (panel != NULL)
            {
                wbkgd(panel, COLOR_PAIR(CP_DEFAULT));
                werase(panel);
                wattrset(panel, COLOR_PAIR(CP_BORDER));
                box(panel, 0, 0);

                draw_centered_text(panel, 1, "MENU PRINCIPAL",
                                   CP_TITLE, A_BOLD);

                for (i = 0; i < 5; i++)
                {
                    int item_row = 3 + i;
                    int item_width = panel_w - 6;
                    int x;
                    int pair;
                    int attr;
                    char entry[128];

                    if (item_row >= panel_h - 1)
                        break;

                    pair = (i == selected) ? CP_SELECTED : CP_TEXT;
                    attr = (i == selected) ? A_BOLD : A_NORMAL;

                    wattrset(panel, COLOR_PAIR(pair) | (chtype)attr);
                    for (x = 3; x < 3 + item_width; x++)
                        mvwaddch(panel, item_row, x, ' ');

                    snprintf(entry, sizeof(entry), "%c %d. %.100s",
                             (i == selected) ? '>' : ' ',
                             i + 1, labels[i]);
                    mvwaddnstr(panel, item_row, 3, entry, item_width);
                }

                if (panel_h > 10)
                {
                    char info[160];
                    snprintf(info, sizeof(info),
                             "Dificultad actual: %s", difficulty_name(*difficulty));
                    draw_centered_text(panel, panel_h - 3, info,
                                       CP_ACCENT, A_BOLD);
                }

                if (panel_h > 11)
                {
                    char stats[180];
                    snprintf(stats, sizeof(stats),
                             "1v1 %d-%d  |  IA %d-%d  |  Partidas %d",
                             records->pvp_p1_wins, records->pvp_p2_wins,
                             records->human_vs_ai_wins, records->ai_wins,
                             records->matches_played);
                    draw_centered_text(panel, panel_h - 2, stats,
                                       CP_TEXT, A_NORMAL);
                }

                wnoutrefresh(panel);
            }

            doupdate();
            if (panel != NULL)
                delwin(panel);

            dirty = 0;
            last_rows = rows;
            last_cols = cols;
        }

        timeout(200);
        ch = getch();
        timeout(-1);

        if (ch == ERR)
            continue;

        if (ch == KEY_RESIZE)
        {
            clearok(curscr, TRUE);
            dirty = 1;
            continue;
        }

        if (ch == KEY_UP || ch == 'w' || ch == 'W')
        {
            selected--;
            if (selected < 0)
                selected = 4;
            dirty = 1;
            continue;
        }

        if (ch == KEY_DOWN || ch == 's' || ch == 'S')
        {
            selected++;
            if (selected > 4)
                selected = 0;
            dirty = 1;
            continue;
        }

        if (is_enter_key(ch) || ch == ' ')
        {
            switch (selected)
            {
                case 0:
                    return MENU_PLAY_PVP;
                case 1:
                    return MENU_PLAY_AI;
                case 2:
                    show_difficulty_screen(difficulty);
                    dirty = 1;
                    break;
                case 3:
                    show_records_screen(records);
                    dirty = 1;
                    break;
                case 4:
                default:
                    return MENU_EXIT;
            }
            continue;
        }

        if (ch >= '1' && ch <= '5')
        {
            selected = ch - '1';
            dirty = 1;

            if (ch == '1')
                return MENU_PLAY_PVP;
            if (ch == '2')
                return MENU_PLAY_AI;
            if (ch == '3')
            {
                show_difficulty_screen(difficulty);
                dirty = 1;
            }
            if (ch == '4')
            {
                show_records_screen(records);
                dirty = 1;
            }
            if (ch == '5')
                return MENU_EXIT;
            continue;
        }

        if (ch == 27)
            return MENU_EXIT;
    }
}

static int show_difficulty_screen(Difficulty *difficulty)
{
    int selected = (int)(*difficulty);
    int dirty = 1;
    int last_rows = -1;
    int last_cols = -1;

    for (;;)
    {
        int rows;
        int cols;
        int ch;
        int i;
        int panel_h = 15;
        int panel_w = 66;
        int panel_y;
        int panel_x;
        WINDOW *panel;

        if (sync_terminal_size())
            dirty = 1;

        getmaxyx(stdscr, rows, cols);

        if (rows < GAME_MIN_ROWS || cols < GAME_MIN_COLS)
        {
            draw_too_small_screen();
            timeout(200);
            ch = getch();
            timeout(-1);
            if (ch == 27)
                return 0;
            continue;
        }

        if (panel_w > cols - 4)
            panel_w = cols - 4;
        if (panel_h > rows - 6)
            panel_h = rows - 6;

        panel_x = (cols - panel_w) / 2;
        panel_y = (rows - panel_h) / 2;

        if (dirty || rows != last_rows || cols != last_cols)
        {
            erase();
            wattrset(stdscr, COLOR_PAIR(CP_BORDER));
            box(stdscr, 0, 0);

            draw_centered_text(stdscr, 1, "DIFICULTAD DE LA IA",
                               CP_TITLE, A_BOLD);
            draw_centered_text(stdscr, 2,
                               "Elige el nivel del oponente automatico.",
                               CP_TEXT, A_NORMAL);

            wnoutrefresh(stdscr);

            panel = newwin(panel_h, panel_w, panel_y, panel_x);
            if (panel != NULL)
            {
                wbkgd(panel, COLOR_PAIR(CP_DEFAULT));
                werase(panel);
                wattrset(panel, COLOR_PAIR(CP_BORDER));
                box(panel, 0, 0);

                for (i = 0; i < 3; i++)
                {
                    int item_row = 2 + i * 3;
                    int item_width = panel_w - 6;
                    int x;
                    int pair = (i == selected) ? CP_SELECTED : CP_TEXT;
                    int attr = (i == selected) ? A_BOLD : A_NORMAL;
                    char entry[128];

                    wattrset(panel, COLOR_PAIR(pair) | (chtype)attr);
                    for (x = 3; x < 3 + item_width; x++)
                        mvwaddch(panel, item_row, x, ' ');

                    snprintf(entry, sizeof(entry), "%c %s",
                             (i == selected) ? '>' : ' ',
                             AI_PROFILES[i].name);
                    mvwaddnstr(panel, item_row, 3, entry, item_width);

                    draw_centered_text(panel, item_row + 1,
                                       difficulty_description((Difficulty)i),
                                       CP_TEXT, A_NORMAL);
                }

                draw_centered_text(panel, panel_h - 2,
                                   "ENTER: ACEPTAR    ESC: CANCELAR",
                                   CP_ACCENT, A_BOLD);

                wnoutrefresh(panel);
            }

            doupdate();
            if (panel != NULL)
                delwin(panel);

            dirty = 0;
            last_rows = rows;
            last_cols = cols;
        }

        timeout(200);
        ch = getch();
        timeout(-1);

        if (ch == ERR)
            continue;

        if (ch == KEY_RESIZE)
        {
            clearok(curscr, TRUE);
            dirty = 1;
            continue;
        }

        if (ch == KEY_UP || ch == 'w' || ch == 'W')
        {
            selected--;
            if (selected < 0)
                selected = 2;
            dirty = 1;
            continue;
        }

        if (ch == KEY_DOWN || ch == 's' || ch == 'S')
        {
            selected++;
            if (selected > 2)
                selected = 0;
            dirty = 1;
            continue;
        }

        if (ch >= '1' && ch <= '3')
        {
            *difficulty = (Difficulty)(ch - '1');
            return 1;
        }

        if (is_enter_key(ch) || ch == ' ')
        {
            *difficulty = (Difficulty)selected;
            return 1;
        }

        if (ch == 27)
            return 0;
    }
}

static void show_records_screen(const Records *records)
{
    int dirty = 1;
    int last_rows = -1;
    int last_cols = -1;

    for (;;)
    {
        int rows;
        int cols;
        int ch;
        int panel_h = 17;
        int panel_w = 66;
        int panel_y;
        int panel_x;
        char line[160];
        WINDOW *panel;

        if (sync_terminal_size())
            dirty = 1;

        getmaxyx(stdscr, rows, cols);

        if (rows < GAME_MIN_ROWS || cols < GAME_MIN_COLS)
        {
            draw_too_small_screen();
            timeout(200);
            ch = getch();
            timeout(-1);
            if (ch == 27)
                return;
            continue;
        }

        if (panel_w > cols - 4)
            panel_w = cols - 4;
        if (panel_h > rows - 6)
            panel_h = rows - 6;

        panel_x = (cols - panel_w) / 2;
        panel_y = (rows - panel_h) / 2;

        if (dirty || rows != last_rows || cols != last_cols)
        {
            erase();
            wattrset(stdscr, COLOR_PAIR(CP_BORDER));
            box(stdscr, 0, 0);

            draw_centered_text(stdscr, 1, "RECORD DE VICTORIAS",
                               CP_TITLE, A_BOLD);

            wnoutrefresh(stdscr);

            panel = newwin(panel_h, panel_w, panel_y, panel_x);
            if (panel != NULL)
            {
                wbkgd(panel, COLOR_PAIR(CP_DEFAULT));
                werase(panel);
                wattrset(panel, COLOR_PAIR(CP_BORDER));
                box(panel, 0, 0);

                draw_centered_text(panel, 1, "ESTADISTICAS GUARDADAS",
                                   CP_ACCENT, A_BOLD);

                snprintf(line, sizeof(line), "Partidas jugadas: %d",
                         records->matches_played);
                draw_centered_text(panel, 3, line, CP_TEXT, A_BOLD);

                snprintf(line, sizeof(line), "1 VS 1:   J1 %d  -  %d J2",
                         records->pvp_p1_wins, records->pvp_p2_wins);
                draw_centered_text(panel, 5, line, CP_P1, A_BOLD);

                snprintf(line, sizeof(line), "HUMANO VS IA:   H %d  -  %d IA",
                         records->human_vs_ai_wins, records->ai_wins);
                draw_centered_text(panel, 7, line, CP_P2, A_BOLD);

                snprintf(line, sizeof(line), "Puntos totales:   J1 %d  -  %d J2",
                         records->total_points_p1, records->total_points_p2);
                draw_centered_text(panel, 9, line, CP_TEXT, A_NORMAL);

                draw_centered_text(panel, 11,
                                   "El archivo se guarda en records/records.txt",
                                   CP_ACCENT, A_NORMAL);
                draw_centered_text(panel, 13,
                                   "ENTER / ESC : VOLVER AL MENU",
                                   CP_ACCENT, A_BOLD);

                wnoutrefresh(panel);
            }

            doupdate();
            if (panel != NULL)
                delwin(panel);

            dirty = 0;
            last_rows = rows;
            last_cols = cols;
        }

        timeout(200);
        ch = getch();
        timeout(-1);

        if (ch == ERR)
            continue;

        if (ch == KEY_RESIZE)
        {
            clearok(curscr, TRUE);
            dirty = 1;
            continue;
        }

        if (is_enter_key(ch) || ch == 27 || ch == ' ')
            return;
    }
}

/* ------------------------------------------------------------------------- */
/* main                                                                      */
/* ------------------------------------------------------------------------- */

int main(void)
{
    Records records;
    Difficulty difficulty = DIFF_NORMAL;
    int exit_program = 0;

    srand((unsigned int)time(NULL));
    init_records_path();
    load_records(&records);

    if (!init_pdcurses())
        return 1;

    init_colors();

    while (!exit_program)
    {
        MenuAction action = show_main_menu(&difficulty, &records);

        if (action == MENU_EXIT)
            break;

        {
            GameMode mode = (action == MENU_PLAY_AI) ? MODE_AI : MODE_PVP;
            int back_to_menu = 0;

            while (!back_to_menu && !exit_program)
            {
                Game game;
                MatchOutcome outcome;
                int save_ok;
                VictoryChoice victory_choice;

                init_game(&game, mode, difficulty);
                outcome = run_match(&game);

                if (outcome == MATCH_EXIT)
                {
                    exit_program = 1;
                    break;
                }

                if (outcome == MATCH_MENU)
                    break;

                update_records(&records, &game);
                save_ok = save_records(&records);

                victory_choice = show_victory_screen(&game, &records, save_ok);

                if (victory_choice == VICTORY_MENU)
                    back_to_menu = 1;
            }
        }
    }

    shutdown_pdcurses();
    return 0;
}
