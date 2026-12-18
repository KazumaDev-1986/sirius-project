#include "include/config.h"
#include "include/event_handler.h"
#include "include/game_object.h"
#include "include/map.h"
#include "include/rl/raylib.h"
#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SIRIUS_MAX_LINE_SIZE 256

// *************************************
// Static functions declarated.
// *************************************
static bool load_map(Map *const map, const char *file_name);

// *************************************
// Public functions implemented.
// *************************************
Result map_create(const char *file_name) {
    Result result = {};
    Map *map = MemAlloc(sizeof(*map));
    if (!map) {
        TraceLog(LOG_ERROR, "[Map] Error to create Map.");
        return result;
    }

    *map = (Map){};
    bool loaded = load_map(map, file_name);
    if (!loaded) {
        TraceLog(LOG_ERROR, "[Map] Error to create MapCellType.");
        MemFree(map);
        return result;
    }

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

bool map_is_walkable(const Map *const map, Vector2 position) {
    if (!map) {
        return false;
    }

    if ((position.x < 0 || position.x >= map->width) ||
        (position.y < 0 || position.y >= map->height)) {
        return false;
    }

    float radius = SIRIUS_PLAYER_COLLISION_RADIUS;
    int cell_x_start = (int)floorf(position.x - radius);
    int cell_x_end = (int)floorf(position.x + radius);
    int cell_y_start = (int)floorf(position.y - radius);
    int cell_y_end = (int)floorf(position.y + radius);

    for (int cell_y = cell_y_start; cell_y <= cell_y_end; ++cell_y) {
        for (int cell_x = cell_x_start; cell_x <= cell_x_end; ++cell_x) {
            if (cell_x < 0 || cell_x >= (int)map->width || cell_y < 0 ||
                cell_y >= (int)map->height) {
                return false;
            }

            if (map->cells[cell_y * map->width + cell_x] != MAP_CELL_TYPE_GROUND) {
                return false;
            }
        }
    }

    return true;
}

// *************************************
// Static functions implemented.
// *************************************
static bool load_map(Map *const map, const char *file_name) {
    FILE *file = fopen(file_name, "r");
    if (!file) {
        TraceLog(LOG_ERROR, "[MAP] Error to load file: %s", file_name);
        return false;
    }

    char line[SIRIUS_MAX_LINE_SIZE];
    bool has_error = false;
    bool has_player_spawn = false;

    while (fgets(line, sizeof(line), file)) {
        size_t length = strlen(line);
        bool has_newline = length > 0 && line[length - 1] == '\n';
        if (has_newline) {
            --length;
        }

        if (length == 0) {
            continue;
        }

        if (map->width > 0 && map->width != length) {
            has_error = true;
            break;
        }

        map->width = length;

        MapCellType *cells =
            MemRealloc(map->cells, (map->height + 1) * map->width * sizeof(*cells));
        if (!cells) {
            has_error = true;
            break;
        }

        map->cells = cells;

        for (size_t j = 0; j < map->width; ++j) {
            MapCellType tile = (MapCellType)line[j];

            if (tile == MAP_CELL_TYPE_PROP_BARREL) {
                GameObjectData data = {};
                data.type = GAME_OBJECT_TYPE_BARREL;
                data.position = (Vector2){(float)j + 0.5f, (float)map->height + 0.5f};
                event_handler_emit(EVENT_TYPE_GAME_OBJECT_CREATE, &data);
                tile = MAP_CELL_TYPE_GROUND;

            } else if (tile == MAP_CELL_TYPE_PLAYER_SPAWN) {
                has_player_spawn = true;
                map->player_spawn = (Vector2){j, map->height};
                tile = MAP_CELL_TYPE_GROUND;
            }

            map->cells[map->height * map->width + j] = tile;
        }

        ++map->height;
    }

    fclose(file);
    if (has_error || !has_player_spawn) {
        TraceLog(LOG_ERROR, "[MAP] Error to load file: %s", file_name);
        MemFree(map->cells);
        map->cells = nullptr;
        return false;
    }

    return true;
}
