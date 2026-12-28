#ifndef SIRIUS_MAP_H
#define SIRIUS_MAP_H

#include "include/core/sprite.h"
#include "include/core/tile.h"
#include "include/rl/raylib.h"
#include "include/utils.h"

typedef struct {
    unsigned int width;
    unsigned int height;
    Vector2 player_spawn;
    Tile *tiles;
    Sprite *sprites;
    unsigned int sprites_count;

} Map;

#if defined(__cplusplus)
extern "C" {
#endif
Result map_create(const char *filename);
void map_destroy(Map **map_ptr);

#if defined(__cplusplus)
}
#endif

#endif // SIRIUS_MAP_H
