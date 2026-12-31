#include "include/config.h"
#include "include/core/rl/raylib.h"
#include "include/resource_manager.h"

// *************************************
// Static data declarated.
// *************************************
static ResourceManager *manager = nullptr;

// *************************************
// Static functions declarated.
// *************************************
static bool load_atlas_texture(AtlasTexture *const atlas, AtlasTextureType type);
static const char *get_file_path(AtlasTextureType type);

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

    if (!load_atlas_texture(&manager->walls, ATLAS_TEXTURE_WALL)) {
        TraceLog(LOG_ERROR, "[ResourceManager] Error to load ResourceManager.");
        resource_manager_deinit();
        return initialized;
    }
    if (!load_atlas_texture(&manager->floors, ATLAS_TEXTURE_FLOOR)) {
        TraceLog(LOG_ERROR, "[ResourceManager] Error to load ResourceManager.");
        resource_manager_deinit();
        return initialized;
    }
    if (!load_atlas_texture(&manager->props, ATLAS_TEXTURE_PROP)) {
        TraceLog(LOG_ERROR, "[ResourceManager] Error to load ResourceManager.");
        resource_manager_deinit();
        return initialized;
    }
    if (!load_atlas_texture(&manager->ceilings, ATLAS_TEXTURE_CEILING)) {
        TraceLog(LOG_ERROR, "[ResourceManager] Error to load ResourceManager.");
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

    unsigned int atlas_count = 4;
    AtlasTexture *atlas_list[] = {
        &manager->walls,
        &manager->floors,
        &manager->props,
        &manager->ceilings,
    };

    for (unsigned int i = 0; i < atlas_count; ++i) {
        AtlasTexture *atlas = atlas_list[i];
        if (!atlas) {
            continue;
        }

        if (atlas->texture.id != 0 && atlas->texture.width != 0) {
            UnloadImageColors(atlas->colors);
            atlas->colors = nullptr;
            UnloadTexture(atlas->texture);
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

const AtlasTexture *resource_manager_get_atlas(AtlasTextureType type) {
    if (!manager) {
        return nullptr;
    }

    switch (type) {
        case ATLAS_TEXTURE_WALL:
            return &manager->walls;
        case ATLAS_TEXTURE_FLOOR:
            return &manager->floors;
        case ATLAS_TEXTURE_PROP:
            return &manager->props;
        case ATLAS_TEXTURE_CEILING:
            return &manager->ceilings;
        default:
            return nullptr;
    }
}

// *************************************
// Static functions implemented.
// *************************************
static bool load_atlas_texture(AtlasTexture *const atlas, AtlasTextureType type) {
    bool loaded = false;

    const char *file_path = get_file_path(type);
    if (!file_path) {
        TraceLog(LOG_ERROR, "[ResourceManager] Error to load AtlasTexture: %d.", type);
        return loaded;
    }

    if (!FileExists(file_path)) {
        TraceLog(LOG_ERROR, "[ResourceManager] Error to load AtlasTexture %d.", type);
        return loaded;
    }

    atlas->texture = LoadTexture(file_path);
    if (atlas->texture.id == 0 || atlas->texture.width == 0) {
        TraceLog(LOG_ERROR, "[ResourceManager] Error to load AtlasTexture texture %d.", type);
        return loaded;
    }

    Image image = LoadImageFromTexture(atlas->texture);
    atlas->colors = LoadImageColors(image);
    atlas->type = type;

    UnloadImage(image);

    loaded = true;
    return loaded;
}

static const char *get_file_path(AtlasTextureType type) {
    switch (type) {
        case ATLAS_TEXTURE_WALL:
            return SIRIUS_WALL_TEXTURES_PATH;
        case ATLAS_TEXTURE_FLOOR:
            return SIRIUS_FLOOR_TEXTURES_PATH;
        case ATLAS_TEXTURE_PROP:
            return SIRIUS_PROP_TEXTURES_PATH;
        case ATLAS_TEXTURE_CEILING:
            return SIRIUS_CEILING_TEXTURES_PATH;
    }

    return nullptr;
}
