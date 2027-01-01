#ifndef CORE_MAP_RENDERER_H
#define CORE_MAP_RENDERER_H

#include "include/core/map_loader.h"
#include "include/core/rl/raylib.h"

#define CORE_MAX_MODELS_SIZE 10

typedef struct {
  Model model;
  Vector3 position;
  float scale;
  
} ModelData;

typedef struct {
  ModelData data[CORE_MAX_MODELS_SIZE];
  unsigned int count;
  
} MapRenderer;


#if defined(__cplusplus)
#endif

MapRenderer *map_renderer_load(const Map* const map);
void map_renderer_draw(const MapRenderer *const renderer);
void map_renderer_unload(MapRenderer **renderer_ptr);

#if defined(__cplusplus)
#endif

#endif // CORE_MAP_RENDERER_H
