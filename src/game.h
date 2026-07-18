#ifndef GAME_H
#define GAME_H

#include "midi_input.h"
#include "midi_file.h"

typedef struct {
    int score;
    int combo_streak;
    int max_combo;
    int notes_hit;
    int notes_missed;
    float accuracy_pct;  /* (notes_hit / total_notes) * 100 */
} game_state_t;

typedef enum {
    HIT_PERFECT,    /* ±50ms */
    HIT_GOOD,       /* ±100ms */
    HIT_OK,         /* ±150ms */
    HIT_MISS,       /* Wrong note, or outside every window */
    HIT_EARLY,      /* Right note, played before the OK window */
    HIT_LATE,       /* Right note, played after the OK window */
} hit_quality_t;

/* Timing windows (milliseconds) */
#define GAME_WINDOW_PERFECT_MS 50
#define GAME_WINDOW_GOOD_MS    100
#define GAME_WINDOW_OK_MS      150

/* Initialize game */
void game_init(game_state_t *state);

/* Check the played note against an expected note. Updates hit/miss
 * counters, combo streak and accuracy; marks the expected note matched
 * on any contact (perfect/good/ok/early/late). */
hit_quality_t game_check_note(game_state_t *state,
                              midi_note_event_t played,
                              song_note_t *expected,
                              int tolerance_ms);

/* Points awarded for a hit, given the combo streak *before* this note. */
int game_calculate_points(hit_quality_t quality, int combo);

/* Register a note the player never attempted (playhead passed it). */
void game_register_miss(game_state_t *state);

/* Human-readable label ("PERFECT", "GOOD", ...) */
const char *quality_to_string(hit_quality_t quality);

/* Reset game state */
void game_reset(game_state_t *state);

#endif
