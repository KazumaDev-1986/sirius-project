#include "include/game.h"

int main(void) {
    Result result = game_create();
    if (!result.ok) {
        return 1;
    }

    Game *game = result.data;
    game_run(game);
    game_destroy(&game);

    return 0;
}
