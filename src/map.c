#include "include/map.h"
#include "include/rl/raylib.h"
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#define SIRIUS_MAX_LINE_SIZE 256

// *************************************
// Static Data declarated.
// *************************************
static const char map_spawn_tile = '@';
static const char *map_wall_tiles = "-0123456789";
static const char *map_floor_tiles = ".,:;~_";
static const char *map_props_tiles = "abc";

// *************************************
// Static functions declarated.
// *************************************
static bool load_map(Map *const map, const char *file_name);
static int find_char_index(const char *str, char c);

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

    if ((*map_ptr)->tiles) {
        MemFree((*map_ptr)->tiles);
        (*map_ptr)->tiles = nullptr;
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
        bool has_newline = length > 0 && (line[length - 1] == '\n' || line[length - 1] == '\r');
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

        Tile *tiles = MemRealloc(map->tiles, (map->height + 1) * map->width * sizeof(*tiles));
        if (!tiles) {
            has_error = true;
            break;
        }
        map->tiles = tiles;

        for (size_t j = 0; j < map->width; ++j) {
            char chr = line[j];
            if (chr == map_spawn_tile) {
                has_player_spawn = true;
                map->player_spawn = (Vector2){j, map->height};
                chr = map_floor_tiles[0]; // TODO: Modify when we add more floors.
            }

            unsigned int tile_index = map->height * map->width + j;
            map->tiles[tile_index].chr = chr;

            // TODO: Improve this code.
            int wall_index = find_char_index(map_wall_tiles, chr);
            int floor_index = find_char_index(map_floor_tiles, chr);
            int prop_index = find_char_index(map_props_tiles, chr);

            if (wall_index != -1) {
                map->tiles[tile_index].id = wall_index;
                map->tiles[tile_index].type = MAP_TILE_WALL;
                map->tiles[tile_index].visible = (chr == map_wall_tiles[0]) ? false : true;
            }
            if (floor_index != -1) {
                map->tiles[tile_index].id = floor_index;
                map->tiles[tile_index].type = MAP_TILE_FLOOR;
                map->tiles[tile_index].visible = true;
            }
            if (prop_index != -1) {
                map->tiles[tile_index].id = prop_index;
                map->tiles[tile_index].type = MAP_TILE_PROP;
                map->tiles[tile_index].visible = true;
            }
        }
        ++map->height;
    }

    fclose(file);
    if (has_error || !has_player_spawn) {
        TraceLog(LOG_ERROR, "[MAP] Error to load file: %s", file_name);
        MemFree(map->tiles);
        map->tiles = nullptr;
        return false;
    }

    return true;
}

static int find_char_index(const char *str, char c) {
    int index = -1;
    if (c == '\0') {
        return index;
    }

    const char *str_ptr = strchr(str, c);
    if (!str_ptr) {
        return index;
    }

    index = str_ptr - str;

    return index;
}
