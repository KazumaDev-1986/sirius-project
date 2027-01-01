#ifndef CORE_MAP_RENDERER_H
#define CORE_MAP_RENDERER_H

#include "include/core/map_loader.h"
#include "include/core/rl/raylib.h"

#define CORE_MAX_MODEL_SIZE 10
#define CORE_MAX_SECTOR_MODEL_SIZE 10

typedef struct {
  Model model[CORE_MAX_MODEL_SIZE];
  unsigned int model_count;
  Vector3 position;
  float scale;
  
}SectorModel;

typedef struct {
  SectorModel sector[CORE_MAX_SECTOR_MODEL_SIZE];
  unsigned int sector_count;
  
} MapRenderer;


#if defined(__cplusplus)
#endif

MapRenderer *map_renderer_load(const Map* const map);
void map_renderer_draw(const MapRenderer *const renderer);
void map_renderer_unload(MapRenderer **renderer_ptr);

#if defined(__cplusplus)
#endif

#endif // CORE_MAP_RENDERER_H
