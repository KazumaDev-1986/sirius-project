#include "include/canvas.h"
#include "include/config.h"
#include "include/game_object.h"
#include "include/map.h"
#include "include/raycast_camera.h"
#include "include/raycaster.h"
#include "include/resource_manager.h"
#include "include/rl/raylib.h"
#include <math.h>

// *************************************
// Static data declarated.
// *************************************

// *************************************
// Static functions declarated.
// *************************************
static void buffer_color_update(Canvas *const canvas, const Map *const map,
                                const RaycastCamera *const camera);
static Vector2 ray_direction_for_column(const RaycastCamera *const camera, unsigned int x);
static WallSlice wall_slice_project(const RayHit *const ray);
static int wall_texture_x(const RaycastCamera *const camera, const RayHit *const ray,
                          Vector2 ray_direction);
static WallTextureType wall_texture_type(const Map *const map, const RayHit *const ray);
static void wall_column_paint(Canvas *const canvas, unsigned int x, const Color *const tile_pixels,
                              int tex_x, const WallSlice *const slice, int hit_horizontal);
static void clean_texture(Color *const buffer_color);

static void scanline_paint(Canvas *const canvas, const RaycastCamera *const camera, int y,
                           float dist, const Color *const pixels);
static Color scanline_pixel_sample(const RaycastCamera *const camera, int x, float dist,
                                   const Color *const pixels);
static void fog_paint(Canvas *const canvas);
static void ceilings_paint(Canvas *const canvas, const RaycastCamera *const camera);
static void floors_paint(Canvas *const canvas, const RaycastCamera *const camera);
static void sprites_paint(Canvas *const canvas, const RaycastCamera *const camera);
static void sprites_transform(const RaycastCamera *const camera,
                              const GameObjectList *const object_list, float *const plane_x,
                              float *const depth);
static void sprites_sort_by_depth(const float *const depth, unsigned int *const order,
                                  unsigned int count);
static void sprite_paint(Canvas *const canvas, const GameObject *const object, float plane_x,
                         float depth);

// *************************************
// Public functions implemented.
// *************************************
Result canvas_create(int width, int height, Color background) {
    Result result = {};
    Canvas *canvas = MemAlloc(sizeof(Canvas));
    if (!canvas) {
        TraceLog(LOG_ERROR, "[Canvas] Error to create Canvas.");
        return result;
    }

    *canvas = (Canvas){};

    Image image = GenImageColor(width, height, background);
    canvas->texture = LoadTextureFromImage(image);
    UnloadImage(image);

    clean_texture(canvas->buffer_color);
    UpdateTexture(canvas->texture, canvas->buffer_color);

    result.data = canvas;
    result.ok = true;

#if defined(SIRIUS_DEBUG)
    TraceLog(LOG_DEBUG, "[Canvas] Canvas pointer created successfully.");
#endif

    return result;
}

void canvas_update(Canvas *const canvas, const Map *const map, const RaycastCamera *const camera) {
    clean_texture(canvas->buffer_color);

    fog_paint(canvas);
    ceilings_paint(canvas, camera);
    floors_paint(canvas, camera);
    buffer_color_update(canvas, map, camera);
    sprites_paint(canvas, camera);
}

void canvas_draw(const Canvas *const canvas) {
    UpdateTexture(canvas->texture, canvas->buffer_color);
    DrawTexture(canvas->texture, 0, 0, WHITE);
}

void canvas_destroy(Canvas **canvas_ptr) {
    if (!canvas_ptr || !(*canvas_ptr)) {
        return;
    }

    UnloadTexture((*canvas_ptr)->texture);
    MemFree(*canvas_ptr);
    *canvas_ptr = nullptr;

#if defined(SIRIUS_DEBUG)
    TraceLog(LOG_DEBUG, "[Canvas] Canvas pointer destroyed successfully.");
#endif
}

