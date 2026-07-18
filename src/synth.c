#include "synth.h"

#include <stdio.h>
#include <string.h>

#include <fluidsynth.h>

int synth_init(synth_engine_t *engine, const char *soundfont_path,
               const char *audio_driver) {
    memset(engine, 0, sizeof(*engine));
    engine->soundfont_id = -1;

    fluid_settings_t *settings = new_fluid_settings();
    if (!settings) {
        fprintf(stderr, "synth: failed to create settings\n");
        return -1;
    }

    /* ~512 samples/buffer keeps latency under ~20ms at 44.1kHz. */
    fluid_settings_setnum(settings, "synth.sample-rate", 44100.0);
    fluid_settings_setint(settings, "audio.period-size", 512);
    fluid_settings_setint(settings, "audio.periods", 3);
    fluid_settings_setnum(settings, "synth.gain", 0.8);
    if (audio_driver && audio_driver[0])
        fluid_settings_setstr(settings, "audio.driver", audio_driver);

    fluid_synth_t *synth = new_fluid_synth(settings);
    if (!synth) {
        fprintf(stderr, "synth: failed to create synthesizer\n");
        delete_fluid_settings(settings);
        return -1;
    }

    int sf_id = fluid_synth_sfload(synth, soundfont_path, 1);
    if (sf_id == FLUID_FAILED) {
        fprintf(stderr, "synth: failed to load soundfont '%s'\n", soundfont_path);
        delete_fluid_synth(synth);
        delete_fluid_settings(settings);
        return -1;
    }

    fluid_audio_driver_t *adriver = new_fluid_audio_driver(settings, synth);
    if (!adriver) {
        fprintf(stderr, "synth: failed to start audio driver\n");
        delete_fluid_synth(synth);
        delete_fluid_settings(settings);
        return -1;
    }

    /* Program 0 = Acoustic Grand Piano (General MIDI). */
    fluid_synth_program_select(synth, 0, sf_id, 0, 0);

    engine->settings = settings;
    engine->synth = synth;
    engine->adriver = adriver;
    engine->soundfont_id = sf_id;
    engine->channel = 0;
    return 0;
}

void synth_note_on(synth_engine_t *engine, int note, int velocity) {
    if (engine->synth)
        fluid_synth_noteon((fluid_synth_t *)engine->synth, engine->channel,
                           note, velocity);
}

void synth_note_off(synth_engine_t *engine, int note) {
    if (engine->synth)
        fluid_synth_noteoff((fluid_synth_t *)engine->synth, engine->channel, note);
}

void synth_all_notes_off(synth_engine_t *engine) {
    if (engine->synth)
        fluid_synth_all_notes_off((fluid_synth_t *)engine->synth, engine->channel);
}

void synth_update(synth_engine_t *engine) {
    /* Audio rendering happens on the driver's thread; nothing to do here. */
    (void)engine;
}

void synth_close(synth_engine_t *engine) {
    if (engine->adriver)
        delete_fluid_audio_driver((fluid_audio_driver_t *)engine->adriver);
    if (engine->synth)
        delete_fluid_synth((fluid_synth_t *)engine->synth);
    if (engine->settings)
        delete_fluid_settings((fluid_settings_t *)engine->settings);
    memset(engine, 0, sizeof(*engine));
    engine->soundfont_id = -1;
}
