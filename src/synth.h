#ifndef SYNTH_H
#define SYNTH_H

typedef struct {
    void *synth;        /* fluid_synth_t* */
    void *settings;     /* fluid_settings_t* */
    void *adriver;      /* fluid_audio_driver_t* (runs its own audio thread) */
    int soundfont_id;   /* Loaded soundfont */
    int channel;        /* MIDI channel (usually 0) */
} synth_engine_t;

/* Initialize Fluidsynth with a soundfont. audio_driver may be NULL for the
 * platform default, or e.g. "alsa" / "jack" / "coreaudio". Returns 0 on success. */
int synth_init(synth_engine_t *engine, const char *soundfont_path,
               const char *audio_driver);

/* Play a note */
void synth_note_on(synth_engine_t *engine, int note, int velocity);

/* Stop a note */
void synth_note_off(synth_engine_t *engine, int note);

/* Silence everything (e.g. on pause) */
void synth_all_notes_off(synth_engine_t *engine);

/* Update audio processing. The audio driver renders on its own thread,
 * so this is a no-op kept for API symmetry. */
void synth_update(synth_engine_t *engine);

/* Cleanup */
void synth_close(synth_engine_t *engine);

#endif