// *************************************
// Static functions implemented.
// *************************************
static void buffer_color_update(Canvas *const canvas, const Map *const map,
                                const RaycastCamera *const camera) {
    for (unsigned int x = 0; x < SIRIUS_VIRTUAL_WINDOW_WIDTH; ++x) {
        Vector2 ray_direction = ray_direction_for_column(camera, x);
        RayHit ray = cast_ray(map, camera->position, ray_direction);
        canvas->zbuffer[x] = ray.distance;

        WallSlice slice = wall_slice_project(&ray);
        int tex_x = wall_texture_x(camera, &ray, ray_direction);
        WallTextureType texture_type = wall_texture_type(map, &ray);

        const Color *tile_pixels = resource_manager_wall_pixels(texture_type);
        if (!tile_pixels) {
            continue;
        }

        wall_column_paint(canvas, x, tile_pixels, tex_x, &slice, ray.hit_horizontal);
    }
}

static Vector2 ray_direction_for_column(const RaycastCamera *const camera, unsigned int x) {
    float plane_x = 2.0f * (float)x / SIRIUS_VIRTUAL_WINDOW_WIDTH - 1.0f;
    Vector2 ray_direction = {0};
    ray_direction.x = camera->direction.x + camera->plane.x * plane_x;
    ray_direction.y = camera->direction.y + camera->plane.y * plane_x;

    return ray_direction;
}

static WallSlice wall_slice_project(const RayHit *const ray) {
    WallSlice slice = {0};

    slice.height = (float)SIRIUS_VIRTUAL_WINDOW_HEIGHT / ray->distance;
    slice.top = (int)((int)SIRIUS_HORIZON_SCREEN - slice.height * 0.5f);
    slice.start = slice.top;
    slice.end = (int)((int)SIRIUS_HORIZON_SCREEN + slice.height * 0.5f);

    if (slice.start < 0) {
        slice.start = 0;
    }
    if (slice.end > SIRIUS_VIRTUAL_WINDOW_HEIGHT - 1) {
        slice.end = SIRIUS_VIRTUAL_WINDOW_HEIGHT - 1;
    }

    return slice;
}

static int wall_texture_x(const RaycastCamera *const camera, const RayHit *const ray,
                          Vector2 ray_direction) {
    float wall_x = (ray->hit_horizontal == 0)
                       ? (camera->position.y + ray->distance * ray_direction.y)
                       : (camera->position.x + ray->distance * ray_direction.x);

    wall_x -= floorf(wall_x);
    int tex_x = (int)(wall_x * (float)SIRIUS_TILE_SIZE);
    if (tex_x > (SIRIUS_TILE_SIZE - 1)) {
        tex_x = SIRIUS_TILE_SIZE - 1;
    }

    if (ray->hit_horizontal == 0 && ray_direction.x > 0.0f) {
        tex_x = SIRIUS_TILE_SIZE - 1 - tex_x;
    }
    if (ray->hit_horizontal == 1 && ray_direction.y < 0.0f) {
        tex_x = SIRIUS_TILE_SIZE - 1 - tex_x;
    }

    return tex_x;
}

static WallTextureType wall_texture_type(const Map *const map, const RayHit *const ray) {
    bool is_outside_map = (ray->hit_cell_x >= map->width) || (ray->hit_cell_y >= map->height);
    if (is_outside_map) {
        return WALL_TEXTURE_TYPE_WALL;
    }

    MapCellType cell = map->cells[ray->hit_cell_y * map->width + ray->hit_cell_x];
    return (cell == MAP_CELL_TYPE_WALL) ? WALL_TEXTURE_TYPE_WALL : WALL_TEXTURE_TYPE_BRICK;
}

static void wall_column_paint(Canvas *const canvas, unsigned int x, const Color *const tile_pixels,
                              int tex_x, const WallSlice *const slice, int hit_horizontal) {
    float tex_y_step = (float)SIRIUS_TILE_SIZE / slice->height;
    float tex_y = (float)(slice->start - slice->top) * tex_y_step;

    for (int y = slice->start; y <= slice->end; ++y) {
        int tex_y_row = (int)tex_y;
        if (tex_y_row > (SIRIUS_TILE_SIZE - 1)) {
            tex_y_row = SIRIUS_TILE_SIZE - 1;
        }

        tex_y += tex_y_step;
        Color color = tile_pixels[tex_y_row * SIRIUS_TILE_SIZE + tex_x];

        if (hit_horizontal == 1) {
            color = ColorBrightness(color, -0.65f);
        }
        canvas->buffer_color[y * SIRIUS_VIRTUAL_WINDOW_WIDTH + x] = color;
    }
}

