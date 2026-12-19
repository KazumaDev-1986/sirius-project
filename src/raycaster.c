#include "include/map.h"
#include "include/raycaster.h"
#include <math.h>

// *************************************
// Static functions declarated.
// *************************************

// *************************************
// Public functions implemented.
// *************************************
RayHit cast_ray(const Map *const map, Vector2 position, Vector2 direction, bool solid_doors) {
    RayHit ray = {0};

    unsigned int cell_x = floorf(position.x);
    unsigned int cell_y = floorf(position.y);

    float progress_x = (direction.x != 0.0f) ? fabsf(1.0f / direction.x) : INFINITY;
    float progress_y = (direction.y != 0.0f) ? fabsf(1.0f / direction.y) : INFINITY;

    int step_x = (direction.x > 0) ? 1 : -1;
    int step_y = (direction.y > 0) ? 1 : -1;

    float offset_x = (direction.x > 0) ? (cell_x + 1.0f - position.x) : (position.x - cell_x);
    float offset_y = (direction.y > 0) ? (cell_y + 1.0f - position.y) : (position.y - cell_y);

    if (offset_x == 0.0f) {
        offset_x = 1e-4f;
    }
    if (offset_y == 0.0f) {
        offset_y = 1e-4f;
    }

    float dist_x = offset_x * progress_x;
    float dist_y = offset_y * progress_y;

    unsigned int prev_x = cell_x;
    unsigned int prev_y = cell_y;

    for (;;) {
        prev_x = cell_x;
        prev_y = cell_y;

        if (dist_x < dist_y) {
            cell_x += step_x;
            dist_x += progress_x;
            ray.hit_horizontal = 0;

        } else {
            cell_y += step_y;
            dist_y += progress_y;
            ray.hit_horizontal = 1;
        }

        ray.hit_cell_x = cell_x;
        ray.hit_cell_y = cell_y;

        if (cell_x >= map->width || cell_y >= map->height) {
            break;
        }

        MapCellType cell = map->cells[cell_y * map->width + cell_x];

        if (map_cell_is_floor(cell)) {
            continue;
        }

        if (map_cell_is_door(cell)) {
            if (solid_doors) {
                ray.distance =
                    (ray.hit_horizontal == 0) ? (dist_x - progress_x) : (dist_y - progress_y);
                ray.hit_door = true;
                break;
            }

            const Door *door = &map->doors[cell_y * map->width + cell_x];
            float entry = (ray.hit_horizontal == 0) ? (dist_x - progress_x) : (dist_y - progress_y);
            float exit = (dist_x < dist_y) ? dist_x : dist_y;

            if (door->axis == DOOR_AXIS_X && direction.x != 0.0f) {
                float mid = ((float)cell_x + 0.5f - position.x) / direction.x;
                float along = position.y + mid * direction.y;
                if (mid >= entry && mid < exit && along >= (float)cell_y + door->open &&
                    along < (float)cell_y + 1.0f) {
                    ray.distance = mid;
                    ray.hit_door = true;
                    ray.hit_horizontal = 0;
                    break;
                }

            } else if (door->axis == DOOR_AXIS_Y && direction.y != 0.0f) {
                float mid = ((float)cell_y + 0.5f - position.y) / direction.y;
                float along = position.x + mid * direction.x;
                if (mid >= entry && mid < exit && along >= (float)cell_x + door->open &&
                    along < (float)cell_x + 1.0f) {
                    ray.distance = mid;
                    ray.hit_door = true;
                    ray.hit_horizontal = 1;
                    break;
                }
            }

            continue;
        }

        ray.hit_jamb = map_cell_is_door(map->cells[prev_y * map->width + prev_x]);
        break;
    }

    if (!ray.hit_door) {
        ray.distance = (ray.hit_horizontal == 0) ? dist_x - progress_x : dist_y - progress_y;
    }

    return ray;
}

// *************************************
// Static functions implemented.
// *************************************
