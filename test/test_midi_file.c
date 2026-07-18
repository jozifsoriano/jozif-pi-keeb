/* Integration test for midi_file.c — requires libsmf and the bundled
 * sample song. Run from the repo root: ./bin/test_midi_file */

#include <assert.h>
#include <stdio.h>

#include "../src/midi_file.h"

#define SAMPLE "examples/sample_songs/twinkle_twinkle.mid"

int main(void) {
    printf("test_midi_file:\n");

    midi_file_t *file = midi_file_load(SAMPLE);
    assert(file != NULL);
    printf("  ok: loaded %s\n", SAMPLE);

    assert(file->note_count == 42); /* Twinkle Twinkle: 6 phrases x 7 notes */
    printf("  ok: note count = %d\n", file->note_count);

    /* First note is middle C at t=0. */
    assert(file->notes[0].note == 60);
    assert(file->notes[0].time_sec < 0.01);
    assert(file->notes[0].duration_ms > 0);
    printf("  ok: first note is C4 at t=0 (%dms)\n",
           file->notes[0].duration_ms);

    /* Notes must be sorted by time. */
    for (int i = 1; i < file->note_count; i++)
        assert(file->notes[i].time_sec >= file->notes[i - 1].time_sec);
    printf("  ok: notes sorted by time\n");

    assert(file->total_duration_sec > 10.0);
    assert(file->tempo_bpm > 99.0 && file->tempo_bpm < 101.0);
    printf("  ok: duration %.1fs at %.0f BPM\n", file->total_duration_sec,
           file->tempo_bpm);

    /* Active-note window: the first note should be active at t=0.05
     * with a 100ms tolerance. */
    int count = 0;
    song_note_t *active = midi_file_get_active_notes(file, 0.05, 100, &count);
    assert(active != NULL);
    assert(count >= 1);
    assert(active[0].note == 60);
    printf("  ok: active-note window query\n");

    /* Nothing should be active far from any note start. */
    active = midi_file_get_active_notes(file, 0.35, 100, &count);
    assert(count == 0);
    printf("  ok: empty window query\n");

    midi_file_free(file);
    printf("all midi_file tests passed\n");
    return 0;
}
