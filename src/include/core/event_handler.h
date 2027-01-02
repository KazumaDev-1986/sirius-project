#ifndef CORE_EVENT_HANDLER_H
#define CORE_EVENT_HANDLER_H

#include "include/config.h"

typedef enum {
    EVENT_TYPE_SCREEN_CHANGE,
    EVENT_TYPE_PLAYER_ENTER_SECTOR,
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

#if defined(__cplusplus)
}
#endif

#endif // CORE_EVENT_HANDLER_H
