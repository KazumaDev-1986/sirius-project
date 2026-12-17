#ifndef SIRIUS_RESOURCE_MANAGER_H
#define SIRIUS_RESOURCE_MANAGER_H

#include "include/rl/raylib.h"

typedef enum {
    WALL_TEXTURE_TYPE_WALL = 0,
    WALL_TEXTURE_TYPE_BRICK,
    WALL_TEXTURE_TYPE_COUNT,
} WallTextureType;

typedef struct {
    Texture atlas;
    Rectangle items[WALL_TEXTURE_TYPE_COUNT];
    Color *pixels[WALL_TEXTURE_TYPE_COUNT];
    unsigned int count;

} WallTexture;

typedef struct {
    WallTexture walls;

} ResourceManager;

#if defined(__cplusplus)
extern "C" {
#endif

bool resource_manager_init(void);
void resource_manager_deinit(void);
const ResourceManager *resource_manager_get(void);
const Color *resource_manager_wall_pixels(WallTextureType type);

#if defined(__cplusplus)
}
#endif

#endif // SIRIUS_RESOURCE_MANAGER_H
