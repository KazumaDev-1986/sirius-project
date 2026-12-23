#ifndef SIRIUS_RESOURCE_MANAGER_H
#define SIRIUS_RESOURCE_MANAGER_H

#include "include/rl/raylib.h"

typedef enum {
    ATLAS_TEXTURE_WALL,
    ATLAS_TEXTURE_FLOOR,
    ATLAS_TEXTURE_PROP,
    ATLAS_TEXTURE_CEILING,

} AtlasTextureType;

typedef struct {
    Texture texture;
    Color *colors;
    AtlasTextureType type;
    
} AtlasTexture;

typedef struct {
    AtlasTexture walls;
    AtlasTexture floors;
    AtlasTexture props;
    AtlasTexture ceilings;
    
} ResourceManager;

#if defined(__cplusplus)
extern "C" {
#endif

bool resource_manager_init(void);
void resource_manager_deinit(void);
const ResourceManager *resource_manager_get(void);
const AtlasTexture *resource_manager_get_atlas(AtlasTextureType type);

#if defined(__cplusplus)
}
#endif

#endif // SIRIUS_RESOURCE_MANAGER_H
