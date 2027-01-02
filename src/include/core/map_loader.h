#ifndef CORE_MAP_LOADER_H
#define CORE_MAP_LOADER_H

#include "include/core/tile.h"

#define CORE_MAX_STRING_SIZE 256

typedef struct {
    char name[CORE_MAX_STRING_SIZE];
    char version[CORE_MAX_STRING_SIZE];
    float unit;
    float step;

} Meta;

typedef struct {
    float x;
    float y;
    float z;
    float yaw;
    int sector_id;

} Spawn;

typedef struct {
    float x;
    float z;
    float ceiling;
    float floor;
    int id;
    int width;
    int height;
    Tile *tiles;

} Sector;

typedef struct {
    Meta meta;
    Spawn spawn;
    Sector *sectors;
    int sectors_count;

} Map;

#if defined(__cplusplus)
extern "C" {
#endif

Map *map_load(const char *file_path);
void map_unload(Map **map_ptr);

#if defined(__cplusplus)
}
#endif

#endif // CORE_MAP_LOADER_H
