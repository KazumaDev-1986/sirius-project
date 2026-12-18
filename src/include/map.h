#ifndef SIRIUS_MAP_H
#define SIRIUS_MAP_H

#include "include/rl/raylib.h"
#include "include/utils.h"

typedef enum {
    MAP_CELL_TYPE_UNDEFINED = '?',
    MAP_CELL_TYPE_WALL = '#',
    MAP_CELL_TYPE_BRICK = '%',
    MAP_CELL_TYPE_GROUND = '.',
    MAP_CELL_TYPE_PLAYER_SPAWN = 'P',
    MAP_CELL_TYPE_PROP_BARREL = 'B',
} MapCellType;

typedef struct {
    unsigned int width;
    unsigned int height;
    MapCellType *cells;
    Vector2 player_spawn;
    
} Map;

#if defined(__cplusplus)
extern "C" {
#endif
Result map_create(const char *filename);
void map_destroy(Map **map_ptr);
bool map_is_walkable(const Map *const map, Vector2 position);

#if defined(__cplusplus)
}
#endif

#endif // SIRIUS_MAP_H

