#ifndef SIRIUS_SPRITE_H
#define SIRIUS_SPRITE_H

#include "include/resource_manager.h"

typedef struct {
    const TextureAtlas *texture_atlas;
    float height_world;
    int *pixels_index;
    unsigned int pixels_index_count;
    unsigned int pixels_index_active;
} Sprite;

#endif // SIRIUS_SPRITE_H
