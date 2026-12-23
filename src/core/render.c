#include "include/config.h"
#include "include/core/ray.h"
#include "include/core/render.h"
#include "include/map.h"
#include "include/raycast_camera.h"
#include "include/resource_manager.h"
#include "include/rl/raylib.h"
#include "include/utils.h"
#include <math.h>

// *************************************
// Static functions declarated.
// *************************************
static void bobbing_phase_update(Render *const render, const Player *const player);
static void buffer_color_clear(Color *buffer_color);
static void update_texture(Render *const render);
static void wall_paint(Render *const render, const Map *const map, const Player *const player);
static void row_texture(Color *buffer_color, const RaycastCamera *const camera,
                        const Map *const map, AtlasTextureType type, int y, float row_dist);
static void floor_paint(Render *const render, const Map *const map, const Player *const player);
static float horizon_y_get(const Render *const render, float pitch_px);
static float fog_brightness(float dist);

// *************************************
// Public functions implemented.
// *************************************
Result render_create(void) {
    Result result = {};

    Render *render = MemAlloc(sizeof(*render));
    if (!render) {
        TraceLog(LOG_ERROR, "[Render] Error to create.");
        return result;
    }
    *render = (Render){};

    Image image = GenImageColor(SIRIUS_VIRTUAL_WINDOW_WIDTH, SIRIUS_VIRTUAL_WINDOW_HEIGHT, BLACK);

    Texture texture = LoadTextureFromImage(image);
    UnloadImage(image);

    if (texture.id == 0 || texture.width == 0) {

        MemFree(render);
        render = nullptr;
        TraceLog(LOG_ERROR, "[Render] Error to create texture.");
        return result;
    }

    render->texture = texture;
    buffer_color_clear(render->buffer_color);

    result.data = render;
    result.ok = true;

#if defined(SIRIUS_DEBUG)
    TraceLog(LOG_DEBUG, "[Render] Render pointer created successfully.");
#endif
    return result;
}

void render_destroy(Render **render_ptr) {
    if (!render_ptr || !(*render_ptr)) {
        return;
    }

    if ((*render_ptr)->texture.id != 0) {
        UnloadTexture((*render_ptr)->texture);
    }

    MemFree(*render_ptr);
    *render_ptr = nullptr;
#if defined(SIRIUS_DEBUG)
    TraceLog(LOG_DEBUG, "[Render] Render pointer destroyed successfully.");
#endif
}

void render_update(Render *const render, const Map *const map, const Player *const player) {
    buffer_color_clear(render->buffer_color);
    bobbing_phase_update(render, player);
    floor_paint(render, map, player);
    wall_paint(render, map, player);
    update_texture(render);
}

void render_draw(Render *const render) {
    DrawTexture(render->texture, 0, 0, WHITE);
}

// *************************************
// Static functions implemented.
// *************************************
static void bobbing_phase_update(Render *const render, const Player *const player) {
    if (player->is_moving) {
        render->bobbing_phase += 0.25;
    }
}

static void buffer_color_clear(Color *buffer_color) {
    if (!buffer_color) {
        return;
    }

    for (unsigned int i = 0; i < SIRIUS_VIRTUAL_WINDOW_AREA; ++i) {
        buffer_color[i] = BLACK;
    }
}

static void update_texture(Render *const render) {
    if (!render || render->texture.id == 0) {
        return;
    }
    UpdateTexture(render->texture, render->buffer_color);
}

