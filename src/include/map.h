#ifndef SIRIUS_MAP_H
#define SIRIUS_MAP_H

#include "include/utils.h"

typedef enum {
    MAP_CELL_TYPE_UNDEFINED = '?',
    MAP_CELL_TYPE_WALL = '#',
    MAP_CELL_TYPE_GROUND = '.',
} MapCellType;

typedef struct {
    unsigned int width;
    unsigned int height;
    MapCellType *cells;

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

