#include "include/game.h"
#include <stdlib.h>

int main(void) {
    int exit_code = EXIT_FAILURE;

    Result result = game_create();
    if (!result.ok) {
        return exit_code;
    }

    Game *game = result.data;
    if (game_run(game)) {
        exit_code = EXIT_SUCCESS;
    }

    game_destroy(&game);

    return exit_code;
}
