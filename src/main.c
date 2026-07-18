#define _POSIX_C_SOURCE 200809L

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "config.h"
#include "game.h"
#include "midi_file.h"
#include "midi_input.h"
#include "synth.h"
#include "ui.h"

#define LEAD_IN_SEC 3.0
#define OUTRO_SEC 2.0
#define MAX_PENDING_OFFS 128

typedef struct {
    int note;
    double off_time;
} pending_off_t;

static double monotonic_now(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
}

static void sleep_ms(int ms) {
    struct timespec req = {ms / 1000, (long)(ms % 1000) * 1000000L};
    nanosleep(&req, NULL);
}

static void usage(const char *prog) {
    fprintf(stderr,
            "Usage: %s [options] <midi_file.mid>\n"
            "\n"
            "Options:\n"
            "  --autoplay        Synth plays the song itself (demo mode, no keyboard needed)\n"
            "  --speed <f>       Playback speed multiplier (0.5 - 2.0, default 1.0)\n"
            "  --driver <name>   Fluidsynth audio driver (alsa, jack, coreaudio, ...)\n"
            "  --soundfont <sf2> Path to a soundfont file\n"
            "  --config <file>   Load key=value config file\n"
            "\n"
            "Controls: SPACE pause/resume, R restart, ESC/Q quit\n",
            prog);
}

