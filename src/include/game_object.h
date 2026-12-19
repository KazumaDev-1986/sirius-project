#ifndef SIRIUS_GAME_OBJECT_H
#define SIRIUS_GAME_OBJECT_H

#include "include/rl/raylib.h"
#include "include/sprite.h"

#define SIRIUS_MAX_GAME_OBJECT_NUMBER 64

typedef enum {
    GAME_OBJECT_TYPE_BARREL = 0,
    GAME_OBJECT_TYPE_PROP = 1,

} GameObjectType;

typedef struct {
    Sprite sprite;
    Vector2 position;
    GameObjectType type;

} GameObject;

typedef struct {
    GameObjectType type;
    Vector2 position;
    unsigned int prop;

} GameObjectData;

typedef struct {
    GameObject *objects;
    unsigned int count;

} GameObjectList;

#if defined(__cplusplus)
extern "C" {
#endif
void game_object_subscriptions_builder(void);
void game_object_destroy(void);
bool game_object_get_has_loaded_error(void);
const GameObjectList *game_object_get(void);

#if defined(__cplusplus)
}
#endif

#endif // SIRIUS_GAME_OBJECT_H
