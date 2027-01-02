#ifndef CORE_TILE_H
#define CORE_TILE_H

typedef enum {
    TILE_FLOOR = '.',
    TILE_WALL = '#',
    TILE_WALL_HIDE = 'H',

} Tile;

#if defined(__cplusplus)
extern "C" {
#endif

static inline bool is_tile_valid(Tile tile) {
    switch (tile) {
        case TILE_FLOOR:
        case TILE_WALL:
            return true;
        default:
            return false;
    }
}

#if defined(__cplusplus)
}
#endif

#endif // CORE_TILE_H
