#include "include/core/map_loader.h"
#include "include/core/map_renderer.h"
#include "include/core/rl/raylib.h"
#include "include/core/tile.h"
#include <math.h>

// *************************************
// Static data declarated.
// *************************************
static Texture floor_texture; // TODO: Remove
static Texture wall_texture;  // TODO: Remove

// *************************************
// Static functions declarated.
// *************************************
static bool is_floor(const Tile *const tiles, int width, int height, int x, int y);
static bool create_sectors(MapRenderer *const renderer, const Map *const map);
static bool create_sector(MapRenderer *const renderer, const Sector *const sector);

static void push_face(Mesh *const mesh, int *v_count, int *i_count, Vector3 v0, Vector3 v1,
                      Vector3 v2, Vector3 v3, Vector3 normal);

static void models_draw(const MapRenderer *const renderer);

static Mesh generate_floor(const Tile *const tiles, int width, int height);
static Mesh generate_wall(const Sector *const sector);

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

    Image floor_img = GenImageChecked(64, 64, 32, 32, GRAY, DARKGRAY);
    floor_texture = LoadTextureFromImage(floor_img);
    UnloadImage(floor_img);

    Image wall_img = GenImageChecked(64, 64, 32, 32, GRAY, ORANGE);
    wall_texture = LoadTextureFromImage(wall_img);
    UnloadImage(wall_img);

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

    for (unsigned int i = 0; i < (*renderer_ptr)->sector_count; ++i) {
        SectorModel *sector_model = &(*renderer_ptr)->sector[i];
        for (unsigned int j = 0; j < sector_model->model_count; ++j) {
            UnloadModel(sector_model->model[j]);
        }
    }

    UnloadTexture(floor_texture);
    UnloadTexture(wall_texture);

    MemFree(*renderer_ptr);
    *renderer_ptr = nullptr;
}

// *************************************
// Static functions implemented.
// *************************************
static bool is_floor(const Tile *const tiles, int width, int height, int x, int y) {
    if ((x < 0 || x >= width) || (y < 0 || y >= height)) {
        return false;
    }

    return tiles[y * width + x] == TILE_FLOOR;
}

static void models_draw(const MapRenderer *const renderer) {
    for (unsigned int i = 0; i < renderer->sector_count; ++i) {
        const SectorModel *const sector_model = &renderer->sector[i];

        for (unsigned int j = 0; j < sector_model->model_count; ++j) {
            DrawModel(sector_model->model[j], sector_model->position, sector_model->scale, WHITE);
            DrawModelWires(sector_model->model[j], sector_model->position, sector_model->scale,
                           DARKGRAY);
        }
    }
}

static bool create_sectors(MapRenderer *const renderer, const Map *const map) {

    for (unsigned int i = 0; i < (unsigned int)map->sectors_count; ++i) {
        const Sector *const sector = &map->sectors[i];
        bool has_error = !create_sector(renderer, sector);
        if (has_error) {
            return false;
        }
        ++renderer->sector_count;
    }

    return true;
}

static bool create_sector(MapRenderer *const renderer, const Sector *const sector) {
    if (renderer->sector_count >= CORE_MAX_SECTOR_MODEL_SIZE) {
        TraceLog(LOG_ERROR, "[MapRenderer] Error to create sector by size limit.");
        return false;
    }

    unsigned int sector_index = renderer->sector_count;
    // INFO: Create floor
    SectorModel *const sector_model = &renderer->sector[sector_index];
    int model_index = sector_model->model_count;
    if (model_index >= CORE_MAX_MODEL_SIZE) {
        return false;
    }

    Mesh floor_mesh = generate_floor(sector->tiles, sector->width, sector->height);
    if (!floor_mesh.vertices) {
        return false;
    }

    Model floor_model = LoadModelFromMesh(floor_mesh);
    sector_model->model[model_index] = floor_model;
    sector_model->model[model_index].materials[0].maps[MATERIAL_MAP_DIFFUSE].texture =
        floor_texture;
    ++sector_model->model_count;

    // INFO: Create walls.
    model_index = sector_model->model_count;
    if (model_index >= CORE_MAX_MODEL_SIZE) {
        return false;
    }
    Mesh wall_mesh = generate_wall(sector);
    if (wall_mesh.vertices) {
        Model wall_model = LoadModelFromMesh(wall_mesh);
        sector_model->model[model_index] = wall_model;
        sector_model->model[model_index].materials[0].maps[MATERIAL_MAP_DIFFUSE].texture =
            wall_texture;
        ++sector_model->model_count;
    }

    // ---
    renderer->sector[sector_index].position = (Vector3){
        .x = sector->x,
        .y = sector->floor,
        .z = sector->z,
    };
    renderer->sector[sector_index].scale = 1.0f;

    return true;
}

