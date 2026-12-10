#ifndef INTERFACE_H
#define INTERFACE_H

#include "game.h"

typedef enum {
    UI_ACTION_NONE = 0,
    UI_ACTION_NEW_GAME,
    UI_ACTION_QUIT,
    UI_ACTION_BACK_TO_MENU
} UiAction;

int ui_init(void);
void ui_shutdown(void);

UiAction ui_run_main_menu(Game *g);
UiAction ui_run_game(Game *g);
void ui_show_message(const char *title, const char *msg);

#endif /* INTERFACE_H */
