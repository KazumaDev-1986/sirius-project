#include "include/resource_manager.h"
#include "include/config.h"
#include "include/rl/raylib.h"
#include <string.h>

// *************************************
// Static data declarated.
// *************************************
static ResourceManager *manager = nullptr;

// *************************************
// Static functions declarated.
// *************************************
static bool load_texture(const char *file_name, TextureAtlas *texture_atlas,
                         unsigned int tile_count);

// *************************************
// Public functions implemented.
// *************************************
bool resource_manager_init(void) {
    if (manager) {
        return true;
    }

    bool initialized = false;

    manager = MemAlloc(sizeof(*manager));
    if (!manager) {
        TraceLog(LOG_ERROR, "[ResourceManager] Error to create ResourceManager.");
        return initialized;
    }
    *manager = (ResourceManager){};

    if (!load_texture(SIRIUS_WALL_TEXTURES_PATH, &manager->walls, SIRIUS_WALL_TEXTURE_COUNT)) {
        resource_manager_deinit();
        return initialized;
    }

    if (!load_texture(SIRIUS_FLOOR_TEXTURES_PATH, &manager->floors, SIRIUS_FLOOR_TEXTURE_COUNT)) {
        resource_manager_deinit();
        return initialized;
    }

    if (!load_texture(SIRIUS_CEILING_TEXTURES_PATH, &manager->ceilings,
                      SIRIUS_CEILING_TEXTURE_COUNT)) {
        resource_manager_deinit();
        return initialized;
    }

    if (!load_texture(SIRIUS_PROP_TEXTURES_PATH, &manager->props, SIRIUS_PROP_TEXTURE_COUNT)) {
        resource_manager_deinit();
        return initialized;
    }

    if (!load_texture(SIRIUS_DOOR_TEXTURES_PATH, &manager->doors, SIRIUS_DOOR_TEXTURE_COUNT)) {
        resource_manager_deinit();
        return initialized;
    }

    initialized = true;

#if defined(SIRIUS_DEBUG)
    TraceLog(LOG_DEBUG, "[ResourceManager] ResourceManager pointer created successfully.");
#endif

    return initialized;
}

void resource_manager_deinit(void) {
    if (!manager) {
        return;
    }

    TextureAtlas *texture_atlas_list[] = {
        &manager->walls, &manager->floors, &manager->ceilings, &manager->props, &manager->doors,
    };
    unsigned int atlas_count = sizeof(texture_atlas_list) / sizeof(*texture_atlas_list);

    for (unsigned int i = 0; i < atlas_count; ++i) {
        TextureAtlas *texture_atlas = texture_atlas_list[i];
        if (texture_atlas->atlas.id != 0 && texture_atlas->atlas.width != 0) {
            for (unsigned int i = 0; i < texture_atlas->count; ++i) {
                if (texture_atlas->pixels[i]) {
                    UnloadImageColors(texture_atlas->pixels[i]);
                    texture_atlas->pixels[i] = nullptr;
                }
            }

            UnloadTexture(texture_atlas->atlas);

            MemFree(texture_atlas->recs);
            MemFree(texture_atlas->pixels);
            texture_atlas->recs = nullptr;
            texture_atlas->pixels = nullptr;
        }
    }

    MemFree(manager);
    manager = nullptr;

#if defined(SIRIUS_DEBUG)
    TraceLog(LOG_DEBUG, "[ResourceManager] ResourceManager pointer destroyed successfully.");
#endif
}

const ResourceManager *resource_manager_get(void) {
    return manager;
}

const Color *resource_manager_atlas_pixels(const TextureAtlas *const atlas, int tile) {
    if (!atlas || tile < 0 || (unsigned int)tile >= atlas->count) {
        return nullptr;
    }

    return atlas->pixels[tile];
}

// *************************************
// Static functions implemented.
// *************************************
static bool load_texture(const char *file_name, TextureAtlas *texture_atlas,
                         unsigned int tile_count) {
    bool loaded = false;
    if (!FileExists(file_name)) {
        TraceLog(LOG_ERROR, "[ResourceManager] Error to load TextureAtlas %s.", file_name);
        return loaded;
    }

    texture_atlas->atlas = LoadTexture(file_name);
    if (texture_atlas->atlas.id == 0 || texture_atlas->atlas.width == 0) {
        TraceLog(LOG_ERROR, "[ResourceManager] Error to load TextureAtlas atlas %s.", file_name);
        return loaded;
    }

    int segments_x = texture_atlas->atlas.width / SIRIUS_TILE_SIZE;
    int segments_y = texture_atlas->atlas.height / SIRIUS_TILE_SIZE;

    texture_atlas->recs = MemAlloc(sizeof(*texture_atlas->recs) * tile_count);
    texture_atlas->pixels = MemAlloc(sizeof(*texture_atlas->pixels) * tile_count);
    if (!texture_atlas->recs || !texture_atlas->pixels) {
        TraceLog(LOG_ERROR, "[ResourceManager] Error to allocate TextureAtlas tiles.");
        UnloadTexture(texture_atlas->atlas);
        MemFree(texture_atlas->recs);
        MemFree(texture_atlas->pixels);
        texture_atlas->recs = nullptr;
        texture_atlas->pixels = nullptr;
        texture_atlas->atlas = (Texture){0};
        return loaded;
    }

    memset(texture_atlas->pixels, 0, sizeof(*texture_atlas->pixels) * tile_count);

    for (int y = 0; y < segments_y && texture_atlas->count < tile_count; ++y) {
        for (int x = 0; x < segments_x && texture_atlas->count < tile_count; ++x) {
            Rectangle rec = {x * SIRIUS_TILE_SIZE, y * SIRIUS_TILE_SIZE, SIRIUS_TILE_SIZE,
                             SIRIUS_TILE_SIZE};

            texture_atlas->recs[y * segments_x + x] = rec;
            ++texture_atlas->count;
        }
    }

    Image atlas_image = LoadImageFromTexture(texture_atlas->atlas);
    for (unsigned int i = 0; i < texture_atlas->count; ++i) {
        Image tile = ImageFromImage(atlas_image, texture_atlas->recs[i]);
        texture_atlas->pixels[i] = LoadImageColors(tile);
        UnloadImage(tile);
    }

    UnloadImage(atlas_image);
    loaded = true;

    return loaded;
}
