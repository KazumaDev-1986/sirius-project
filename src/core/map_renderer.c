#include "include/core/map_renderer.h"
#include "include/core/rl/raylib.h"

// *************************************
// Static functions declarated.
// *************************************
static bool create_sectors(MapRenderer *const renderer, const Map *const map);
static bool create_sector(MapRenderer *const renderer, const Sector *const sector);

static void models_draw(const MapRenderer *const renderer);

static Mesh generate_floor(int width, int height);

// *************************************
// Public functions implemented.
// *************************************
MapRenderer *map_renderer_load(const Map *const map) {
    MapRenderer *renderer = MemAlloc(sizeof(*renderer));
    if (!renderer) {
        TraceLog(LOG_ERROR, "[MapRenderer] Error to create.");
        return renderer;
    }
    *renderer = (MapRenderer){0};

    bool has_error = !create_sectors(renderer, map);
    if (has_error) {
        TraceLog(LOG_ERROR, "[MapRenderer] Error to create sector.");
        map_renderer_unload(&renderer);
        return nullptr;
    }

    return renderer;
}

void map_renderer_draw(const MapRenderer *const renderer) {
    models_draw(renderer);
}

void map_renderer_unload(MapRenderer **renderer_ptr) {
    if (!renderer_ptr || !(*renderer_ptr)) {
        return;
    }

    for (unsigned int i = 0; i < (*renderer_ptr)->count; ++i) {
        UnloadModel((*renderer_ptr)->data[i].model);
    }

    MemFree(*renderer_ptr);
    *renderer_ptr = nullptr;
}

// *************************************
// Static functions implemented.
// *************************************
static void models_draw(const MapRenderer *const renderer) {
    for (unsigned int i = 0; i < renderer->count; ++i) {
        const ModelData *const data = &renderer->data[i];
        DrawModel(data->model, data->position, data->scale, WHITE);
        DrawModelWires(data->model, data->position, data->scale, DARKGRAY);
    }
}

static bool create_sectors(MapRenderer *const renderer, const Map *const map) {

    for (unsigned int i = 0; i < (unsigned int)map->sectors_count; ++i) {
        const Sector *const sector = &map->sectors[i];
        bool created = create_sector(renderer, sector);
        if (!created) {
            return false;
        }
    }

    return true;
}

static bool create_sector(MapRenderer *const renderer, const Sector *const sector) {
    if (renderer->count >= CORE_MAX_MODELS_SIZE) {
        TraceLog(LOG_ERROR, "[MapRenderer] Error to create sector by size limit.");
        return false;
    }

    unsigned int index = renderer->count;
    Mesh mesh_floor = generate_floor(sector->width, sector->height);

    renderer->data[index].model = LoadModelFromMesh(mesh_floor);
    renderer->data[index].position = (Vector3){
        .x = sector->x,
        .y = sector->floor,
        .z = sector->z,
    };
    renderer->data[index].scale = 1.0f;

    ++renderer->count;

    return true;
}

static Mesh generate_floor(int width, int height) {
    Mesh mesh = {};

    mesh.vertexCount = (width + 1) * (height + 1);
    mesh.triangleCount = width * height * 2;

    mesh.vertices = MemAlloc(sizeof(*mesh.vertices) * mesh.vertexCount * 3);
    mesh.indices = MemAlloc(sizeof(*mesh.indices) * mesh.triangleCount * 3);

    float half_w = width / 2.0f;
    float half_h = height / 2.0f;

    for (int i = 0; i <= height; ++i) {
        for (int j = 0; j <= width; ++j) {
            int index = i * (width + 1) + j;

            float px = -half_w + j;
            float pz = -half_h + i;

            mesh.vertices[index * 3 + 0] = px;
            mesh.vertices[index * 3 + 1] = 0.0f;
            mesh.vertices[index * 3 + 2] = pz;
        }
    }

    int index_count = 0;
    for (int i = 0; i < width; ++i) {
        for (int j = 0; j < height; ++j) {
            int top_left = i * (width + 1) + j;
            int top_right = top_left + 1;
            int bottom_left = (i + 1) * (width + 1) + j;
            int bottom_right = bottom_left + 1;

            mesh.indices[index_count++] = top_left;
            mesh.indices[index_count++] = bottom_right;
            mesh.indices[index_count++] = top_right;

            mesh.indices[index_count++] = top_left;
            mesh.indices[index_count++] = bottom_left;
            mesh.indices[index_count++] = bottom_right;
        }
    }

    UploadMesh(&mesh, false);
    return mesh;
}
