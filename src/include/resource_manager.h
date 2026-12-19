#ifndef SIRIUS_RESOURCE_MANAGER_H
#define SIRIUS_RESOURCE_MANAGER_H

#include "include/rl/raylib.h"

typedef struct {
    Texture atlas;
    Rectangle *recs;
    Color **pixels;
    unsigned int count;

} TextureAtlas;

typedef struct {
    TextureAtlas walls;
    TextureAtlas floors;
    TextureAtlas ceilings;
    TextureAtlas props;
    TextureAtlas doors;

} ResourceManager;

#if defined(__cplusplus)
extern "C" {
#endif

bool resource_manager_init(void);
void resource_manager_deinit(void);
const ResourceManager *resource_manager_get(void);
const Color *resource_manager_atlas_pixels(const TextureAtlas *const atlas, int tile);

#if defined(__cplusplus)
}
#endif

#endif // SIRIUS_RESOURCE_MANAGER_H
