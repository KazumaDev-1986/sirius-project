#ifndef SIRIUS_SCREEN_H
#define SIRIUS_SCREEN_H

typedef enum {
    SCREEN_TYPE_UNDEFINED,
    SCREEN_TYPE_MENU,
    SCREEN_TYPE_CANVAS,

} ScreenType;

typedef struct {
    void (*update)(void *);
    void (*draw)(void *);
    void (*destroy)(void *);
    ScreenType (*get_next_screen_type)(void *);

} ScreenVTable;

typedef struct {
    ScreenVTable *vtable;
    void *data;

} Screen;

typedef struct {
    ScreenType type;
    ScreenType next_type;

} MenuScreen;

typedef struct {
    ScreenType type;
    ScreenType next_type;

} CanvasScreen;

#if defined(__cplusplus)
extern "C" {
#endif
void screen_init_to_type(Screen *const screen, ScreenType type);
void screen_verify_and_change(Screen *const screen);
void screen_update(Screen *const screen);
void screen_draw(const Screen *const screen);
void screen_destroy(Screen *const screen);

void menu_screen_init(Screen *const screen);
void canvas_screen_init(Screen *const screen);

#if defined(__cplusplus)
}
#endif

#endif // SIRIUS_SCREEN_H
