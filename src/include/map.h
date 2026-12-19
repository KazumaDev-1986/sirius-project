#ifndef SIRIUS_MAP_H
#define SIRIUS_MAP_H

#include "include/rl/raylib.h"
#include "include/utils.h"

typedef char MapCellType;

typedef enum {
    DOOR_AXIS_X = 0,
    DOOR_AXIS_Y = 1,

} DoorAxis;

typedef struct {
    float open;
    bool opening;
    bool closing;
    DoorAxis axis;

} Door;

typedef struct {
    unsigned int width;
    unsigned int height;
    MapCellType *cells;
    Door *doors;
    Vector2 player_spawn;

} Map;

#if defined(__cplusplus)
extern "C" {
#endif
Result map_create(const char *filename);
void map_destroy(Map **map_ptr);
void map_update(Map *const map);
void map_toggle_door(Map *const map, unsigned int cell_x, unsigned int cell_y);
float map_door_open(const Map *const map, unsigned int cell_x, unsigned int cell_y);
bool map_is_walkable(const Map *const map, Vector2 position);
bool map_cell_is_floor(MapCellType cell);
bool map_cell_is_wall(MapCellType cell);
bool map_cell_is_door(MapCellType cell);
int map_floor_tile(MapCellType cell);
int map_wall_tile(MapCellType cell);
int map_door_tile(MapCellType cell);
int map_door_jamb_tile(void);

#if defined(__cplusplus)
}
#endif

#endif // SIRIUS_MAP_H

