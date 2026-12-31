#include "include/core/map_renderer.h"
#include "include/core/rl/raylib.h"

// *************************************
// Static functions declarated.
// *************************************
static Vector3 vec[] = {
    {0.5f, 0.5f, -0.5f},
    {-0.5f, 0.5f, -0.5f},
    {-0.5f, -0.5f, -0.5f},
    {0.5f, -0.5f, -0.5f},
};

static Vector3 vec1[] = {
    {0.5f, 0.5f, 0.5f},
    {-0.5f, 0.5f, 0.5f},
    {-0.5f, -0.5f, 0.5f},
    {0.5f, -0.5f, 0.5f},
};

static Vector3 vec2[] = {
    {0.5f, 0.5f, 0.5f},
    {-0.5f, 0.5f, 0.5f},
    {-0.5f, 0.5f, -0.5f},
    {0.5f, 0.5f, -0.5f},
};

static Vector3 vec3[] = {
    {0.5f, -0.5f, 0.5f},
    {-0.5f, -0.5f, 0.5f},
    {-0.5f, -0.5f, -0.5f},
    {0.5f, -0.5f, -0.5f},
};

static Vector3 vec4[] = {
    {0.5f, 0.5f, 0.5f},
    {0.5f, 0.5f, -0.5f},
    {0.5f, -0.5f, -0.5f},
    {0.5f, -0.5f, 0.5f},
};

static Vector3 vec5[] = {
    {-0.5f, 0.5f, 0.5f},
    {-0.5f, 0.5f, -0.5f},
    {-0.5f, -0.5f, -0.5f},
    {-0.5f, -0.5f, 0.5f},
};

// *************************************
// Public functions implemented.
// *************************************
void map_renderer([[maybe_unused]] const Map *const map) {
    // Face - 0
    DrawTriangle3D(vec[0], vec[3], vec[1], YELLOW);
    DrawTriangle3D(vec[1], vec[3], vec[2], YELLOW);
    // Face - 1
    DrawTriangle3D(vec1[1], vec1[3], vec1[0], RED);
    DrawTriangle3D(vec1[2], vec1[3], vec1[1], RED);
    // Face - 2
    DrawTriangle3D(vec2[0], vec2[3], vec2[1], GREEN);
    DrawTriangle3D(vec2[1], vec2[3], vec2[2], GREEN);
    // Face - 3
    DrawTriangle3D(vec3[1], vec3[3], vec3[0], ORANGE);
    DrawTriangle3D(vec3[2], vec3[3], vec3[1], ORANGE);
    // Face - 4
    DrawTriangle3D(vec4[0], vec4[3], vec4[1], BLUE);
    DrawTriangle3D(vec4[1], vec4[3], vec4[2], BLUE);
    // Face - 5
    DrawTriangle3D(vec5[1], vec5[3], vec5[0], PURPLE);
    DrawTriangle3D(vec5[2], vec5[3], vec5[1], PURPLE);
}

void map_renderer_unload(void) {
    // TODO
}

// *************************************
// Static functions implemented.
// *************************************
