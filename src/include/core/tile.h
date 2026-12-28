#ifndef SIRIUS_TILE_H
#define SIRIUS_TILE_H

typedef enum {
    TILE_WALL = 0,
    TILE_FLOOR,
    TILE_CEILING,

} TileType;

typedef struct {
    unsigned int id;
    TileType type;
    bool visible;

} Tile;

#endif // SIRIUS_TILE_H
