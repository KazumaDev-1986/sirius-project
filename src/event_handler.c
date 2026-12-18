#include "include/config.h"
#include "include/event_handler.h"
#include "include/rl/raylib.h"

// *************************************
// Static data declared.
// *************************************
static EventChannel channels[EVENT_TYPE_COUNT] = {};

// *************************************
// Static functions declared.
// *************************************
static bool is_valid_event_type(EventType type);

// *************************************
// Public functions implemented.
// *************************************
void event_handler_subscribe(EventType type, EventCallback callback) {
    if (!is_valid_event_type(type)) {
        TraceLog(LOG_ERROR, "[EventHandler] Error to subscribe: invalid event type %d.", (int)type);
        return;
    }

    if (!callback) {
        TraceLog(LOG_ERROR, "[EventHandler] Error to subscribe: null callback.");
        return;
    }

    EventChannel *channel = &channels[type];

    for (unsigned int i = 0; i < channel->count; ++i) {
        if (channel->callback[i] == callback) {
            return;
        }
    }

    if (channel->count >= SIRIUS_MAX_SUBSCRIBER) {
        TraceLog(LOG_ERROR, "[EventHandler] Error to subscribe: channel %d is full.", (int)type);
        return;
    }

    unsigned int index = channel->count;
    channel->callback[index] = callback;
    ++channel->count;
}

void event_handler_emit(EventType type, const void *data) {
    if (!is_valid_event_type(type)) {
        TraceLog(LOG_ERROR, "[EventHandler] Error to emit: invalid event type %d.", (int)type);
        return;
    }

    EventChannel channel = channels[type];

    for (unsigned int i = 0; i < channel.count; ++i) {
        channel.callback[i](data);
    }
}

void event_handler_clean_by_type(EventType type) {
    if (!is_valid_event_type(type)) {
        TraceLog(LOG_ERROR, "[EventHandler] Error to clean: invalid event type %d.", (int)type);
        return;
    }

    for (unsigned int i = 0; i < SIRIUS_MAX_SUBSCRIBER; ++i) {
        channels[type].callback[i] = nullptr;
    }
    channels[type].count = 0;
}

// *************************************
// Static functions implemented.
// *************************************
static bool is_valid_event_type(EventType type) {
    return ((unsigned int)type >= 0) && ((unsigned int)type < (int)EVENT_TYPE_COUNT);
}
