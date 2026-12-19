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
static int horizon_px = SIRIUS_VIRTUAL_WINDOW_HEIGHT / 2;
static float eye_height = 0.5f;

// *************************************
// Static functions declarated.
// *************************************
static void fog_paint(Canvas *const canvas);
static float fog_factor(float distance);
static Color fog_apply(Color color, float factor);
static void ceilings_paint(Canvas *const canvas, const Map *const map,
                           const RaycastCamera *const camera);
static void floors_paint(Canvas *const canvas, const Map *const map,
                         const RaycastCamera *const camera);
static void scanline_paint(Canvas *const canvas, const Map *const map,
                           const RaycastCamera *const camera, int y, float dist, bool is_ceiling);
static Color scanline_pixel_sample(const Map *const map, const RaycastCamera *const camera, int x,
                                   float dist, bool is_ceiling);

static void walls_paint(Canvas *const canvas, const Map *const map,
                        const RaycastCamera *const camera);
static Vector2 ray_direction_for_column(const RaycastCamera *const camera, unsigned int x);
static WallSlice wall_slice_project(const RayHit *const ray);
static int wall_texture_x(const RaycastCamera *const camera, const RayHit *const ray,
                          Vector2 ray_direction);
static int door_texture_x(const Map *const map, const RaycastCamera *const camera,
                          const RayHit *const ray, Vector2 ray_direction);
static void wall_column_paint(Canvas *const canvas, unsigned int x, const Color *const tile_pixels,
                              int tex_x, const WallSlice *const slice, const RayHit *const ray);

static void sprites_paint(Canvas *const canvas, const RaycastCamera *const camera);
static void sprites_transform(const RaycastCamera *const camera,
                              const GameObjectList *const object_list, float *const plane_x,
                              float *const depth);
static void sprites_sort_by_depth(const float *const depth, unsigned int *const order,
                                  unsigned int count);
static const Color *sprite_frame_pixels(const Sprite *const sprite);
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

    result.data = canvas;
    result.ok = true;

#if defined(SIRIUS_DEBUG)
    TraceLog(LOG_DEBUG, "[Canvas] Canvas pointer created successfully.");
#endif

    return result;
}