static Mesh generate_floor(const Tile *const tiles, int width, int height) {
    Mesh mesh = {};

    mesh.vertexCount = (width + 1) * (height + 1);
    mesh.triangleCount = width * height * 2;

    mesh.vertices = MemAlloc(sizeof(*mesh.vertices) * mesh.vertexCount * 3);
    mesh.normals = MemAlloc(sizeof(*mesh.normals) * mesh.vertexCount * 3);
    mesh.texcoords = MemAlloc(sizeof(*mesh.texcoords) * mesh.vertexCount * 2);

    mesh.indices = MemAlloc(sizeof(*mesh.indices) * mesh.triangleCount * 3);

    for (int i = 0; i <= height; ++i) {
        for (int j = 0; j <= width; ++j) {
            int index = i * (width + 1) + j;

            float px = j;
            float pz = i;

            mesh.vertices[index * 3 + 0] = px;
            mesh.vertices[index * 3 + 1] = 0.0f;
            mesh.vertices[index * 3 + 2] = pz;

            mesh.normals[index * 3 + 0] = 0.0f;
            mesh.normals[index * 3 + 1] = 1.0f;
            mesh.normals[index * 3 + 2] = 0.0f;

            mesh.texcoords[index * 2 + 0] = j;
            mesh.texcoords[index * 2 + 1] = i;
        }
    }

    int index_count = 0;
    int triangle_count = 0;
    for (int i = 0; i < height; ++i) {
        for (int j = 0; j < width; ++j) {
            if (!is_floor(tiles, width, height, j, i)) {
                continue;
            }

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

            triangle_count += 2;
        }
    }

    mesh.triangleCount = triangle_count;

    UploadMesh(&mesh, false);
    return mesh;
}

static void push_face(Mesh *const mesh, int *v_count, int *i_count, Vector3 v0, Vector3 v1,
                      Vector3 v2, Vector3 v3, Vector3 normal) {
    int base = *v_count;
    Vector3 vec[4] = {v0, v1, v2, v3};

    Vector2 uv[4] = {
        {0.0f, 1.0f},
        {1.0f, 1.0f},
        {1.0f, 0.0f},
        {0.0f, 0.0f},
    };

    for (int k = 0; k < 4; ++k) {
        int vi = (base + k) * 3;
        int ti = (base + k) * 2;

        mesh->vertices[vi + 0] = vec[k].x;
        mesh->vertices[vi + 1] = vec[k].y;
        mesh->vertices[vi + 2] = vec[k].z;

        mesh->normals[vi + 0] = normal.x;
        mesh->normals[vi + 1] = normal.y;
        mesh->normals[vi + 2] = normal.z;

        mesh->texcoords[ti + 0] = uv[k].x;
        mesh->texcoords[ti + 1] = uv[k].y;
    }

    mesh->indices[(*i_count)++] = (unsigned short)base + 0;
    mesh->indices[(*i_count)++] = (unsigned short)base + 1;
    mesh->indices[(*i_count)++] = (unsigned short)base + 2;

    mesh->indices[(*i_count)++] = (unsigned short)base + 0;
    mesh->indices[(*i_count)++] = (unsigned short)base + 2;
    mesh->indices[(*i_count)++] = (unsigned short)base + 3;

    *v_count += 4;
}

