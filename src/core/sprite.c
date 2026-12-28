#include "include/core/sprite.h"
#include "include/rl/raylib.h"
#include <string.h>

// *************************************
// Public functions implemented.
// *************************************
bool sprite_init(Sprite *const sprite, const AtlasTexture *const atlas, Vector2 position,
                 float scale, float offset_y) {
    if (!sprite || !atlas || !(scale > 0.0f)) {
        TraceLog(LOG_ERROR, "[Sprite] Error to init.");
        return false;
    }

    *sprite = (Sprite){
        .atlas = atlas,
        .animator = (SpriteAnimator){},
        .position = position,
        .offset_y = offset_y,
        .scale = scale,
        .visible = true,
    };

    return true;
}

void sprite_deinit(Sprite *const sprite) {
    if (!sprite) {
        return;
    }

    SpriteAnimator *animator = &sprite->animator;
    if (animator->animations) {
        for (unsigned int i = 0; i < animator->animations_count; ++i) {
            MemFree(animator->animations[i].frames);
        }
        MemFree(animator->animations);
    }

    *sprite = (Sprite){};

#if defined(SIRIUS_DEBUG)
    TraceLog(LOG_DEBUG, "[Sprite] Sprite pointer destroyed successfully.");
#endif
}

bool sprite_add_animation(Sprite *const sprite, const unsigned int *const frames,
                          unsigned int frames_count, float duration, bool set_current) {
    if (!sprite || !frames || frames_count == 0 || !(duration >= 0.0f)) {
        TraceLog(LOG_ERROR, "[Sprite] Error to add animation.");
        return false;
    }

    SpriteAnimator *animator = &sprite->animator;

    unsigned int *frames_copy = MemAlloc(frames_count * sizeof(*frames_copy));
    if (!frames_copy) {
        TraceLog(LOG_ERROR, "[Sprite] Error to allocate animation frames.");
        return false;
    }
    memcpy(frames_copy, frames, frames_count * sizeof(*frames_copy));

    Animation *animations =
        MemRealloc(animator->animations, (animator->animations_count + 1) * sizeof(*animations));
    if (!animations) {
        MemFree(frames_copy);
        TraceLog(LOG_ERROR, "[Sprite] Error to allocate animations.");
        return false;
    }

    animator->animations = animations;

    unsigned int animation_index = animator->animations_count;
    animator->animations[animation_index] = (Animation){
        .frames = frames_copy,
        .frames_count = frames_count,
        .duration = duration,
    };
    animator->animations_count++;

    if (set_current || animation_index == 0) {
        sprite_set_current_animation(sprite, animation_index);
    }

    return true;
}

const Animation *sprite_get_current_animation(const Sprite *const sprite) {
    if (!sprite || !sprite->animator.animations ||
        sprite->animator.current_animation >= sprite->animator.animations_count) {
        return nullptr;
    }

    const Animation *animation = &sprite->animator.animations[sprite->animator.current_animation];
    if (!animation->frames || sprite->animator.current_frame >= animation->frames_count) {
        return nullptr;
    }

    return animation;
}

bool sprite_set_current_animation(Sprite *const sprite, unsigned int animation_index) {
    if (!sprite || !sprite->animator.animations ||
        animation_index >= sprite->animator.animations_count) {
        return false;
    }

    const Animation *animation = &sprite->animator.animations[animation_index];
    if (!animation->frames || animation->frames_count == 0) {
        return false;
    }

    sprite->animator.current_animation = animation_index;
    sprite->animator.current_frame = 0;
    sprite->animator.animation_timer = 0.0f;

    return true;
}

bool sprite_set_current_frame(Sprite *const sprite, unsigned int frame_index) {
    const Animation *animation = sprite_get_current_animation(sprite);
    if (!animation || frame_index >= animation->frames_count) {
        return false;
    }

    sprite->animator.current_frame = frame_index;
    sprite->animator.animation_timer = 0.0f;

    return true;
}

void sprite_set_playing(Sprite *const sprite, bool playing) {
    if (!sprite) {
        return;
    }

    sprite->animator.playing = playing;
}

void sprite_set_visible(Sprite *const sprite, bool visible) {
    if (!sprite) {
        return;
    }

    sprite->visible = visible;
}

bool sprite_set_scale(Sprite *const sprite, float scale) {
    if (!sprite || !(scale > 0.0f)) {
        return false;
    }

    sprite->scale = scale;

    return true;
}

void sprite_set_offset_y(Sprite *const sprite, float offset_y) {
    if (!sprite) {
        return;
    }

    sprite->offset_y = offset_y;
}
