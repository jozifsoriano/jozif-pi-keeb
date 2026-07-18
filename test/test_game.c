/* Unit tests for game.c — no external library dependencies.
 * Build: make test  (or see Makefile "test" target) */

#include <assert.h>
#include <stdio.h>

#include "../src/game.h"

static void test_perfect_hit(void) {
    game_state_t state;
    game_init(&state);

    midi_note_event_t played = {.note = 60, .velocity = 100, .is_note_on = 1,
                                .timestamp = 1.0};
    song_note_t expected = {.note = 60, .time_sec = 1.0};

    hit_quality_t result = game_check_note(&state, played, &expected, 150);
    assert(result == HIT_PERFECT);
    assert(state.combo_streak == 1);
    assert(state.notes_hit == 1);
    assert(expected.matched == 1);
    printf("  ok: perfect hit\n");
}

static void test_good_hit(void) {
    game_state_t state;
    game_init(&state);

    midi_note_event_t played = {.note = 60, .timestamp = 1.08};
    song_note_t expected = {.note = 60, .time_sec = 1.0};

    hit_quality_t result = game_check_note(&state, played, &expected, 150);
    assert(result == HIT_GOOD);
    printf("  ok: good hit (+80ms)\n");
}

static void test_ok_hit(void) {
    game_state_t state;
    game_init(&state);

    midi_note_event_t played = {.note = 60, .timestamp = 0.87};
    song_note_t expected = {.note = 60, .time_sec = 1.0};

    hit_quality_t result = game_check_note(&state, played, &expected, 150);
    assert(result == HIT_OK);
    printf("  ok: ok hit (-130ms)\n");
}

static void test_miss_wrong_note(void) {
    game_state_t state;
    game_init(&state);
    state.combo_streak = 5;

    midi_note_event_t played = {.note = 62, .timestamp = 1.0};
    song_note_t expected = {.note = 60, .time_sec = 1.0};

    hit_quality_t result = game_check_note(&state, played, &expected, 150);
    assert(result == HIT_MISS);
    assert(state.combo_streak == 0);
    assert(state.notes_missed == 1);
    printf("  ok: wrong note breaks combo\n");
}

static void test_miss_out_of_window(void) {
    game_state_t state;
    game_init(&state);

    midi_note_event_t played = {.note = 60, .timestamp = 1.5};
    song_note_t expected = {.note = 60, .time_sec = 1.0};

    hit_quality_t result = game_check_note(&state, played, &expected, 150);
    assert(result == HIT_MISS);
    assert(state.combo_streak == 0);
    printf("  ok: 500ms late is a miss\n");
}

static void test_early_late_within_tolerance(void) {
    game_state_t state;
    game_init(&state);

    /* 180ms early with a 250ms tolerance: EARLY, not a clean hit. */
    midi_note_event_t played = {.note = 60, .timestamp = 0.82};
    song_note_t expected = {.note = 60, .time_sec = 1.0};
    assert(game_check_note(&state, played, &expected, 250) == HIT_EARLY);

    song_note_t expected2 = {.note = 60, .time_sec = 1.0};
    midi_note_event_t late = {.note = 60, .timestamp = 1.2};
    assert(game_check_note(&state, late, &expected2, 250) == HIT_LATE);
    printf("  ok: early/late detection\n");
}

static void test_points(void) {
    assert(game_calculate_points(HIT_PERFECT, 0) == 150);  /* 100 * 1.5 */
    assert(game_calculate_points(HIT_GOOD, 0) == 90);      /* 75 * 1.2 */
    assert(game_calculate_points(HIT_OK, 0) == 50);        /* 50 * 1.0 */
    assert(game_calculate_points(HIT_MISS, 0) == -25);
    assert(game_calculate_points(HIT_EARLY, 0) == 0);
    /* Streak bonus: this hit completes a 10-note streak. */
    assert(game_calculate_points(HIT_OK, 9) == 60);
    assert(game_calculate_points(HIT_PERFECT, 19) == 170); /* two streaks */
    printf("  ok: point calculation\n");
}

static void test_accuracy(void) {
    game_state_t state;
    game_init(&state);
    assert(state.accuracy_pct == 100.0f);

    song_note_t a = {.note = 60, .time_sec = 1.0};
    midi_note_event_t hit = {.note = 60, .timestamp = 1.0};
    game_check_note(&state, hit, &a, 150);
    game_register_miss(&state);

    assert(state.accuracy_pct > 49.9f && state.accuracy_pct < 50.1f);
    printf("  ok: accuracy tracking\n");
}

int main(void) {
    printf("test_game:\n");
    test_perfect_hit();
    test_good_hit();
    test_ok_hit();
    test_miss_wrong_note();
    test_miss_out_of_window();
    test_early_late_within_tolerance();
    test_points();
    test_accuracy();
    printf("all game tests passed\n");
    return 0;
}