static void clean_texture(Color *const buffer_color) {
    for (unsigned int i = 0; i < SIRIUS_VIRTUAL_WINDOW_AREA; ++i) {
        buffer_color[i] = BLACK;
    }
}

static void scanline_paint(Canvas *const canvas, const RaycastCamera *const camera, int y,
                           float dist, const Color *const pixels) {
    for (int x = 0; x < SIRIUS_VIRTUAL_WINDOW_WIDTH; ++x) {
        canvas->buffer_color[y * SIRIUS_VIRTUAL_WINDOW_WIDTH + x] =
            scanline_pixel_sample(camera, x, dist, pixels);
    }
}

static Color scanline_pixel_sample(const RaycastCamera *const camera, int x, float dist,
                                   const Color *const pixels) {
    float r0x = camera->direction.x - camera->plane.x;
    float r0y = camera->direction.y - camera->plane.y;
    float r1x = camera->direction.x + camera->plane.x;
    float r1y = camera->direction.y + camera->plane.y;

    float world_x = camera->position.x +
                    dist * (r0x + (r1x - r0x) * (float)x / (float)SIRIUS_VIRTUAL_WINDOW_WIDTH);
    float world_y = camera->position.y +
                    dist * (r0y + (r1y - r0y) * (float)x / (float)SIRIUS_VIRTUAL_WINDOW_WIDTH);

    float frac_x = world_x - floorf(world_x);
    float frac_y = world_y - floorf(world_y);

    int tex_x = (int)(frac_x * (float)SIRIUS_TILE_SIZE);
    int tex_y = (int)(frac_y * (float)SIRIUS_TILE_SIZE);

    if (tex_x > SIRIUS_TILE_SIZE - 1) {
        tex_x = SIRIUS_TILE_SIZE - 1;
    }
    if (tex_y > SIRIUS_TILE_SIZE - 1) {
        tex_y = SIRIUS_TILE_SIZE - 1;
    }

    return pixels[tex_y * SIRIUS_TILE_SIZE + tex_x];
}

static void fog_paint(Canvas *const canvas) {
    for (int x = 0; x < SIRIUS_VIRTUAL_WINDOW_WIDTH; ++x) {
        canvas->buffer_color[SIRIUS_HORIZON_SCREEN * SIRIUS_VIRTUAL_WINDOW_WIDTH + x] = RED;
    }
}

static void ceilings_paint(Canvas *const canvas, const RaycastCamera *const camera) {
    const Color *ceiling_pixels = resource_manager_ceiling_pixels(CEILING_TEXTURE_TYPE_CEILING);
    for (int y = 0; y < SIRIUS_HORIZON_SCREEN; ++y) {
        float dist =
            (0.5f * (float)SIRIUS_VIRTUAL_WINDOW_HEIGHT) / (float)((int)SIRIUS_HORIZON_SCREEN - y);
        scanline_paint(canvas, camera, y, dist, ceiling_pixels);
    }
}

static void floors_paint(Canvas *const canvas, const RaycastCamera *const camera) {
    const Color *floor_pixels = resource_manager_floor_pixels(FLOOR_TEXTURE_TYPE_FLOOR);
    for (int y = (SIRIUS_HORIZON_SCREEN + 1); y < SIRIUS_VIRTUAL_WINDOW_HEIGHT; ++y) {
        float dist = ((0.5f * (float)SIRIUS_VIRTUAL_WINDOW_HEIGHT) /
                      (float)(y - (int)SIRIUS_HORIZON_SCREEN));
        scanline_paint(canvas, camera, y, dist, floor_pixels);
    }
}

static void sprites_paint(Canvas *const canvas, const RaycastCamera *const camera) {
    const GameObjectList *const object_list = game_object_get();
    if (!object_list) {
        return;
    }

    float plane_x[SIRIUS_MAX_GAME_OBJECT_NUMBER] = {};
    float depth[SIRIUS_MAX_GAME_OBJECT_NUMBER] = {};
    unsigned int order[SIRIUS_MAX_GAME_OBJECT_NUMBER] = {};

    sprites_transform(camera, object_list, plane_x, depth);
    sprites_sort_by_depth(depth, order, object_list->count);

    for (unsigned int i = 0; i < object_list->count; ++i) {
        unsigned int index = order[i];
        sprite_paint(canvas, &object_list->objects[index], plane_x[index], depth[index]);
    }
}