void canvas_update(Canvas *const canvas, const Map *const map, const RaycastCamera *const camera) {
    horizon_px = SIRIUS_VIRTUAL_WINDOW_HEIGHT / 2 + (int)camera->pitch_px;
    eye_height = camera->eye_height;

    fog_paint(canvas);
    ceilings_paint(canvas, map, camera);
    floors_paint(canvas, map, camera);
    walls_paint(canvas, map, camera);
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
static void fog_paint(Canvas *const canvas) {
    for (int x = 0; x < SIRIUS_VIRTUAL_WINDOW_WIDTH; ++x) {
        canvas->buffer_color[horizon_px * SIRIUS_VIRTUAL_WINDOW_WIDTH + x] = RED;
    }
}

static float fog_factor(float distance) {
    float factor = 1.0f - distance / SIRIUS_FOG_MAX_DISTANCE;
    return (factor < SIRIUS_FOG_MIN_LIGHT) ? SIRIUS_FOG_MIN_LIGHT : factor;
}

static Color fog_apply(Color color, float factor) {
    color.r = (unsigned char)(color.r * factor);
    color.g = (unsigned char)(color.g * factor);
    color.b = (unsigned char)(color.b * factor);
    return color;
}

static void ceilings_paint(Canvas *const canvas, const Map *const map,
                           const RaycastCamera *const camera) {
    for (int y = 0; y < horizon_px; ++y) {
        float dist =
            ((1.0f - eye_height) * (float)SIRIUS_VIRTUAL_WINDOW_HEIGHT) / (float)(horizon_px - y);
        scanline_paint(canvas, map, camera, y, dist, true);
    }
}

static void floors_paint(Canvas *const canvas, const Map *const map,
                         const RaycastCamera *const camera) {
    for (int y = (horizon_px + 1); y < SIRIUS_VIRTUAL_WINDOW_HEIGHT; ++y) {
        float dist = (eye_height * (float)SIRIUS_VIRTUAL_WINDOW_HEIGHT) / (float)(y - horizon_px);
        scanline_paint(canvas, map, camera, y, dist, false);
    }
}

static void scanline_paint(Canvas *const canvas, const Map *const map,
                           const RaycastCamera *const camera, int y, float dist, bool is_ceiling) {
    float fog = fog_factor(dist);
    for (int x = 0; x < SIRIUS_VIRTUAL_WINDOW_WIDTH; ++x) {
        Color color = scanline_pixel_sample(map, camera, x, dist, is_ceiling);
        canvas->buffer_color[y * SIRIUS_VIRTUAL_WINDOW_WIDTH + x] = fog_apply(color, fog);
    }
}

static Color scanline_pixel_sample(const Map *const map, const RaycastCamera *const camera, int x,
                                   float dist, bool is_ceiling) {
    float plane_x = 2.0f * (float)x / SIRIUS_VIRTUAL_WINDOW_WIDTH - 1.0f;
    float world_x = camera->position.x + dist * (camera->direction.x + camera->plane.x * plane_x);
    float world_y = camera->position.y + dist * (camera->direction.y + camera->plane.y * plane_x);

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

    int tile_x = (int)floorf(world_x);
    int tile_y = (int)floorf(world_y);
    int tile = -1;
    if (tile_x >= 0 && tile_x < (int)map->width && tile_y >= 0 && tile_y < (int)map->height) {
        MapCellType cell = map->cells[tile_y * map->width + tile_x];
        tile = map_floor_tile(cell);
    }

    const ResourceManager *manager = resource_manager_get();
    if (!manager) {
        return BLACK;
    }

    const TextureAtlas *const atlas = is_ceiling ? &manager->ceilings : &manager->floors;
    const Color *pixels = resource_manager_atlas_pixels(atlas, tile);
    if (!pixels) {
        pixels = resource_manager_atlas_pixels(atlas, 0);
    }
    if (!pixels) {
        return BLACK;
    }

    return pixels[tex_y * SIRIUS_TILE_SIZE + tex_x];
}

static void walls_paint(Canvas *const canvas, const Map *const map,
                        const RaycastCamera *const camera) {
    const ResourceManager *manager = resource_manager_get();
    if (!manager) {
        return;
    }

    const int jamb_tile = map_door_jamb_tile();

    for (unsigned int x = 0; x < SIRIUS_VIRTUAL_WINDOW_WIDTH; ++x) {
        Vector2 ray_direction = ray_direction_for_column(camera, x);
        RayHit ray = cast_ray(map, camera->position, ray_direction, false);
        canvas->zbuffer[x] = ray.distance;

        WallSlice slice = wall_slice_project(&ray);
        int tex_x = ray.hit_door ? door_texture_x(map, camera, &ray, ray_direction)
                                 : wall_texture_x(camera, &ray, ray_direction);

        const Color *tile_pixels = nullptr;
        if (ray.hit_door) {
            MapCellType cell = map->cells[ray.hit_cell_y * map->width + ray.hit_cell_x];
            tile_pixels = resource_manager_atlas_pixels(&manager->doors, map_door_tile(cell));

        } else if ((ray.hit_cell_x >= map->width) || (ray.hit_cell_y >= map->height)) {
            tile_pixels = resource_manager_atlas_pixels(&manager->walls, 0);

        } else {
            MapCellType cell = map->cells[ray.hit_cell_y * map->width + ray.hit_cell_x];
            tile_pixels = resource_manager_atlas_pixels(&manager->walls, map_wall_tile(cell));
        }

        if (ray.hit_jamb) {
            const Color *jamb_pixels = resource_manager_atlas_pixels(&manager->walls, jamb_tile);
            if (jamb_pixels) {
                tile_pixels = jamb_pixels;
            }
        }

        if (!tile_pixels) {
            continue;
        }

        wall_column_paint(canvas, x, tile_pixels, tex_x, &slice, &ray);
    }
}

static Vector2 ray_direction_for_column(const RaycastCamera *const camera, unsigned int x) {
    float plane_x = 2.0f * (float)x / SIRIUS_VIRTUAL_WINDOW_WIDTH - 1.0f;
    return (Vector2){
        camera->direction.x + camera->plane.x * plane_x,
        camera->direction.y + camera->plane.y * plane_x,
    };
}

static WallSlice wall_slice_project(const RayHit *const ray) {
    WallSlice slice = {0};

    slice.height = (float)SIRIUS_VIRTUAL_WINDOW_HEIGHT / ray->distance;
    slice.top = (int)(horizon_px - (1.0f - eye_height) * slice.height);
    slice.start = slice.top;
    slice.end = (int)(horizon_px + eye_height * slice.height);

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
    float wall_x = ray->hit_horizontal ? (camera->position.x + ray->distance * ray_direction.x)
                                       : (camera->position.y + ray->distance * ray_direction.y);

    wall_x -= floorf(wall_x);
    int tex_x = (int)(wall_x * (float)SIRIUS_TILE_SIZE);
    if (tex_x > (SIRIUS_TILE_SIZE - 1)) {
        tex_x = SIRIUS_TILE_SIZE - 1;
    }

    if (!ray->hit_horizontal && ray_direction.x > 0.0f) {
        tex_x = SIRIUS_TILE_SIZE - 1 - tex_x;
    }
    if (ray->hit_horizontal && ray_direction.y < 0.0f) {
        tex_x = SIRIUS_TILE_SIZE - 1 - tex_x;
    }

    return tex_x;
}

static int door_texture_x(const Map *const map, const RaycastCamera *const camera,
                          const RayHit *const ray, Vector2 ray_direction) {
    float along = (ray->hit_horizontal == 0)
                      ? (camera->position.y + ray->distance * ray_direction.y)
                      : (camera->position.x + ray->distance * ray_direction.x);
    int cell = (ray->hit_horizontal == 0) ? (int)ray->hit_cell_y : (int)ray->hit_cell_x;
    float open = map_door_open(map, ray->hit_cell_x, ray->hit_cell_y);

    int tex_x = (int)((along - (float)cell - open) * (float)SIRIUS_TILE_SIZE);
    if (tex_x < 0) {
        tex_x = 0;
    }
    if (tex_x > SIRIUS_TILE_SIZE - 1) {
        tex_x = SIRIUS_TILE_SIZE - 1;
    }

    return tex_x;
}

static void wall_column_paint(Canvas *const canvas, unsigned int x, const Color *const tile_pixels,
                              int tex_x, const WallSlice *const slice, const RayHit *const ray) {
    float tex_y_step = (float)SIRIUS_TILE_SIZE / slice->height;
    float tex_y = (float)(slice->start - slice->top) * tex_y_step;
    float fog = fog_factor(ray->distance);

    for (int y = slice->start; y <= slice->end; ++y) {
        int tex_y_row = (int)tex_y;
        if (tex_y_row > (SIRIUS_TILE_SIZE - 1)) {
            tex_y_row = SIRIUS_TILE_SIZE - 1;
        }

        tex_y += tex_y_step;
        Color color = tile_pixels[tex_y_row * SIRIUS_TILE_SIZE + tex_x];

        if (ray->hit_horizontal) {
            color = ColorBrightness(color, -0.65f);
        }
        canvas->buffer_color[y * SIRIUS_VIRTUAL_WINDOW_WIDTH + x] = fog_apply(color, fog);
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

static const Color *sprite_frame_pixels(const Sprite *const sprite) {
    if (!sprite->texture_atlas || !sprite->pixels_index ||
        sprite->pixels_index_active >= sprite->pixels_index_count) {
        return nullptr;
    }

    unsigned int atlas_index = (unsigned int)sprite->pixels_index[sprite->pixels_index_active];
    if (atlas_index >= sprite->texture_atlas->count) {
        if (sprite->texture_atlas->count == 0) {
            return nullptr;
        }

        atlas_index = 0;
    }

    return sprite->texture_atlas->pixels[atlas_index];
}

static void sprite_paint(Canvas *const canvas, const GameObject *const object, float plane_x,
                         float depth) {
    if (depth <= 0.0f) {
        return;
    }

    const Sprite *const sprite = &object->sprite;
    const Color *const pixels = sprite_frame_pixels(sprite);
    if (!pixels) {
        return;
    }

    float screen_x = ((float)SIRIUS_VIRTUAL_WINDOW_WIDTH * 0.5f) * (1.0f + plane_x / depth);
    float width_px = (float)SIRIUS_VIRTUAL_WINDOW_HEIGHT / depth;
    int x_start = (int)(screen_x - width_px * 0.5f);
    int x_end = (int)(screen_x + width_px * 0.5f);
    int y_bottom = (int)(horizon_px + eye_height * (float)SIRIUS_VIRTUAL_WINDOW_HEIGHT / depth);
    int y_top = (int)(horizon_px - (sprite->height_world - eye_height) *
                                       (float)SIRIUS_VIRTUAL_WINDOW_HEIGHT / depth);
    if (y_bottom <= y_top) {
        return;
    }

    if (x_start < 0) {
        x_start = 0;
    }
    if (x_end > SIRIUS_VIRTUAL_WINDOW_WIDTH - 1) {
        x_end = SIRIUS_VIRTUAL_WINDOW_WIDTH - 1;
    }

    float fog = fog_factor(depth);

    for (int x = x_start; x <= x_end; ++x) {
        if (depth >= canvas->zbuffer[x]) {
            continue;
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

            canvas->buffer_color[y * SIRIUS_VIRTUAL_WINDOW_WIDTH + x] = fog_apply(color, fog);
        }
    }
}
