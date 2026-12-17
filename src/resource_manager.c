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
static bool load_wall_texture(ResourceManager *const resource_manager);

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

    if (!load_wall_texture(manager)) {
        TraceLog(LOG_ERROR, "[ResourceManager] Error to load ResourceManager.");
        MemFree(manager);
        manager = nullptr;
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

    if (manager->walls.atlas.id != 0 && manager->walls.atlas.width != 0) {
        for (unsigned int i = 0; i < manager->walls.count; ++i) {
            if (manager->walls.pixels[i]) {
                UnloadImageColors(manager->walls.pixels[i]);
                manager->walls.pixels[i] = nullptr;
            }
        }

        UnloadTexture(manager->walls.atlas);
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

// *************************************
// Static functions implemented.
// *************************************
static bool load_wall_texture(ResourceManager *const manager) {
    bool loaded = false;

    if (!FileExists(SIRIUS_WALL_TEXTURES_PATH)) {
        TraceLog(LOG_ERROR, "[ResourceManager] Error to load WallTexture %s.",
                 SIRIUS_WALL_TEXTURES_PATH);
        return loaded;
    }

    manager->walls.atlas = LoadTexture(SIRIUS_WALL_TEXTURES_PATH);
    WallTexture *const walls = &manager->walls;

    if (walls->atlas.id == 0 || walls->atlas.width == 0) {
        TraceLog(LOG_ERROR, "[ResourceManager] Error to load WallTexture atlas.");
        return loaded;
    }

    int segments_x = walls->atlas.width / SIRIUS_TILE_SIZE;
    int segments_y = walls->atlas.height / SIRIUS_TILE_SIZE;

    for (int y = 0; y < segments_y && walls->count < WALL_TEXTURE_TYPE_COUNT; ++y) {
        for (int x = 0; x < segments_x && walls->count < WALL_TEXTURE_TYPE_COUNT; ++x) {
            Rectangle rec = {x * SIRIUS_TILE_SIZE, y * SIRIUS_TILE_SIZE, SIRIUS_TILE_SIZE,
                             SIRIUS_TILE_SIZE};

            walls->items[y * segments_x + x] = rec;
            ++walls->count;
        }
    }

    Image atlas_image = LoadImageFromTexture(walls->atlas);
    for (unsigned int i = 0; i < walls->count; ++i) {
        Image tile = ImageFromImage(atlas_image, walls->items[i]);
        walls->pixels[i] = LoadImageColors(tile);
        UnloadImage(tile);
    }

    UnloadImage(atlas_image);

    loaded = true;
    return loaded;
}
