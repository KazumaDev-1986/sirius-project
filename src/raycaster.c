#include "include/map.h"
#include "include/raycaster.h"
#include <math.h>

// *************************************
// Static functions declarated.
// *************************************

// *************************************
// Public functions implemented.
// *************************************
RayHit cast_ray(const Map *const map, Vector2 position, Vector2 direction) {
    RayHit ray = {0};

    unsigned int cell_x = floorf(position.x);
    unsigned int cell_y = floorf(position.y);

    float progress_x = (direction.x != 0.0f) ? fabsf(1.0f / direction.x) : INFINITY;
    float progress_y = (direction.y != 0.0f) ? fabsf(1.0f / direction.y) : INFINITY;

    int step_x = (direction.x > 0) ? 1 : -1;
    int step_y = (direction.y > 0) ? 1 : -1;

    float dist_x =
        ((direction.x > 0) ? (cell_x + 1.0f - position.x) : (position.x - cell_x)) * progress_x;
    float dist_y =
        ((direction.y > 0) ? (cell_y + 1.0f - position.y) : (position.y - cell_y)) * progress_y;

    for (;;) {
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

        unsigned int index = cell_y * map->width + cell_x;
        if (map->cells[index] != MAP_CELL_TYPE_GROUND) {
            break;
        }
    }

    ray.distance = (ray.hit_horizontal == 0) ? dist_x - progress_x : dist_y - progress_y;

    return ray;
}

// *************************************
// Static functions implemented.
// *************************************
