#include "ui.h"

#include <stdio.h>
#include <string.h>

#include <SDL.h>

/* ------------------------------------------------------------------ */
/* Built-in 5x7 bitmap font (no TTF dependency). Each glyph is 7 rows  */
/* of 5 bits, MSB = leftmost pixel. Uppercase + digits + punctuation.  */
/* ------------------------------------------------------------------ */

typedef struct {
    char c;
    unsigned char rows[7];
} glyph_t;

static const glyph_t FONT[] = {
    {' ', {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}},
    {'!', {0x04, 0x04, 0x04, 0x04, 0x04, 0x00, 0x04}},
    {'%', {0x19, 0x1A, 0x02, 0x04, 0x08, 0x0B, 0x13}},
    {'+', {0x00, 0x04, 0x04, 0x1F, 0x04, 0x04, 0x00}},
    {'-', {0x00, 0x00, 0x00, 0x1F, 0x00, 0x00, 0x00}},
    {'.', {0x00, 0x00, 0x00, 0x00, 0x00, 0x0C, 0x0C}},
    {'/', {0x01, 0x02, 0x02, 0x04, 0x08, 0x08, 0x10}},
    {':', {0x00, 0x0C, 0x0C, 0x00, 0x0C, 0x0C, 0x00}},
    {'0', {0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E}},
    {'1', {0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E}},
    {'2', {0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F}},
    {'3', {0x1F, 0x02, 0x04, 0x02, 0x01, 0x11, 0x0E}},
    {'4', {0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02}},
    {'5', {0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E}},
    {'6', {0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E}},
    {'7', {0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08}},
    {'8', {0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E}},
    {'9', {0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C}},
    {'A', {0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11}},
    {'B', {0x1E, 0x11, 0x11, 0x1E, 0x11, 0x11, 0x1E}},
    {'C', {0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E}},
    {'D', {0x1C, 0x12, 0x11, 0x11, 0x11, 0x12, 0x1C}},
    {'E', {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F}},
    {'F', {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10}},
    {'G', {0x0E, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0F}},
    {'H', {0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11}},
    {'I', {0x0E, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E}},
    {'J', {0x07, 0x02, 0x02, 0x02, 0x02, 0x12, 0x0C}},
    {'K', {0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11}},
    {'L', {0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F}},
    {'M', {0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11}},
    {'N', {0x11, 0x11, 0x19, 0x15, 0x13, 0x11, 0x11}},
    {'O', {0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}},
    {'P', {0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10}},
    {'Q', {0x0E, 0x11, 0x11, 0x11, 0x15, 0x12, 0x0D}},
    {'R', {0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11}},
    {'S', {0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E}},
    {'T', {0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04}},
    {'U', {0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}},
    {'V', {0x11, 0x11, 0x11, 0x11, 0x11, 0x0A, 0x04}},
    {'W', {0x11, 0x11, 0x11, 0x15, 0x15, 0x15, 0x0A}},
    {'X', {0x11, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x11}},
    {'Y', {0x11, 0x11, 0x0A, 0x04, 0x04, 0x04, 0x04}},
    {'Z', {0x1F, 0x01, 0x02, 0x04, 0x08, 0x10, 0x1F}},
};

static const unsigned char *glyph_rows(char c) {
    if (c >= 'a' && c <= 'z')
        c = (char)(c - 'a' + 'A');
    for (size_t i = 0; i < sizeof(FONT) / sizeof(FONT[0]); i++)
        if (FONT[i].c == c)
            return FONT[i].rows;
    return FONT[0].rows; /* unknown -> blank */
}

static void set_color(SDL_Renderer *r, unsigned int rgb, Uint8 alpha) {
    SDL_SetRenderDrawColor(r, (Uint8)(rgb >> 16), (Uint8)(rgb >> 8),
                           (Uint8)rgb, alpha);
}

/* Draw text at (x, y); each font pixel is scale x scale screen pixels. */
static void draw_text(SDL_Renderer *r, int x, int y, int scale,
                      const char *text, unsigned int rgb, Uint8 alpha) {
    set_color(r, rgb, alpha);
    for (const char *p = text; *p; p++) {
        const unsigned char *rows = glyph_rows(*p);
        for (int row = 0; row < 7; row++) {
            for (int col = 0; col < 5; col++) {
                if (rows[row] & (0x10 >> col)) {
                    SDL_Rect px = {x + col * scale, y + row * scale, scale, scale};
                    SDL_RenderFillRect(r, &px);
                }
            }
        }
        x += 6 * scale; /* 5 px glyph + 1 px spacing */
    }
}

static int text_width(const char *text, int scale) {
    return (int)strlen(text) * 6 * scale;
}

