#ifndef SIRIUS_SPRITE_H
#define SIRIUS_SPRITE_H

#include "include/resource_manager.h"
#include "include/rl/raylib.h"

typedef struct {
    unsigned int *frames;
    unsigned int frames_count;
    float duration;

} Animation;

typedef struct {
    Animation *animations;
    unsigned int animations_count;
    unsigned int current_animation;
    unsigned int current_frame;
    float animation_timer;
    bool playing;

} SpriteAnimator;

typedef struct {
    const AtlasTexture *atlas;
    SpriteAnimator animator;
    Vector2 position;
    float offset_y;
    float scale;
    bool visible;

} Sprite;

#if defined(__cplusplus)
extern "C" {
#endif
bool sprite_init(Sprite *const sprite, const AtlasTexture *const atlas, Vector2 position,
                 float scale, float offset_y);
void sprite_deinit(Sprite *const sprite);
bool sprite_add_animation(Sprite *const sprite, const unsigned int *const frames,
                          unsigned int frames_count, float duration, bool set_current);
const Animation *sprite_get_current_animation(const Sprite *const sprite);
bool sprite_set_current_animation(Sprite *const sprite, unsigned int animation_index);
bool sprite_set_current_frame(Sprite *const sprite, unsigned int frame_index);
void sprite_set_playing(Sprite *const sprite, bool playing);
void sprite_set_visible(Sprite *const sprite, bool visible);
bool sprite_set_scale(Sprite *const sprite, float scale);
void sprite_set_offset_y(Sprite *const sprite, float offset_y);

#if defined(__cplusplus)
}
#endif

#endif // SIRIUS_SPRITE_H
