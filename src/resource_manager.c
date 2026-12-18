#include "include/config.h"
#include "include/resource_manager.h"
#include "include/rl/raylib.h"

// *************************************
// Static data declarated.
// *************************************
static ResourceManager *manager = nullptr;

// *************************************
// Static functions declarated.
// *************************************
static bool load_texture(const char *file_name, TextureAtlasType type);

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

    if (!load_texture(SIRIUS_WALL_TEXTURES_PATH, TEXTURE_ATLAS_TYPE_WALL)) {
        resource_manager_deinit();
        return initialized;
    }

    if (!load_texture(SIRIUS_FLOOR_TEXTURES_PATH, TEXTURE_ATLAS_TYPE_FLOOR)) {
        resource_manager_deinit();
        return initialized;
    }

    if (!load_texture(SIRIUS_CEILING_TEXTURES_PATH, TEXTURE_ATLAS_TYPE_CEILING)) {
        resource_manager_deinit();
        return initialized;
    }

    if (!load_texture(SIRIUS_PROP_TEXTURES_PATH, TEXTURE_ATLAS_TYPE_PROP)) {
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

    TextureAtlas *texture_atlas_list[TEXTURE_ATLAS_TYPE_COUNT] = {
        &manager->walls,
        &manager->floors,
        &manager->ceilings,
        &manager->props,
    };

    for (unsigned int i = 0; i < TEXTURE_ATLAS_TYPE_COUNT; ++i) {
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

const Color *resource_manager_wall_pixels(WallTextureType type) {
    if (!manager) {
        TraceLog(LOG_ERROR, "[ResourceManager] Error to get wall pixels: not initialized.");
        return nullptr;
    }

    if (type < 0 || type >= WALL_TEXTURE_TYPE_COUNT) {
        TraceLog(LOG_ERROR, "[ResourceManager] Error to get wall pixels: invalid type %d.",
                 (int)type);
        return nullptr;
    }

    return manager->walls.pixels[type];
}

const Color *resource_manager_floor_pixels(FloorTextureType type) {
    if (!manager) {
        TraceLog(LOG_ERROR, "[ResourceManager] Error to get wall pixels: not initialized.");
        return nullptr;
    }

    if (type < 0 || type >= FLOOR_TEXTURE_TYPE_COUNT) {
        TraceLog(LOG_ERROR, "[ResourceManager] Error to get wall pixels: invalid type %d.",
                 (int)type);
        return nullptr;
    }

    return manager->floors.pixels[type];
}

const Color *resource_manager_ceiling_pixels(CeilingTextureType type) {
    if (!manager) {
        TraceLog(LOG_ERROR, "[ResourceManager] Error to get wall pixels: not initialized.");
        return nullptr;
    }

    if (type < 0 || type >= CEILING_TEXTURE_TYPE_COUNT) {
        TraceLog(LOG_ERROR, "[ResourceManager] Error to get wall pixels: invalid type %d.",
                 (int)type);
        return nullptr;
    }

    return manager->ceilings.pixels[type];
}

const Color *resource_manager_prop_pixels(PropTextureType type) {
    if (!manager) {
        TraceLog(LOG_ERROR, "[ResourceManager] Error to get prop pixels: not initialized.");
        return nullptr;
    }

    if (type < 0 || type >= PROP_TEXTURE_TYPE_COUNT) {
        TraceLog(LOG_ERROR, "[ResourceManager] Error to get prop pixels: invalid type %d.",
                 (int)type);
        return nullptr;
    }

    return manager->props.pixels[type];
}

// *************************************
// Static functions implemented.
// *************************************
static bool load_texture(const char *file_name, TextureAtlasType type) {
    bool loaded = false;
    if (!FileExists(file_name)) {
        TraceLog(LOG_ERROR, "[ResourceManager] Error to load TextureAtlas %s.", file_name);
        return loaded;
    }

    unsigned int max_limit_size = 0;
    TextureAtlas *texture_atlas = nullptr;
    switch (type) {
        case TEXTURE_ATLAS_TYPE_WALL:
            texture_atlas = &manager->walls;
            max_limit_size = WALL_TEXTURE_TYPE_COUNT;
            break;
        case TEXTURE_ATLAS_TYPE_FLOOR:
            texture_atlas = &manager->floors;
            max_limit_size = FLOOR_TEXTURE_TYPE_COUNT;
            break;
        case TEXTURE_ATLAS_TYPE_CEILING:
            texture_atlas = &manager->ceilings;
            max_limit_size = CEILING_TEXTURE_TYPE_COUNT;
            break;
        case TEXTURE_ATLAS_TYPE_PROP:
            texture_atlas = &manager->props;
            max_limit_size = PROP_TEXTURE_TYPE_COUNT;
            break;
        default:
            break;
    }

    if (!texture_atlas) {
        TraceLog(LOG_ERROR, "[ResourceManager] Error to select TextureAtlas by type %d.", type);
        return loaded;
    }

    texture_atlas->type = type;
    texture_atlas->atlas = LoadTexture(file_name);
    if (texture_atlas->atlas.id == 0 || texture_atlas->atlas.width == 0) {
        TraceLog(LOG_ERROR, "[ResourceManager] Error to load TextureAtlas atlas %s.", file_name);
        return loaded;
    }

    int segments_x = texture_atlas->atlas.width / SIRIUS_TILE_SIZE;
    int segments_y = texture_atlas->atlas.height / SIRIUS_TILE_SIZE;

    texture_atlas->recs = MemAlloc(sizeof(*texture_atlas->recs) * max_limit_size);
    texture_atlas->pixels = MemAlloc(sizeof(*texture_atlas->pixels) * max_limit_size);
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

    for (int y = 0; y < segments_y && texture_atlas->count < max_limit_size; ++y) {
        for (int x = 0; x < segments_x && texture_atlas->count < max_limit_size; ++x) {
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