/* ------------------------------------------------------------------ */
/* Piano keyboard geometry: 88 keys, MIDI 21 (A0) .. 108 (C8)          */
/* ------------------------------------------------------------------ */

#define KEY_FIRST 21
#define KEY_LAST  108
#define WHITE_KEY_COUNT 52
#define KEYBOARD_HEIGHT 150
#define HUD_HEIGHT 56
#define LOOKAHEAD_SEC 3.0

static int is_black_key(int midi_note) {
    switch (midi_note % 12) {
    case 1: case 3: case 6: case 8: case 10: return 1;
    default: return 0;
    }
}

/* Number of white keys strictly below this note, counting from KEY_FIRST. */
static int white_index(int midi_note) {
    int idx = 0;
    for (int n = KEY_FIRST; n < midi_note; n++)
        if (!is_black_key(n))
            idx++;
    return idx;
}

/* Horizontal center of a key, in pixels. */
static float key_center_x(const ui_context_t *ui, int midi_note) {
    float white_w = (float)ui->width / WHITE_KEY_COUNT;
    if (!is_black_key(midi_note))
        return (white_index(midi_note) + 0.5f) * white_w;
    /* Black key sits on the boundary after the white key below it. */
    return (white_index(midi_note - 1) + 1.0f) * white_w;
}

/* ------------------------------------------------------------------ */

int ui_init(ui_context_t *ui, int width, int height) {
    memset(ui, 0, sizeof(*ui));

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) != 0) {
        fprintf(stderr, "ui: SDL_Init failed: %s\n", SDL_GetError());
        return -1;
    }

    SDL_Window *window = SDL_CreateWindow(
        "MIDI Piano", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, width,
        height, SDL_WINDOW_SHOWN);
    if (!window) {
        fprintf(stderr, "ui: SDL_CreateWindow failed: %s\n", SDL_GetError());
        SDL_Quit();
        return -1;
    }

    SDL_Renderer *renderer = SDL_CreateRenderer(
        window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!renderer) {
        /* Fall back to software rendering (headless Pi / no GL driver). */
        renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);
    }
    if (!renderer) {
        fprintf(stderr, "ui: SDL_CreateRenderer failed: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return -1;
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);

    ui->window = window;
    ui->renderer = renderer;
    ui->width = width;
    ui->height = height;
    ui->last_frame_time = SDL_GetTicks() / 1000.0;
    return 0;
}

ui_action_t ui_poll_events(ui_context_t *ui) {
    (void)ui;
    ui_action_t action = UI_ACTION_NONE;
    SDL_Event ev;
    while (SDL_PollEvent(&ev)) {
        if (ev.type == SDL_QUIT)
            return UI_ACTION_QUIT;
        if (ev.type == SDL_KEYDOWN) {
            switch (ev.key.keysym.sym) {
            case SDLK_ESCAPE:
            case SDLK_q:
                return UI_ACTION_QUIT;
            case SDLK_SPACE:
                action = UI_ACTION_TOGGLE_PAUSE;
                break;
            case SDLK_r:
                action = UI_ACTION_RESTART;
                break;
            default:
                break;
            }
        }
    }
    return action;
}

void ui_show_feedback(ui_context_t *ui, const char *text, int x, int y) {
    for (int i = 0; i < UI_MAX_FEEDBACK; i++) {
        if (ui->feedback[i].ttl_sec <= 0.0f) {
            snprintf(ui->feedback[i].text, sizeof(ui->feedback[i].text), "%s",
                     text);
            ui->feedback[i].x = (float)x;
            ui->feedback[i].y = (float)y;
            ui->feedback[i].ttl_sec = 0.8f;
            if (strcmp(text, "PERFECT") == 0)
                ui->feedback[i].color = 0x36E27B;
            else if (strcmp(text, "GOOD") == 0)
                ui->feedback[i].color = 0x4FA9F7;
            else if (strcmp(text, "OK") == 0)
                ui->feedback[i].color = 0xE8D44D;
            else if (text[0] == '+')
                ui->feedback[i].color = 0xFFFFFF;
            else
                ui->feedback[i].color = 0xE0554D;
            return;
        }
    }
}

void ui_highlight_key(ui_context_t *ui, int midi_note, unsigned int color) {
    if (midi_note < 0 || midi_note > 127)
        return;
    ui->key_glow[midi_note] = 1.0f;
    ui->key_color[midi_note] = color;
}

