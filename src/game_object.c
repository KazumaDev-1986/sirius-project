#include "include/event_handler.h"
#include "include/game_object.h"
#include "include/resource_manager.h"
#include "include/rl/raylib.h"

// *************************************
// Static data declarated.
// *************************************
static bool has_loaded_error = false;
static GameObjectList object_list = (GameObjectList){};

// *************************************
// Static functions declarated.
// *************************************
static void game_object_create(const void *ptr);
static void create_prop_game_object(const GameObjectData *data, unsigned int tile);

// *************************************
// Public functions implemented.
// *************************************
void game_object_subscriptions_builder(void) {
    event_handler_clean_by_type(EVENT_TYPE_GAME_OBJECT_CREATE);
    event_handler_subscribe(EVENT_TYPE_GAME_OBJECT_CREATE, &game_object_create);
}

void game_object_destroy(void) {
    has_loaded_error = false;

    if (!object_list.objects) {
        return;
    }

    for (unsigned int i = 0; i < object_list.count; ++i) {
        MemFree(object_list.objects[i].sprite.pixels_index);
        object_list.objects[i].sprite.pixels_index = nullptr;
    }

    MemFree(object_list.objects);
    object_list.objects = nullptr;
    object_list.count = 0;
}

bool game_object_get_has_loaded_error(void) {
    return has_loaded_error;
}

const GameObjectList *game_object_get(void) {
    return &object_list;
}

// *************************************
// Static functions implemented.
// *************************************
static void game_object_create(const void *ptr) {
    if (has_loaded_error) {
        return;
    }

    if (!ptr) {
        TraceLog(LOG_ERROR, "[GameObject] Error to create: null data.");
        has_loaded_error = true;
        return;
    }

    const GameObjectData *data = ptr;
    if (!object_list.objects) {
        GameObject *objects =
            MemAlloc(sizeof(*object_list.objects) * SIRIUS_MAX_GAME_OBJECT_NUMBER);
        if (!objects) {
            TraceLog(LOG_ERROR, "[GameObject] Error to create: out of memory.");
            has_loaded_error = true;
            return;
        }
        object_list.objects = objects;
    }

    if (object_list.count >= SIRIUS_MAX_GAME_OBJECT_NUMBER) {
        TraceLog(LOG_ERROR, "[GameObject] Error to create: object list is full.");
        has_loaded_error = true;
        return;
    }

    switch (data->type) {
        case GAME_OBJECT_TYPE_BARREL:
            create_prop_game_object(data, 0);
            break;
        case GAME_OBJECT_TYPE_PROP:
            create_prop_game_object(data, data->prop);
            break;
        default:
            break;
    }
}

static void create_prop_game_object(const GameObjectData *data, unsigned int tile) {
    unsigned int index = object_list.count;

    object_list.objects[index].position = data->position;
    object_list.objects[index].type = data->type;

    const ResourceManager *manager = resource_manager_get();
    object_list.objects[index].sprite.texture_atlas = &manager->props;
    int *pixels_index = MemAlloc(sizeof(int));
    if (!pixels_index) {
        TraceLog(LOG_ERROR, "[GameObject] Error to create prop: out of memory.");
        has_loaded_error = true;
        return;
    }
    object_list.objects[index].sprite.height_world = 1.0f;
    object_list.objects[index].sprite.pixels_index = pixels_index;
    object_list.objects[index].sprite.pixels_index[0] = (int)tile;
    object_list.objects[index].sprite.pixels_index_count = 1;
    object_list.objects[index].sprite.pixels_index_active = 0;

    ++object_list.count;
}
