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

// *************************************
// Static Data declarated.
// *************************************
static const MapCellType player_spawn_marker = '@';
static const MapCellType door_jamb_marker = 'c';

static const MapCellType floor_markers[SIRIUS_FLOOR_TEXTURE_COUNT] = {
    '0', '1', '2', '3', '4', '5', '6', '7', '8', '9',
};

static const MapCellType wall_markers[SIRIUS_WALL_TEXTURE_COUNT] = {
    'a', 'b', 'c', 'd', 'e', 'f', 'g', 'h', 'i', 'j', 'k', 'l', 'm',
    'n', 'o', 'p', 'q', 'r', 's', 't', 'u', 'v', 'w', 'x', 'y', 'z',
};

static const MapCellType door_markers[SIRIUS_DOOR_TEXTURE_COUNT] = {
    'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H', 'I', 'J', 'K', 'L', 'M',
    'N', 'O', 'P', 'Q', 'R', 'S', 'T', 'U', 'V', 'W', 'X', 'Y', 'Z',
};

static const MapCellType prop_markers[SIRIUS_PROP_TEXTURE_COUNT] = {
    '(', ')', '[', ']', '{', '}', '"', '\'',
};

// *************************************
// Static functions declarated.
// *************************************
static bool load_map(Map *const map, const char *file_name);
static bool map_cell_is_solid(MapCellType cell);
static int map_marker_tile(const MapCellType *markers, unsigned int count, MapCellType cell);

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

    if ((*map_ptr)->doors) {
        MemFree((*map_ptr)->doors);
        (*map_ptr)->doors = nullptr;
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

            MapCellType cell = map->cells[cell_y * map->width + cell_x];
            bool passable =
                map_cell_is_floor(cell) ||
                (map_cell_is_door(cell) && map->doors[cell_y * map->width + cell_x].open >= 1.0f);
            if (!passable) {
                return false;
            }
        }
    }

    return true;
}

void map_update(Map *const map) {
    if (!map) {
        return;
    }

    unsigned int cell_count = map->width * map->height;
    for (unsigned int i = 0; i < cell_count; ++i) {
        Door *door = &map->doors[i];

        if (door->opening) {
            door->open += SIRIUS_DOOR_OPEN_SPEED;
            if (door->open >= 1.0f) {
                door->open = 1.0f;
                door->opening = false;
            }

        } else if (door->closing) {
            door->open -= SIRIUS_DOOR_OPEN_SPEED;
            if (door->open <= 0.0f) {
                door->open = 0.0f;
                door->closing = false;
            }
        }
    }
}

void map_toggle_door(Map *const map, unsigned int cell_x, unsigned int cell_y) {
    if (!map || cell_x >= map->width || cell_y >= map->height) {
        return;
    }

    unsigned int index = cell_y * map->width + cell_x;
    if (!map_cell_is_door(map->cells[index])) {
        return;
    }

    Door *door = &map->doors[index];
    if (door->opening) {
        door->opening = false;
        door->closing = true;

    } else if (door->closing) {
        door->closing = false;
        door->opening = true;

    } else if (door->open >= 1.0f) {
        door->closing = true;

    } else {
        door->opening = true;
    }
}

float map_door_open(const Map *const map, unsigned int cell_x, unsigned int cell_y) {
    if (!map || cell_x >= map->width || cell_y >= map->height) {
        return 0.0f;
    }

    unsigned int index = cell_y * map->width + cell_x;
    if (!map_cell_is_door(map->cells[index])) {
        return 0.0f;
    }

    return map->doors[index].open;
}

bool map_cell_is_floor(MapCellType cell) {
    return map_floor_tile(cell) >= 0;
}

bool map_cell_is_wall(MapCellType cell) {
    return map_wall_tile(cell) >= 0;
}

bool map_cell_is_door(MapCellType cell) {
    return map_door_tile(cell) >= 0;
}

int map_floor_tile(MapCellType cell) {
    return map_marker_tile(floor_markers, SIRIUS_FLOOR_TEXTURE_COUNT, cell);
}

int map_wall_tile(MapCellType cell) {
    return map_marker_tile(wall_markers, SIRIUS_WALL_TEXTURE_COUNT, cell);
}

int map_door_tile(MapCellType cell) {
    return map_marker_tile(door_markers, SIRIUS_DOOR_TEXTURE_COUNT, cell);
}

int map_door_jamb_tile(void) {
    return map_wall_tile(door_jamb_marker);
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
            MapCellType tile = line[j];

            unsigned int prop_tile = SIRIUS_PROP_TEXTURE_COUNT;
            for (unsigned int k = 0; k < SIRIUS_PROP_TEXTURE_COUNT; ++k) {
                if (tile == prop_markers[k]) {
                    prop_tile = k;
                    break;
                }
            }

            if (prop_tile != SIRIUS_PROP_TEXTURE_COUNT) {
                GameObjectData data = {};
                data.type = (prop_tile == 0) ? GAME_OBJECT_TYPE_BARREL : GAME_OBJECT_TYPE_PROP;
                data.prop = prop_tile;
                data.position = (Vector2){(float)j + 0.5f, (float)map->height + 0.5f};
                event_handler_emit(EVENT_TYPE_GAME_OBJECT_CREATE, &data);
                tile = '0';

            } else if (tile == player_spawn_marker) {
                has_player_spawn = true;
                map->player_spawn = (Vector2){j, map->height};
                tile = '0';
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

    unsigned int cell_count = map->width * map->height;
    map->doors = MemAlloc(sizeof(*map->doors) * cell_count);
    if (!map->doors) {
        TraceLog(LOG_ERROR, "[MAP] Error to allocate doors.");
        MemFree(map->cells);
        map->cells = nullptr;
        return false;
    }

    for (unsigned int i = 0; i < cell_count; ++i) {
        map->doors[i] = (Door){};
    }

    for (unsigned int y = 0; y < map->height; ++y) {
        for (unsigned int x = 0; x < map->width; ++x) {
            if (!map_cell_is_door(map->cells[y * map->width + x])) {
                continue;
            }

            bool solid_up = (y > 0) && map_cell_is_solid(map->cells[(y - 1) * map->width + x]);
            bool solid_down =
                (y + 1 < map->height) && map_cell_is_solid(map->cells[(y + 1) * map->width + x]);

            Door *door = &map->doors[y * map->width + x];
            door->axis = (solid_up && solid_down) ? DOOR_AXIS_X : DOOR_AXIS_Y;
        }
    }

    return true;
}

static bool map_cell_is_solid(MapCellType cell) {
    return map_cell_is_wall(cell) || map_cell_is_door(cell);
}

static int map_marker_tile(const MapCellType *markers, unsigned int count, MapCellType cell) {
    for (unsigned int i = 0; i < count; ++i) {
        if (markers[i] == cell) {
            return (int)i;
        }
    }

    return -1;
}
