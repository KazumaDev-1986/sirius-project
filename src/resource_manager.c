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

    int width = walls->atlas.width / SIRIUS_TILE_SIZE;
    int height = walls->atlas.height / SIRIUS_TILE_SIZE;

    for (int y = 0; y < height && walls->count < WALL_TEXTURE_TYPE_COUNT; ++y) {
        for (int x = 0; x < width && walls->count < WALL_TEXTURE_TYPE_COUNT; ++x) {
            Rectangle rec = {x * SIRIUS_TILE_SIZE, y * SIRIUS_TILE_SIZE, SIRIUS_TILE_SIZE,
                             SIRIUS_TILE_SIZE};

            walls->items[y * width + x] = rec;
            ++walls->count;
        }
    }

    loaded = true;
    return loaded;
}