static void wall_paint(Render *const render, const Map *const map, const Player *const player) {

    const AtlasTexture *atlas = resource_manager_get_atlas(ATLAS_TEXTURE_WALL);
    if (!atlas) {
        return;
    }

    float horizon_y = horizon_y_get(render, player->pitch_px);

    for (unsigned int x = 0; x < SIRIUS_VIRTUAL_WINDOW_WIDTH; ++x) {
        float cam_x = 2.0f * ((float)x / SIRIUS_VIRTUAL_WINDOW_WIDTH) - 1.0f;

        float ray_dir_x = player->camera.direction.x + player->camera.plane.x * cam_x;
        float ray_dir_y = player->camera.direction.y + player->camera.plane.y * cam_x;

        RayHit ray_hit = ray_cast(player->camera.position.x, player->camera.position.y, ray_dir_x,
                                  ray_dir_y, map);
        if (ray_hit.hit == 0) {
            continue;
        }

        float height = SIRIUS_VIRTUAL_WINDOW_HEIGHT / ray_hit.distance;
        float start_y_raw = horizon_y - height * 0.5f;
        float end_y_raw = horizon_y + height * 0.5f;

        float start_y = fmax(0, start_y_raw);
        float end_y = fmin(SIRIUS_VIRTUAL_WINDOW_HEIGHT - 1, end_y_raw);

        Tile tile = map->tiles[ray_hit.cell_y * map->width + ray_hit.cell_x];
        if (!tile.visible) {
            continue;
        }

        float pto = 0;
        if (ray_hit.hit_horizontal == 0) {
            pto = player->camera.position.y + ray_hit.distance * ray_dir_y;
        } else {
            pto = player->camera.position.x + ray_hit.distance * ray_dir_x;
        }
        float u = pto - floorf(pto);
        bool is_vertical = ray_hit.hit_horizontal == 0 && ray_dir_x > 0;
        bool is_horizontal = ray_hit.hit_horizontal == 1 && ray_dir_y < 0;
        if (is_vertical || is_horizontal) {
            u = 1.0f - u;
        }

        int seg_width = atlas->texture.width / SIRIUS_TILE_SIZE;
        int tx = fminf(fmaxf(0, floorf(u * SIRIUS_TILE_SIZE)), (SIRIUS_TILE_SIZE - 1));
        int sx_base = (tile.id % seg_width) * SIRIUS_TILE_SIZE;
        int sx = sx_base + tx;

        int sy_base = (tile.id / seg_width) * SIRIUS_TILE_SIZE;
        float v_step = SIRIUS_TILE_SIZE / height;
        float v_pos = (start_y - start_y_raw) * v_step;

        for (unsigned int y = start_y; y < end_y; ++y) {
            int ty = fminf(fmaxf(0, floorf(v_pos)), SIRIUS_TILE_SIZE - 1);
            int sy = sy_base + ty;

            Color color = atlas->colors[sy * atlas->texture.width + sx];
            color = ColorBrightness(color, fog_brightness(ray_hit.distance));

            render->buffer_color[y * SIRIUS_VIRTUAL_WINDOW_WIDTH + x] = color;

            v_pos += v_step;
        }
    }
}

static void row_texture(Color *buffer_color, const RaycastCamera *const camera,
                        const Map *const map, AtlasTextureType type, int y, float row_dist) {
    const AtlasTexture *atlas = resource_manager_get_atlas(type);
    if (!atlas) {
        return;
    }

    unsigned int window_width = SIRIUS_VIRTUAL_WINDOW_WIDTH;
    unsigned int tile_size = SIRIUS_TILE_SIZE;

    float rx0 = camera->direction.x - camera->plane.x;
    float ry0 = camera->direction.y - camera->plane.y;
    float rx1 = camera->direction.x + camera->plane.x;
    float ry1 = camera->direction.y + camera->plane.y;

    float wx = camera->position.x + row_dist * rx0;
    float wy = camera->position.y + row_dist * ry0;
    float step_x = row_dist * (rx1 - rx0) / window_width;
    float step_y = row_dist * (ry1 - ry0) / window_width;

    for (unsigned int x = 0; x < window_width; ++x) {
        int cell_x = (int)floorf(wx);
        int cell_y = (int)floorf(wy);

        bool is_x_bounds = cell_x >= 0 && cell_x < (int)map->width;
        bool is_y_bounds = cell_y >= 0 && cell_y < (int)map->height;

        if (is_x_bounds && is_y_bounds) {
            Color color = BLACK;
            Tile tile = map->tiles[cell_y * map->width + cell_x];
            if (tile.type == MAP_TILE_FLOOR) {
                float fx = wx - floorf(wx);
                float fy = wy - floorf(wy);

                int tx = fminf((fx * tile_size), tile_size - 1);
                int ty = fminf((fy * tile_size), tile_size - 1);

                int tw = atlas->texture.width;
                int sg = tw / tile_size;
                int sx = (tile.id % sg) * tile_size + tx;
                int sy = (tile.id / sg) * tile_size + ty;
                color = atlas->colors[sy * tw + sx];
                color = ColorBrightness(color, fog_brightness(row_dist));
            }

            buffer_color[y * window_width + x] = color;
        }

        wx += step_x;
        wy += step_y;
    }
}

static void floor_paint(Render *const render, const Map *const map, const Player *const player) {
    unsigned int window_height = SIRIUS_VIRTUAL_WINDOW_HEIGHT;
    float window_horizon = horizon_y_get(render, player->pitch_px);

    for (unsigned int y = (window_horizon + 1); y < window_height; ++y) {
        float row_dist = (0.5f * window_height) / (y - window_horizon);
        row_texture(render->buffer_color, &player->camera, map, ATLAS_TEXTURE_FLOOR, y, row_dist);
    }
}

static float horizon_y_get(const Render *const render, float pitch_px) {
    float horizon = (int)SIRIUS_HORIZON_SCREEN + pitch_px;
    horizon += sinf(render->bobbing_phase) * 3.0f;
    return horizon;
}

static float fog_brightness(float dist) {
    float factor = fmax(SIRIUS_FOG_BRIGHTNESS_MIN, 1.0f - dist / SIRIUS_FOG_RANGE);
    return fminf(SIRIUS_FOG_BRIGHTNESS_MAX, factor);
}