int main(int argc, char *argv[]) {
    app_config_t cfg;
    config_init(&cfg);
    config_load(&cfg, "midi-piano.conf");

    const char *midi_path = NULL;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--autoplay") == 0) {
            cfg.autoplay = 1;
        } else if (strcmp(argv[i], "--speed") == 0 && i + 1 < argc) {
            cfg.playback_speed = atof(argv[++i]);
        } else if (strcmp(argv[i], "--driver") == 0 && i + 1 < argc) {
            snprintf(cfg.audio_driver, sizeof(cfg.audio_driver), "%s", argv[++i]);
        } else if (strcmp(argv[i], "--soundfont") == 0 && i + 1 < argc) {
            snprintf(cfg.soundfont_path, sizeof(cfg.soundfont_path), "%s",
                     argv[++i]);
        } else if (strcmp(argv[i], "--config") == 0 && i + 1 < argc) {
            config_load(&cfg, argv[++i]);
        } else if (argv[i][0] == '-') {
            usage(argv[0]);
            return 1;
        } else {
            midi_path = argv[i];
        }
    }
    if (!midi_path) {
        usage(argv[0]);
        return 1;
    }
    if (cfg.playback_speed < 0.25 || cfg.playback_speed > 4.0) {
        fprintf(stderr, "Speed must be between 0.25 and 4.0\n");
        return 1;
    }
    if (!cfg.soundfont_path[0]) {
        fprintf(stderr,
                "No soundfont found. Install one (sudo apt-get install "
                "fluid-soundfont-gm)\nor pass --soundfont <path>.\n");
        return 1;
    }

    /* ===== Initialize ===== */
    midi_input_device_t midi_device;
    int have_keyboard = 0;

    printf("[*] Initializing MIDI input...\n");
    if (midi_input_init(&midi_device) == 0) {
        have_keyboard = 1;
    } else if (!cfg.autoplay) {
        fprintf(stderr,
                "No MIDI keyboard found. Plug one in, or run with --autoplay "
                "to watch the song.\n");
        return 1;
    }

    printf("[*] Loading MIDI file: %s\n", midi_path);
    midi_file_t *song = midi_file_load(midi_path);
    if (!song) {
        if (have_keyboard)
            midi_input_close(&midi_device);
        return 1;
    }
    printf("    %d notes, %.1fs, %.0f BPM\n", song->note_count,
           song->total_duration_sec, song->tempo_bpm);

    printf("[*] Initializing synthesizer (%s)...\n", cfg.soundfont_path);
    synth_engine_t synth;
    if (synth_init(&synth, cfg.soundfont_path, cfg.audio_driver) != 0) {
        midi_file_free(song);
        if (have_keyboard)
            midi_input_close(&midi_device);
        return 1;
    }

    printf("[*] Initializing UI...\n");
    ui_context_t ui;
    if (ui_init(&ui, cfg.window_width, cfg.window_height) != 0) {
        synth_close(&synth);
        midi_file_free(song);
        if (have_keyboard)
            midi_input_close(&midi_device);
        return 1;
    }

    game_state_t game_state;
    game_init(&game_state);

    /* ===== Main Loop ===== */
    int running = 1;
    int paused = 0;
    int finished = 0;
    double song_start = monotonic_now() + LEAD_IN_SEC;
    double pause_begin = 0.0;
    double playhead_time = -LEAD_IN_SEC;

    int miss_cursor = 0;      /* first note not yet swept for misses */
    int autoplay_cursor = 0;  /* next note the autoplayer will trigger */
    pending_off_t pending_offs[MAX_PENDING_OFFS];
    int pending_off_count = 0;

    printf("[*] Starting in %.0f seconds... (SPACE pause, R restart, ESC quit)\n",
           LEAD_IN_SEC);

    while (running) {
        double now = monotonic_now();
        if (!paused)
            playhead_time = (now - song_start) * cfg.playback_speed;

        /* ===== Window / keyboard events ===== */
        switch (ui_poll_events(&ui)) {
        case UI_ACTION_QUIT:
            running = 0;
            break;
        case UI_ACTION_TOGGLE_PAUSE:
            if (paused) {
                song_start += now - pause_begin;
                paused = 0;
            } else {
                pause_begin = now;
                paused = 1;
                synth_all_notes_off(&synth);
            }
            break;
        case UI_ACTION_RESTART:
            game_reset(&game_state);
            for (int i = 0; i < song->note_count; i++)
                song->notes[i].matched = 0;
            miss_cursor = 0;
            autoplay_cursor = 0;
            pending_off_count = 0;
            synth_all_notes_off(&synth);
            song_start = monotonic_now() + LEAD_IN_SEC;
            playhead_time = -LEAD_IN_SEC;
            paused = 0;
            finished = 0;
            break;
        default:
            break;
        }
        if (!running)
            break;

        /* ===== Input: read the player's MIDI keyboard ===== */
        if (have_keyboard && !paused) {
            midi_note_event_t kb;
            while (midi_input_read(&midi_device, &kb) == 0) {
                if (!kb.is_note_on) {
                    synth_note_off(&synth, kb.note);
                    continue;
                }
                synth_note_on(&synth, kb.note, kb.velocity);
                ui_highlight_key(&ui, kb.note, 0x4FA9F7);

                /* Align the event with song time for scoring. */
                kb.timestamp = playhead_time;

                int count = 0;
                song_note_t *active = midi_file_get_active_notes(
                    song, playhead_time, cfg.tolerance_ms, &count);

                /* Pick the closest unmatched note of the same pitch. */
                song_note_t *target = NULL;
                double best_dt = 1e9;
                for (int i = 0; i < count; i++) {
                    if (active[i].matched || active[i].note != kb.note)
                        continue;
                    double dt = fabs(active[i].time_sec - playhead_time);
                    if (dt < best_dt) {
                        best_dt = dt;
                        target = &active[i];
                    }
                }

                if (target) {
                    hit_quality_t q = game_check_note(&game_state, kb, target,
                                                      cfg.tolerance_ms);
                    int points =
                        game_calculate_points(q, game_state.combo_streak);
                    game_state.score += points;

                    ui_show_feedback(&ui, quality_to_string(q), ui.width / 2,
                                     ui.height / 2 - 40);
                    if (points != 0) {
                        char pts[16];
                        snprintf(pts, sizeof(pts), "%+d", points);
                        ui_show_feedback(&ui, pts, ui.width / 2,
                                         ui.height / 2 + 20);
                    }
                    ui_highlight_key(&ui, kb.note,
                                     q == HIT_PERFECT ? 0x36E27B : 0xE8D44D);
                } else if (playhead_time > 0 && !cfg.autoplay) {
                    /* Wrong note with nothing to match: penalize lightly. */
                    game_state.score += game_calculate_points(HIT_MISS, 0);
                    game_state.combo_streak = 0;
                    ui_show_feedback(&ui, "MISS", ui.width / 2,
                                     ui.height / 2 - 40);
                    ui_highlight_key(&ui, kb.note, 0xE0554D);
                }
            }
        }

        /* ===== Sweep notes the player let scroll past ===== */
        if (!paused && !cfg.autoplay) {
            while (miss_cursor < song->note_count &&
                   song->notes[miss_cursor].time_sec +
                           cfg.tolerance_ms / 1000.0 <
                       playhead_time) {
                if (!song->notes[miss_cursor].matched) {
                    song->notes[miss_cursor].matched = 1;
                    game_register_miss(&game_state);
                    game_state.score += game_calculate_points(HIT_MISS, 0);
                    ui_show_feedback(&ui, "MISS", ui.width / 2,
                                     ui.height / 2 - 40);
                }
                miss_cursor++;
            }
        }

        /* ===== Autoplay: the synth performs the song ===== */
        if (cfg.autoplay && !paused) {
            while (autoplay_cursor < song->note_count &&
                   song->notes[autoplay_cursor].time_sec <= playhead_time) {
                song_note_t *n = &song->notes[autoplay_cursor];
                synth_note_on(&synth, n->note,
                              n->velocity > 0 ? n->velocity : 90);
                ui_highlight_key(&ui, n->note, 0x36E27B);
                n->matched = 1;
                if (pending_off_count < MAX_PENDING_OFFS) {
                    pending_offs[pending_off_count].note = n->note;
                    pending_offs[pending_off_count].off_time =
                        n->time_sec + n->duration_ms / 1000.0;
                    pending_off_count++;
                }
                autoplay_cursor++;
            }
            for (int i = 0; i < pending_off_count;) {
                if (pending_offs[i].off_time <= playhead_time) {
                    synth_note_off(&synth, pending_offs[i].note);
                    pending_offs[i] = pending_offs[--pending_off_count];
                } else {
                    i++;
                }
            }
        }

        /* ===== Processing / output ===== */
        synth_update(&synth);
        ui_render(&ui, &game_state, song, playhead_time, paused);

        /* ui_render vsyncs when accelerated; cap manually otherwise. */
        sleep_ms(2);

        if (!finished &&
            playhead_time > song->total_duration_sec + OUTRO_SEC) {
            finished = 1;
            running = 0;
        }
    }

    /* ===== Results & cleanup ===== */
    synth_all_notes_off(&synth);
    if (finished)
        ui_show_results(&ui, &game_state);

    printf("[*] Shutting down...\n");
    ui_close(&ui);
    synth_close(&synth);
    midi_file_free(song);
    if (have_keyboard)
        midi_input_close(&midi_device);

    printf("[*] Final Score: %d | Accuracy: %.1f%% | Max Combo: %d\n",
           game_state.score, (double)game_state.accuracy_pct,
           game_state.max_combo);
    return 0;
}
