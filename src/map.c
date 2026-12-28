#include "include/map.h"
#include "include/resource_manager.h"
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
static const char *map_prop_sprites = "ab";

// *************************************
// Static functions declarated.
// *************************************
static bool load_map(Map *const map, const char *file_name);
static int find_char_index(const char *str, char c);
static bool map_sprite_add(Map *const map, const AtlasTexture *const atlas, unsigned int frame,
                           Vector2 position);
static void map_sprites_destroy(Map *const map);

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

    map_sprites_destroy(*map_ptr);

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
    const AtlasTexture *prop_atlas = nullptr;

    while (!has_error && fgets(line, sizeof(line), file)) {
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
            Tile *tile = &map->tiles[tile_index];
            tile->id = 0;
            tile->type = TILE_FLOOR;
            tile->visible = true;

            // TODO: Improve this code.
            int wall_index = find_char_index(map_wall_tiles, chr);
            int floor_index = find_char_index(map_floor_tiles, chr);
            int prop_index = find_char_index(map_prop_sprites, chr);

            if (wall_index != -1) {
                tile->id = wall_index;
                tile->type = TILE_WALL;
                tile->visible = (chr != map_wall_tiles[0]);
            } else if (floor_index != -1) {
                tile->id = floor_index;
            }

            if (prop_index != -1) {
                if (!prop_atlas) {
                    prop_atlas = resource_manager_get_atlas(ATLAS_TEXTURE_PROP);
                }
                Vector2 sprite_position = {(float)j + 0.5f, (float)map->height + 0.5f};
                if (!prop_atlas ||
                    !map_sprite_add(map, prop_atlas, (unsigned int)prop_index, sprite_position)) {
                    has_error = true;
                    break;
                }
            }
        }
        ++map->height;
    }

    fclose(file);
    if (has_error || !has_player_spawn) {
        TraceLog(LOG_ERROR, "[MAP] Error to load file: %s", file_name);
        MemFree(map->tiles);
        map->tiles = nullptr;
        map_sprites_destroy(map);
        return false;
    }

    return true;
}

static bool map_sprite_add(Map *const map, const AtlasTexture *const atlas, unsigned int frame,
                           Vector2 position) {
    Sprite *sprites = MemRealloc(map->sprites, (map->sprites_count + 1) * sizeof(*sprites));
    if (!sprites) {
        return false;
    }
    map->sprites = sprites;

    Sprite *sprite = &map->sprites[map->sprites_count];
    if (!sprite_init(sprite, atlas, position, 0.5f, -0.25f)) {
        return false;
    }

    if (!sprite_add_animation(sprite, &frame, 1, 0.0f, true)) {
        sprite_deinit(sprite);
        return false;
    }

    ++map->sprites_count;
    return true;
}

static void map_sprites_destroy(Map *const map) {
    if (!map) {
        return;
    }

    if (map->sprites) {
        for (unsigned int i = 0; i < map->sprites_count; ++i) {
            sprite_deinit(&map->sprites[i]);
        }
        MemFree(map->sprites);
        map->sprites = nullptr;
    }

    map->sprites_count = 0;
}

static int find_char_index(const char *str, char c) {
    if (c == '\0') {
        return -1;
    }

    const char *str_ptr = strchr(str, c);
    return str_ptr ? (int)(str_ptr - str) : -1;
}
