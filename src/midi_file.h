#ifndef MIDI_FILE_H
#define MIDI_FILE_H

typedef struct {
    int note;           /* MIDI note (0-127) */
    double time_sec;    /* Absolute time in song */
    int duration_ms;    /* How long note should be held */
    int track;          /* Which track this came from */
    int velocity;       /* Original velocity from the file */
    int matched;        /* Set once the player has hit (or missed) this note */
} song_note_t;

typedef struct {
    song_note_t *notes;         /* All note-on events, sorted by time */
    int note_count;
    double total_duration_sec;
    double tempo_bpm;           /* Initial tempo */
    int ticks_per_quarter;
} midi_file_t;

/* Load and parse a standard MIDI file. Returns NULL on failure. */
midi_file_t *midi_file_load(const char *filepath);

/* Get notes whose start time falls within ±tolerance_ms of
 * current_time_sec. Returns a pointer into the file's note array
 * (do not free); *count receives the number of notes. */
song_note_t *midi_file_get_active_notes(midi_file_t *file,
                                        double current_time_sec,
                                        int tolerance_ms,
                                        int *count);

/* Free memory */
void midi_file_free(midi_file_t *file);

#endif
