#ifndef UI_H
#define UI_H

#include "game.h"
#include "midi_file.h"

#define UI_MAX_FEEDBACK 16

typedef struct {
    char text[32];
    float x, y;
    float ttl_sec;      /* remaining time to live */
    unsigned int color; /* 0xRRGGBB */
} ui_feedback_t;

typedef struct {
    void *window;       /* SDL_Window* */
    void *renderer;     /* SDL_Renderer* */
    int width;
    int height;
    ui_feedback_t feedback[UI_MAX_FEEDBACK];
    float key_glow[128];        /* per-MIDI-note highlight intensity 0..1 */
    unsigned int key_color[128];
    double last_frame_time;
} ui_context_t;

typedef enum {
    UI_ACTION_NONE,
    UI_ACTION_QUIT,
    UI_ACTION_TOGGLE_PAUSE,
    UI_ACTION_RESTART,
} ui_action_t;

/* Initialize SDL2 window. Returns 0 on success. */
int ui_init(ui_context_t *ui, int width, int height);

/* Drain SDL events; returns the highest-priority requested action. */
ui_action_t ui_poll_events(ui_context_t *ui);

/* Render one frame of game state. */
void ui_render(ui_context_t *ui,
               game_state_t *game,
               midi_file_t *song,
               double playhead_time_sec,
               int paused);

/* Queue floating feedback text ("+100", "PERFECT") at pixel (x, y). */
void ui_show_feedback(ui_context_t *ui, const char *text, int x, int y);

/* Light up the on-screen piano key for a MIDI note. color = 0xRRGGBB. */
void ui_highlight_key(ui_context_t *ui, int midi_note, unsigned int color);

/* Render the end-of-song summary screen (blocks until keypress/quit). */
void ui_show_results(ui_context_t *ui, game_state_t *game);

/* Cleanup */
void ui_close(ui_context_t *ui);

#endif