static void render_keyboard(ui_context_t *ui) {
    SDL_Renderer *r = (SDL_Renderer *)ui->renderer;
    float white_w = (float)ui->width / WHITE_KEY_COUNT;
    int kb_top = ui->height - KEYBOARD_HEIGHT;

    /* White keys */
    for (int n = KEY_FIRST; n <= KEY_LAST; n++) {
        if (is_black_key(n))
            continue;
        SDL_Rect key = {(int)(white_index(n) * white_w), kb_top,
                        (int)white_w - 1, KEYBOARD_HEIGHT};
        if (ui->key_glow[n] > 0.01f) {
            unsigned int c = ui->key_color[n];
            float g = ui->key_glow[n];
            SDL_SetRenderDrawColor(r,
                (Uint8)(255 + g * (((c >> 16) & 0xFF) - 255)),
                (Uint8)(255 + g * (((c >> 8) & 0xFF) - 255)),
                (Uint8)(255 + g * ((c & 0xFF) - 255)), 255);
        } else {
            SDL_SetRenderDrawColor(r, 245, 245, 240, 255);
        }
        SDL_RenderFillRect(r, &key);
    }

    /* Black keys (drawn on top) */
    int black_w = (int)(white_w * 0.62f);
    int black_h = (int)(KEYBOARD_HEIGHT * 0.62f);
    for (int n = KEY_FIRST; n <= KEY_LAST; n++) {
        if (!is_black_key(n))
            continue;
        SDL_Rect key = {(int)(key_center_x(ui, n) - black_w / 2.0f), kb_top,
                        black_w, black_h};
        if (ui->key_glow[n] > 0.01f) {
            unsigned int c = ui->key_color[n];
            float g = ui->key_glow[n];
            SDL_SetRenderDrawColor(r, (Uint8)(g * ((c >> 16) & 0xFF)),
                                   (Uint8)(g * ((c >> 8) & 0xFF)),
                                   (Uint8)(g * (c & 0xFF)), 255);
        } else {
            SDL_SetRenderDrawColor(r, 22, 22, 26, 255);
        }
        SDL_RenderFillRect(r, &key);
    }
}

static void render_notes(ui_context_t *ui, midi_file_t *song,
                         double playhead) {
    SDL_Renderer *r = (SDL_Renderer *)ui->renderer;
    int hit_line = ui->height - KEYBOARD_HEIGHT;
    float pps = (float)(hit_line - HUD_HEIGHT) / (float)LOOKAHEAD_SEC;
    float white_w = (float)ui->width / WHITE_KEY_COUNT;

    for (int i = 0; i < song->note_count; i++) {
        song_note_t *n = &song->notes[i];
        double dt = n->time_sec - playhead;
        if (dt > LOOKAHEAD_SEC)
            break; /* notes are sorted; nothing further is visible */
        double note_len_sec = n->duration_ms / 1000.0;
        if (dt + note_len_sec < -0.3)
            continue; /* fully past the hit line */

        float h = (float)(note_len_sec * pps);
        if (h < 8.0f)
            h = 8.0f;
        float y_bottom = hit_line - (float)(dt * pps);
        float w = is_black_key(n->note) ? white_w * 0.55f : white_w * 0.8f;
        SDL_Rect rect = {(int)(key_center_x(ui, n->note) - w / 2.0f),
                         (int)(y_bottom - h), (int)w, (int)h};

        if (n->matched)
            set_color(r, 0x2E7D4F, 160); /* already hit: dim green */
        else if (dt < 0)
            set_color(r, 0xE0554D, 220); /* passing the line unhit: red */
        else if (is_black_key(n->note))
            set_color(r, 0x9C6ADE, 235); /* purple for black keys */
        else
            set_color(r, 0x4FA9F7, 235); /* blue for white keys */
        SDL_RenderFillRect(r, &rect);
    }

    /* Hit line */
    set_color(r, 0xFFFFFF, 200);
    SDL_Rect line = {0, hit_line - 2, ui->width, 2};
    SDL_RenderFillRect(r, &line);
}

static void render_hud(ui_context_t *ui, game_state_t *game,
                       midi_file_t *song, double playhead, int paused) {
    SDL_Renderer *r = (SDL_Renderer *)ui->renderer;
    char buf[128];

    set_color(r, 0x14141A, 255);
    SDL_Rect hud = {0, 0, ui->width, HUD_HEIGHT};
    SDL_RenderFillRect(r, &hud);

    snprintf(buf, sizeof(buf), "SCORE %d", game->score);
    draw_text(r, 16, 14, 4, buf, 0xFFFFFF, 255);

    snprintf(buf, sizeof(buf), "COMBO %d", game->combo_streak);
    draw_text(r, ui->width / 2 - text_width(buf, 4) / 2, 14, 4, buf,
              game->combo_streak >= 10 ? 0xE8D44D : 0xAAAAB4, 255);

    snprintf(buf, sizeof(buf), "ACC %.1f%%", (double)game->accuracy_pct);
    draw_text(r, ui->width - text_width(buf, 4) - 16, 14, 4, buf, 0x36E27B,
              255);

    /* Song progress bar along the bottom of the HUD */
    if (song->total_duration_sec > 0) {
        double frac = playhead / song->total_duration_sec;
        if (frac < 0) frac = 0;
        if (frac > 1) frac = 1;
        set_color(r, 0x4FA9F7, 255);
        SDL_Rect bar = {0, HUD_HEIGHT - 4, (int)(ui->width * frac), 4};
        SDL_RenderFillRect(r, &bar);
    }

    if (paused) {
        const char *msg = "PAUSED - SPACE TO RESUME";
        draw_text(r, ui->width / 2 - text_width(msg, 5) / 2, ui->height / 2 - 60,
                  5, msg, 0xFFFFFF, 255);
    }
}

