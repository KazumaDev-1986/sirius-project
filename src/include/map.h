#ifndef SIRIUS_MAP_H
#define SIRIUS_MAP_H

#include "include/rl/raylib.h"
#include "include/utils.h"

typedef enum {
    MAP_TILE_WALL,
    MAP_TILE_FLOOR,
    MAP_TILE_PROP,
    MAP_TILE_CEILING,

} MapTileType;

typedef struct {
    unsigned int id;
    MapTileType type;
    char chr;
    bool visible;

} Tile;

typedef struct {
    unsigned int width;
    unsigned int height;
    Tile *tiles;
    Vector2 player_spawn;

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
