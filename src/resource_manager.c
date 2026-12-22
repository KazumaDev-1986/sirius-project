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

    if (manager->walls.texture.id != 0 && manager->walls.texture.width != 0) {
        UnloadImageColors(manager->walls.colors);
        manager->walls.colors = nullptr;
        UnloadTexture(manager->walls.texture);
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

    manager->walls.texture = LoadTexture(SIRIUS_WALL_TEXTURES_PATH);
    AtlasTexture *const walls = &manager->walls;

    if (walls->texture.id == 0 || walls->texture.width == 0) {
        TraceLog(LOG_ERROR, "[ResourceManager] Error to load WallTexture texture.");
        return loaded;
    }

    Image image = LoadImageFromTexture(walls->texture);
    walls->colors = LoadImageColors(image);

    UnloadImage(image);

    loaded = true;
    return loaded;
}
