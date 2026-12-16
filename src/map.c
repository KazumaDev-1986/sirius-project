#include "include/map.h"
#include "include/rl/raylib.h"

// *************************************
// Static data declarated.
// *************************************
// TODO: Remove
static const char *data[] = {
    "####################", "#........#.........#", "#........#.........#", "#.................#",
    "#........#.........#", "#........#.........#", "##########....#....#", "#........#....#....#",
    "#.................#",  "#........#....#....#", "#........#.........#", "####################"};

// *************************************
// Static functions declarated.
// *************************************

// *************************************
// Public functions implemented.
// *************************************
Result map_create([[maybe_unused]] const char *filename) {
    // TODO: Remove width and height
    unsigned int width = 20;
    unsigned int height = 12;

    Result result = {};
    Map *map = MemAlloc(sizeof(*map));
    if (!map) {
        TraceLog(LOG_ERROR, "[Map] Error to create Map.");
        return result;
    }

    unsigned int size = width * height;
    MapCellType *cells = MemAlloc(sizeof(*cells) * size);
    if (!cells) {
        TraceLog(LOG_ERROR, "[Map] Error to create MapCellType.");
        MemFree(map);
        return result;
    }

    // for (unsigned int i = 0; i < size; ++i) {
    //     cells[i] = MAP_CELL_TYPE_UNDEFINED;
    // }
    for (unsigned int i = 0; i < height; ++i) {
        for (unsigned int j = 0; j < width; ++j) {
            unsigned int index = i * width + j;
            cells[index] = data[i][j];
        }
    }

    map->width = width;
    map->height = height;
    map->cells = cells;

    result.data = map;
    result.ok = true;

#if defined(SIRIUS_DEBUG)
    TraceLog(LOG_DEBUG, "[Map] Map pointer created successfully.");
#endif
    return result;
}

void map_destroy(Map **map_ptr) {
    if (!map_ptr || !(*map_ptr)) {
        return;
    }

    if ((*map_ptr)->cells) {
        MemFree((*map_ptr)->cells);
        (*map_ptr)->cells = nullptr;
    }

    MemFree((*map_ptr));
    (*map_ptr) = nullptr;

#if defined(SIRIUS_DEBUG)
    TraceLog(LOG_DEBUG, "[Map] Map pointer destroyed successfully.");
#endif
}

// *************************************
// Static functions implemented.
// *************************************
