#include "game.h"
#include "interface.h"

int main(void) {
    Game game;
    game_init(&game);

    if (ui_init() != 0) {
        return 1;
    }

    int running = 1;
    while (running) {
        UiAction action = ui_run_main_menu(&game);
        if (action == UI_ACTION_QUIT) {
            running = 0;
            break;
        }
        if (action == UI_ACTION_NEW_GAME) {
            UiAction game_action = ui_run_game(&game);
            if (game_action == UI_ACTION_QUIT) {
                running = 0;
                break;
            }
            /* BACK_TO_MENU loops back */
        }
    }

    ui_shutdown();
    return 0;
}