static void sprites_transform(const RaycastCamera *const camera,
                              const GameObjectList *const object_list, float *const plane_x,
                              float *const depth) {
    float inv_det =
        1.0f / (camera->plane.x * camera->direction.y - camera->direction.x * camera->plane.y);

    for (unsigned int i = 0; i < object_list->count; ++i) {
        float relative_x = object_list->objects[i].position.x - camera->position.x;
        float relative_y = object_list->objects[i].position.y - camera->position.y;

        plane_x[i] =
            inv_det * (camera->direction.y * relative_x - camera->direction.x * relative_y);
        depth[i] = inv_det * (-camera->plane.y * relative_x + camera->plane.x * relative_y);
    }
}

static void sprites_sort_by_depth(const float *const depth, unsigned int *const order,
                                  unsigned int count) {
    for (unsigned int i = 0; i < count; ++i) {
        order[i] = i;
    }

    for (unsigned int i = 1; i < count; ++i) {
        unsigned int index = order[i];
        unsigned int j = i;
        while (j > 0 && depth[order[j - 1]] < depth[index]) {
            order[j] = order[j - 1];
            --j;
        }
        order[j] = index;
    }
}

static void sprite_paint(Canvas *const canvas, const GameObject *const object, float plane_x,
                         float depth) {
    if (depth <= 0.0f) {
        return;
    }

    const Sprite *const sprite = &object->sprite;
    if (!sprite->texture_atlas || !sprite->pixels_index ||
        sprite->pixels_index_active >= sprite->pixels_index_count) {
        return;
    }

    unsigned int atlas_index = (unsigned int)sprite->pixels_index[sprite->pixels_index_active];
    if (atlas_index >= sprite->texture_atlas->count) {
        return;
    }

    const Color *const pixels = sprite->texture_atlas->pixels[atlas_index];
    if (!pixels) {
        return;
    }

    float screen_x = ((float)SIRIUS_VIRTUAL_WINDOW_WIDTH * 0.5f) * (1.0f + plane_x / depth);
    float width_px = (float)SIRIUS_VIRTUAL_WINDOW_HEIGHT / depth;
    int x_start = (int)(screen_x - width_px * 0.5f);
    int x_end = (int)(screen_x + width_px * 0.5f);
    int y_bottom =
        (int)((int)SIRIUS_HORIZON_SCREEN + 0.5f * (float)SIRIUS_VIRTUAL_WINDOW_HEIGHT / depth);
    int y_top = (int)((int)SIRIUS_HORIZON_SCREEN -
                      (sprite->height_world - 0.5f) * (float)SIRIUS_VIRTUAL_WINDOW_HEIGHT / depth);
    if (y_bottom <= y_top) {
        return;
    }

    if (x_start < 0) {
        x_start = 0;
    }
    if (x_end > SIRIUS_VIRTUAL_WINDOW_WIDTH - 1) {
        x_end = SIRIUS_VIRTUAL_WINDOW_WIDTH - 1;
    }

    for (int x = x_start; x <= x_end; ++x) {
        if (depth >= canvas->zbuffer[x]) {
            continue; /* un muro lo tapa */
        }

        int tex_x =
            (int)(((float)x - (screen_x - width_px * 0.5f)) / width_px * (float)SIRIUS_TILE_SIZE);
        if (tex_x < 0) {
            tex_x = 0;
        }
        if (tex_x > SIRIUS_TILE_SIZE - 1) {
            tex_x = SIRIUS_TILE_SIZE - 1;
        }

        for (int y = y_top; y <= y_bottom; ++y) {
            if (y < 0 || y >= SIRIUS_VIRTUAL_WINDOW_HEIGHT) {
                continue;
            }

            int tex_y =
                (int)((float)(y - y_top) * (float)SIRIUS_TILE_SIZE / (float)(y_bottom - y_top + 1));
            if (tex_y > SIRIUS_TILE_SIZE - 1) {
                tex_y = SIRIUS_TILE_SIZE - 1;
            }

            Color color = pixels[tex_y * SIRIUS_TILE_SIZE + tex_x];
            if (color.a == 0) {
                continue;
            }

            canvas->buffer_color[y * SIRIUS_VIRTUAL_WINDOW_WIDTH + x] = color;
        }
    }
}
