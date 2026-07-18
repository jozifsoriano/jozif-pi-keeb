#ifndef MIDI_INPUT_H
#define MIDI_INPUT_H

typedef struct {
    int note;           /* MIDI note number (0-127) */
    int velocity;       /* Key press force (0-127) */
    int is_note_on;     /* 1 = key down, 0 = key up */
    double timestamp;   /* Seconds since start */
} midi_note_event_t;

typedef struct midi_input_device {
    void *midi_in;      /* RtMidiInPtr */
    midi_note_event_t last_event;
    double start_time;  /* Reference for event timestamps */
} midi_input_device_t;

/* Initialize MIDI input from first connected keyboard. Returns 0 on success. */
int midi_input_init(midi_input_device_t *device);

/* Read next note event (non-blocking). Returns 0 if an event was read,
 * 1 if no event is pending, -1 on error. Non-note messages are skipped. */
int midi_input_read(midi_input_device_t *device, midi_note_event_t *event);

/* Reset the timestamp reference so events align with song playhead time. */
void midi_input_reset_clock(midi_input_device_t *device);

/* Cleanup */
void midi_input_close(midi_input_device_t *device);

#endif
