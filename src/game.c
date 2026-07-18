#include "game.h"

#include <math.h>
#include <string.h>

void game_init(game_state_t *state) {
    memset(state, 0, sizeof(*state));
    state->accuracy_pct = 100.0f;
}

void game_reset(game_state_t *state) {
    game_init(state);
}

static void update_accuracy(game_state_t *state) {
    int total = state->notes_hit + state->notes_missed;
    state->accuracy_pct =
        total > 0 ? (float)state->notes_hit / (float)total * 100.0f : 100.0f;
}

hit_quality_t game_check_note(game_state_t *state,
                              midi_note_event_t played,
                              song_note_t *expected,
                              int tolerance_ms) {
    if (played.note != expected->note) {
        state->notes_missed++;
        state->combo_streak = 0;
        update_accuracy(state);
        return HIT_MISS;
    }

    double delta_ms = (played.timestamp - expected->time_sec) * 1000.0;
    double abs_ms = fabs(delta_ms);

    hit_quality_t quality;
    if (abs_ms <= GAME_WINDOW_PERFECT_MS)
        quality = HIT_PERFECT;
    else if (abs_ms <= GAME_WINDOW_GOOD_MS)
        quality = HIT_GOOD;
    else if (abs_ms <= GAME_WINDOW_OK_MS && abs_ms <= tolerance_ms)
        quality = HIT_OK;
    else if (abs_ms <= tolerance_ms)
        quality = delta_ms < 0 ? HIT_EARLY : HIT_LATE;
    else
        quality = HIT_MISS;

    expected->matched = 1;

    if (quality == HIT_PERFECT || quality == HIT_GOOD || quality == HIT_OK) {
        state->notes_hit++;
        state->combo_streak++;
        if (state->combo_streak > state->max_combo)
            state->max_combo = state->combo_streak;
    } else {
        state->notes_missed++;
        state->combo_streak = 0;
    }
    update_accuracy(state);
    return quality;
}

void game_register_miss(game_state_t *state) {
    state->notes_missed++;
    state->combo_streak = 0;
    update_accuracy(state);
}

int game_calculate_points(hit_quality_t quality, int combo) {
    int base;
    double multiplier;

    switch (quality) {
    case HIT_PERFECT: base = 100; multiplier = 1.5; break;
    case HIT_GOOD:    base = 75;  multiplier = 1.2; break;
    case HIT_OK:      base = 50;  multiplier = 1.0; break;
    case HIT_EARLY:
    case HIT_LATE:    return 0;
    case HIT_MISS:
    default:          return -25;
    }

    int points = (int)(base * multiplier);
    /* Streak bonus: +10 pts for every completed 10-note streak. */
    points += ((combo + 1) / 10) * 10;
    return points;
}

const char *quality_to_string(hit_quality_t quality) {
    switch (quality) {
    case HIT_PERFECT: return "PERFECT";
    case HIT_GOOD:    return "GOOD";
    case HIT_OK:      return "OK";
    case HIT_EARLY:   return "EARLY";
    case HIT_LATE:    return "LATE";
    case HIT_MISS:
    default:          return "MISS";
    }
}
