#ifndef SIRIUS_EVENT_HANDLER_H
#define SIRIUS_EVENT_HANDLER_H

#include "config.h"

typedef enum {
    EVENT_TYPE_SCREEN_CHANGE,
    EVENT_TYPE_PLAYER_MOVEMENT,
    EVENT_TYPE_GAME_OBJECT_CREATE,
    EVENT_TYPE_COUNT,
} EventType;

typedef void (*EventCallback)(const void *);

typedef struct {
    EventCallback callback[SIRIUS_MAX_SUBSCRIBER];
    unsigned int count;

} EventChannel;

#if defined(__cplusplus)
extern "C" {
#endif

void event_handler_subscribe(EventType type, EventCallback callback);
void event_handler_emit(EventType type, const void *data);
void event_handler_clean_by_type(EventType type);

#if defined(__cplusplus)
}
#endif

#endif // SIRIUS_EVENT_HANDLER_H