static void render_feedback(ui_context_t *ui, float dt) {
    SDL_Renderer *r = (SDL_Renderer *)ui->renderer;
    for (int i = 0; i < UI_MAX_FEEDBACK; i++) {
        ui_feedback_t *f = &ui->feedback[i];
        if (f->ttl_sec <= 0.0f)
            continue;
        f->ttl_sec -= dt;
        f->y -= 60.0f * dt; /* float upward */
        Uint8 alpha = (Uint8)(255.0f * (f->ttl_sec / 0.8f));
        draw_text(r, (int)f->x - text_width(f->text, 5) / 2, (int)f->y, 5,
                  f->text, f->color, alpha);
    }
}

void ui_render(ui_context_t *ui, game_state_t *game, midi_file_t *song,
               double playhead_time_sec, int paused) {
    SDL_Renderer *r = (SDL_Renderer *)ui->renderer;

    double now = SDL_GetTicks() / 1000.0;
    float dt = (float)(now - ui->last_frame_time);
    if (dt > 0.1f)
        dt = 0.1f;
    ui->last_frame_time = now;

    /* Decay key highlights */
    for (int n = 0; n < 128; n++) {
        if (ui->key_glow[n] > 0.0f) {
            ui->key_glow[n] -= dt * 3.0f;
            if (ui->key_glow[n] < 0.0f)
                ui->key_glow[n] = 0.0f;
        }
    }

    set_color(r, 0x1E1E26, 255);
    SDL_RenderClear(r);

    render_notes(ui, song, playhead_time_sec);
    render_keyboard(ui);
    render_hud(ui, game, song, playhead_time_sec, paused);
    render_feedback(ui, dt);

    SDL_RenderPresent(r);
}

void ui_show_results(ui_context_t *ui, game_state_t *game) {
    SDL_Renderer *r = (SDL_Renderer *)ui->renderer;
    char buf[128];

    set_color(r, 0x14141A, 255);
    SDL_RenderClear(r);

    int cx = ui->width / 2;
    const char *title = "SONG COMPLETE!";
    draw_text(r, cx - text_width(title, 7) / 2, 120, 7, title, 0xE8D44D, 255);

    snprintf(buf, sizeof(buf), "FINAL SCORE: %d", game->score);
    draw_text(r, cx - text_width(buf, 5) / 2, 250, 5, buf, 0xFFFFFF, 255);

    snprintf(buf, sizeof(buf), "ACCURACY: %.1f%%", (double)game->accuracy_pct);
    draw_text(r, cx - text_width(buf, 5) / 2, 310, 5, buf, 0x36E27B, 255);

    snprintf(buf, sizeof(buf), "MAX COMBO: %d", game->max_combo);
    draw_text(r, cx - text_width(buf, 5) / 2, 370, 5, buf, 0x4FA9F7, 255);

    snprintf(buf, sizeof(buf), "HIT %d / MISSED %d", game->notes_hit,
             game->notes_missed);
    draw_text(r, cx - text_width(buf, 5) / 2, 430, 5, buf, 0xAAAAB4, 255);

    const char *hint = "PRESS ANY KEY TO EXIT";
    draw_text(r, cx - text_width(hint, 4) / 2, 540, 4, hint, 0x777788, 255);

    SDL_RenderPresent(r);

    /* Wait for a keypress or window close. */
    SDL_Event ev;
    for (;;) {
        if (SDL_WaitEventTimeout(&ev, 100)) {
            if (ev.type == SDL_QUIT || ev.type == SDL_KEYDOWN)
                return;
        }
    }
}

void ui_close(ui_context_t *ui) {
    if (ui->renderer)
        SDL_DestroyRenderer((SDL_Renderer *)ui->renderer);
    if (ui->window)
        SDL_DestroyWindow((SDL_Window *)ui->window);
    ui->renderer = NULL;
    ui->window = NULL;
    SDL_Quit();
}
