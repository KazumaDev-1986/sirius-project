#include "include/config.h"
#include "include/core/render.h"
#include "include/map.h"
#include "include/resource_manager.h"
#include "include/rl/raylib.h"
#include "include/utils.h"
#include <math.h>

// *************************************
// Static data declarated.
// *************************************
static float bobbing_phase = 0.0f;

// *************************************
// Static functions declarated.
// *************************************
static void bobbing_phase_init(void);
static void bobbing_phase_update(const Player *const player);
static void buffer_color_clear(Color *buffer_color);
static void update_texture(Render *const render);
static void wall_paint(Render *const render, const Map *const map, const Player *const player);
static RayHit get_ray_hit(float pos_x, float pos_y, float dir_x, float dir_y, const Map *const map);

// *************************************
// Public functions implemented.
// *************************************
Result render_create(void) {
    Result result = {};

    bobbing_phase_init();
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
    bobbing_phase_update(player);
    wall_paint(render, map, player);
    update_texture(render);
}

void render_draw(Render *const render) {
    DrawTexture(render->texture, 0, 0, WHITE);
}

// *************************************
// Static functions implemented.
// *************************************
static void bobbing_phase_update(const Player *const player) {
    if (player->is_moving) {
        bobbing_phase += 0.25;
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

    const ResourceManager *manager = resource_manager_get();
    if (!manager) {
        return;
    }

    float horizon_y = (int)SIRIUS_HORIZON_SCREEN + sinf(bobbing_phase) * 3;

    for (unsigned int x = 0; x < SIRIUS_VIRTUAL_WINDOW_WIDTH; ++x) {
        float cam_x = 2.0f * ((float)x / SIRIUS_VIRTUAL_WINDOW_WIDTH) - 1.0f;

        float ray_dir_x = player->camera.direction.x + player->camera.plane.x * cam_x;
        float ray_dir_y = player->camera.direction.y + player->camera.plane.y * cam_x;

        RayHit ray_hit = get_ray_hit(player->camera.position.x, player->camera.position.y,
                                     ray_dir_x, ray_dir_y, map);
        if (ray_hit.hit == 0) {
            continue;
        }

        float height = SIRIUS_VIRTUAL_WINDOW_HEIGHT / ray_hit.distance;
        float start_y_raw = horizon_y - height * 0.5f;
        float end_y_raw = horizon_y + height * 0.5f;

        float start_y = fmax(0, start_y_raw);
        float end_y = fmin(SIRIUS_VIRTUAL_WINDOW_HEIGHT - 1, end_y_raw);

        //--
        Tile tile = map->tiles[ray_hit.cell_y * map->width + ray_hit.cell_x];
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

        int seg_width = manager->walls.texture.width / SIRIUS_TILE_SIZE;
        int tx = fminf(fmaxf(0, floorf(u * SIRIUS_TILE_SIZE)), (SIRIUS_TILE_SIZE - 1));
        int sx_base = (tile.id % seg_width) * SIRIUS_TILE_SIZE;
        int sx = sx_base + tx;

        int sy_base = (tile.id / seg_width) * SIRIUS_TILE_SIZE;
        float v_step = SIRIUS_TILE_SIZE / height;
        float v_pos = (start_y - start_y_raw) * v_step;

        for (unsigned int y = start_y; y < end_y; ++y) {
            int ty = fminf(fmaxf(0, floorf(v_pos)), SIRIUS_TILE_SIZE - 1);
            int sy = sy_base + ty;

            Color color = manager->walls.colors[sy * manager->walls.texture.width + sx];
            if (ray_hit.distance > 8.5) {
                color = ColorBrightness(color, -0.98);
            }

            render->buffer_color[y * SIRIUS_VIRTUAL_WINDOW_WIDTH + x] = color;

            v_pos += v_step;
        }
    }
}

static RayHit get_ray_hit(float pos_x, float pos_y, float dir_x, float dir_y,
                          const Map *const map) {
    RayHit ray_hit = (RayHit){};

    unsigned int cell_x = floorf(pos_x);
    unsigned int cell_y = floorf(pos_y);
    float progress_x = (dir_x == 0) ? INFINITY : fabs(1 / dir_x);
    float progress_y = (dir_y == 0) ? INFINITY : fabs(1 / dir_y);

    float dist_x = 0;
    int step_x = 0;
    if (dir_x < 0) {
        dist_x = (pos_x - cell_x) * progress_x;
        step_x = -1;
    } else {
        dist_x = (cell_x + 1 - pos_x) * progress_x;
        step_x = 1;
    }
    float dist_y = 0;
    int step_y = 0;
    if (dir_y < 0) {
        dist_y = (pos_y - cell_y) * progress_y;
        step_y = -1;
    } else {
        dist_y = (cell_y + 1 - pos_y) * progress_y;
        step_y = 1;
    }

    bool hit = false;
    bool hit_horizontal = false;

    while (hit == false) {
        if (dist_x < dist_y) {
            dist_x += progress_x;
            cell_x += step_x;
            hit_horizontal = false;
        } else {
            dist_y += progress_y;
            cell_y += step_y;
            hit_horizontal = true;
        }

        if (cell_x >= map->width || cell_y >= map->height) {
            break;
        }

        Tile tile = map->tiles[cell_y * map->width + cell_x];
        if (tile.type == MAP_TILE_WALL) {
            hit = true;
        }
    }

    if (!hit) {
        return ray_hit;
    }

    ray_hit.distance = (hit_horizontal == 0) ? (dist_x - progress_x) : (dist_y - progress_y);
    ray_hit.cell_x = cell_x;
    ray_hit.cell_y = cell_y;
    ray_hit.hit = hit;
    ray_hit.hit_horizontal = hit_horizontal;

    return ray_hit;
}

static void bobbing_phase_init(void) {
    bobbing_phase = 0.0f;
}
