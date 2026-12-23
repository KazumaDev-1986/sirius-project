#include "include/core/ray.h"
#include <math.h>

// *************************************
// Static functions declarated.
// *************************************

// *************************************
// Public functions implemented.
// *************************************
RayHit ray_cast(float pos_x, float pos_y, float dir_x, float dir_y, const Map *const map) {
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

// *************************************
// Static functions implemented.
// *************************************
