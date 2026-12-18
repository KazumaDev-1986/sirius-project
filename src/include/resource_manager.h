#ifndef SIRIUS_RESOURCE_MANAGER_H
#define SIRIUS_RESOURCE_MANAGER_H

#include "include/rl/raylib.h"

typedef enum {
    WALL_TEXTURE_TYPE_WALL = 0,
    WALL_TEXTURE_TYPE_BRICK,
    WALL_TEXTURE_TYPE_COUNT,
} WallTextureType;

typedef enum {
    FLOOR_TEXTURE_TYPE_FLOOR = 0,
    FLOOR_TEXTURE_TYPE_COUNT,
} FloorTextureType;

typedef enum {
    CEILING_TEXTURE_TYPE_CEILING = 0,
    CEILING_TEXTURE_TYPE_COUNT,
} CeilingTextureType;

typedef enum {
    TEXTURE_ATLAS_TYPE_WALL = 0,
    TEXTURE_ATLAS_TYPE_FLOOR,
    TEXTURE_ATLAS_TYPE_CEILING,
    TEXTURE_ATLAS_TYPE_COUNT,
} TextureAtlasType;

typedef struct {
    Texture atlas;
    Rectangle *recs;
    Color **pixels;
    unsigned int count;
    TextureAtlasType type;
    
} TextureAtlas;

typedef struct {
    TextureAtlas walls;
    TextureAtlas floors;
    TextureAtlas ceilings;

} ResourceManager;

#if defined(__cplusplus)
extern "C" {
#endif

bool resource_manager_init(void);
void resource_manager_deinit(void);
const ResourceManager *resource_manager_get(void);
const Color *resource_manager_wall_pixels(WallTextureType type);
const Color *resource_manager_floor_pixels(FloorTextureType type);
const Color *resource_manager_ceiling_pixels(CeilingTextureType type);

#if defined(__cplusplus)
}
#endif

#endif // SIRIUS_RESOURCE_MANAGER_H