static Mesh generate_wall(const Sector *const sector) {
    Mesh mesh = {0};

    int side_faces = 0;
    int top_faces = 0;
    for (int i = 0; i < sector->height; ++i) {
        for (int j = 0; j < sector->width; ++j) {
            if (sector->tiles[i * sector->width + j] != TILE_WALL) {
                continue;
            }

            if (is_floor(sector->tiles, sector->width, sector->height, j, i - 1)) {
                ++side_faces;
            }
            if (is_floor(sector->tiles, sector->width, sector->height, j, i + 1)) {
                ++side_faces;
            }
            if (is_floor(sector->tiles, sector->width, sector->height, j - 1, i)) {
                ++side_faces;
            }
            if (is_floor(sector->tiles, sector->width, sector->height, j + 1, i)) {
                ++side_faces;
            }
            ++top_faces;
        }
    }

    if (side_faces == 0 || top_faces == 0) {
        return mesh;
    }

    int wall_height = (int)ceilf(sector->ceiling - sector->floor);
    if (wall_height <= 0) {
        return mesh;
    }

    int total_faces = (side_faces * wall_height) + top_faces;
    mesh.vertexCount = total_faces * 4;
    mesh.triangleCount = total_faces * 2;

    mesh.vertices = MemAlloc(sizeof(*mesh.vertices) * mesh.vertexCount * 3);
    mesh.normals = MemAlloc(sizeof(*mesh.normals) * mesh.vertexCount * 3);
    mesh.texcoords = MemAlloc(sizeof(*mesh.texcoords) * mesh.vertexCount * 2);
    mesh.indices = MemAlloc(sizeof(*mesh.indices) * mesh.triangleCount * 3);

    int v_count = 0;
    int i_count = 0;

    for (int k = 0; k < wall_height; ++k) {
        for (int i = 0; i < sector->height; ++i) {
            for (int j = 0; j < sector->width; ++j) {
                if (sector->tiles[i * sector->width + j] != TILE_WALL) {
                    continue;
                }

                float x0 = j;
                float x1 = x0 + 1.0f;
                float z0 = i;
                float z1 = z0 + 1.0f;
                float y0 = k;
                float y1 = y0 + 1.0f;

                // North (-Z)
                if (is_floor(sector->tiles, sector->width, sector->height, j, i - 1)) {
                    push_face(&mesh, &v_count, &i_count, (Vector3){x1, y0, z0},
                              (Vector3){x0, y0, z0}, (Vector3){x0, y1, z0}, (Vector3){x1, y1, z0},
                              (Vector3){0.0f, 0.0f, -1.0f});
                }

                // South (+Z)
                if (is_floor(sector->tiles, sector->width, sector->height, j, i + 1)) {
                    push_face(&mesh, &v_count, &i_count, (Vector3){x0, y0, z1},
                              (Vector3){x1, y0, z1}, (Vector3){x1, y1, z1}, (Vector3){x0, y1, z1},
                              (Vector3){0.0f, 0.0f, 1.0f});
                }

                // West (-X)
                if (is_floor(sector->tiles, sector->width, sector->height, j - 1, i)) {
                    push_face(&mesh, &v_count, &i_count, (Vector3){x0, y0, z0},
                              (Vector3){x0, y0, z1}, (Vector3){x0, y1, z1}, (Vector3){x0, y1, z0},
                              (Vector3){-1.0f, 0.0f, 0.0f});
                }

                // East (+X)
                if (is_floor(sector->tiles, sector->width, sector->height, j + 1, i)) {
                    push_face(&mesh, &v_count, &i_count, (Vector3){x1, y0, z1},
                              (Vector3){x1, y0, z0}, (Vector3){x1, y1, z0}, (Vector3){x1, y1, z1},
                              (Vector3){1.0f, 0.0f, 0.0f});
                }

                if (k == (wall_height - 1)) {
                    push_face(&mesh, &v_count, &i_count, (Vector3){x0, y1, z1},
                              (Vector3){x1, y1, z1}, (Vector3){x1, y1, z0}, (Vector3){x0, y1, z0},
                              (Vector3){0.0f, 1.0f, 0.0f});
                }
            }
        }
    }

    UploadMesh(&mesh, false);
    return mesh;
}
