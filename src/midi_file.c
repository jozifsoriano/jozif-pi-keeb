#include "midi_file.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <smf.h>

#define MIDI_STATUS_NOTE_ON  0x90
#define MIDI_STATUS_NOTE_OFF 0x80

static int compare_notes_by_time(const void *a, const void *b) {
    const song_note_t *na = (const song_note_t *)a;
    const song_note_t *nb = (const song_note_t *)b;
    if (na->time_sec < nb->time_sec) return -1;
    if (na->time_sec > nb->time_sec) return 1;
    return na->note - nb->note;
}

midi_file_t *midi_file_load(const char *filepath) {
    smf_t *smf = smf_load(filepath);
    if (!smf) {
        fprintf(stderr, "midi_file: failed to load '%s'\n", filepath);
        return NULL;
    }

    midi_file_t *file = calloc(1, sizeof(midi_file_t));
    if (!file) {
        smf_delete(smf);
        return NULL;
    }
    file->ticks_per_quarter = smf->ppqn;
    file->tempo_bpm = 120.0;

    /* First tempo event, if any, defines the reported BPM. */
    smf_tempo_t *tempo = smf_get_tempo_by_pulses(smf, 0);
    if (tempo && tempo->microseconds_per_quarter_note > 0)
        file->tempo_bpm = 60000000.0 / tempo->microseconds_per_quarter_note;

    int capacity = 256;
    file->notes = malloc((size_t)capacity * sizeof(song_note_t));
    if (!file->notes) {
        free(file);
        smf_delete(smf);
        return NULL;
    }

    smf_rewind(smf);
    smf_event_t *event;
    while ((event = smf_get_next_event(smf)) != NULL) {
        if (event->midi_buffer_length < 3)
            continue;

        unsigned char status = event->midi_buffer[0] & 0xF0;
        int note = event->midi_buffer[1] & 0x7F;
        int velocity = event->midi_buffer[2] & 0x7F;
        int is_on = (status == MIDI_STATUS_NOTE_ON && velocity > 0);
        int is_off = (status == MIDI_STATUS_NOTE_OFF) ||
                     (status == MIDI_STATUS_NOTE_ON && velocity == 0);

        if (is_on) {
            if (file->note_count == capacity) {
                capacity *= 2;
                song_note_t *grown =
                    realloc(file->notes, (size_t)capacity * sizeof(song_note_t));
                if (!grown) {
                    midi_file_free(file);
                    smf_delete(smf);
                    return NULL;
                }
                file->notes = grown;
            }
            song_note_t *n = &file->notes[file->note_count++];
            n->note = note;
            n->time_sec = event->time_seconds;
            n->duration_ms = 0; /* filled in by the matching note-off */
            n->track = event->track_number;
            n->velocity = velocity;
            n->matched = 0;
        } else if (is_off) {
            /* Find the most recent still-open note-on with this pitch/track. */
            for (int i = file->note_count - 1; i >= 0; i--) {
                song_note_t *n = &file->notes[i];
                if (n->note == note && n->track == event->track_number &&
                    n->duration_ms == 0) {
                    double dur = event->time_seconds - n->time_sec;
                    n->duration_ms = dur > 0 ? (int)(dur * 1000.0) : 1;
                    break;
                }
            }
        }
    }

    if (file->note_count == 0) {
        fprintf(stderr, "midi_file: '%s' contains no notes\n", filepath);
        midi_file_free(file);
        smf_delete(smf);
        return NULL;
    }

    qsort(file->notes, (size_t)file->note_count, sizeof(song_note_t),
          compare_notes_by_time);

    song_note_t *last = &file->notes[file->note_count - 1];
    file->total_duration_sec = last->time_sec + last->duration_ms / 1000.0;

    smf_delete(smf);
    return file;
}

song_note_t *midi_file_get_active_notes(midi_file_t *file,
                                        double current_time_sec,
                                        int tolerance_ms,
                                        int *count) {
    double tol = tolerance_ms / 1000.0;
    double lo = current_time_sec - tol;
    double hi = current_time_sec + tol;

    /* Binary search for the first note with time_sec >= lo. */
    int left = 0, right = file->note_count;
    while (left < right) {
        int mid = (left + right) / 2;
        if (file->notes[mid].time_sec < lo)
            left = mid + 1;
        else
            right = mid;
    }

    int first = left;
    int n = 0;
    while (first + n < file->note_count &&
           file->notes[first + n].time_sec <= hi)
        n++;

    if (count)
        *count = n;
    return n > 0 ? &file->notes[first] : NULL;
}

void midi_file_free(midi_file_t *file) {
    if (!file)
        return;
    free(file->notes);
    free(file);
}
