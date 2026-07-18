#define _POSIX_C_SOURCE 200809L

#include "midi_input.h"

#include <stdio.h>
#include <string.h>
#include <time.h>

#include <rtmidi/rtmidi_c.h>

#define MIDI_STATUS_NOTE_ON  0x90
#define MIDI_STATUS_NOTE_OFF 0x80

static double monotonic_now(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
}

int midi_input_init(midi_input_device_t *device) {
    memset(device, 0, sizeof(*device));

    RtMidiInPtr in = rtmidi_in_create_default();
    if (!in || !in->ok) {
        fprintf(stderr, "midi_input: failed to create RtMidi instance\n");
        if (in)
            rtmidi_in_free(in);
        return -1;
    }

    unsigned int port_count = rtmidi_get_port_count(in);
    if (port_count == 0) {
        fprintf(stderr, "midi_input: no MIDI input ports found (is the keyboard plugged in?)\n");
        rtmidi_in_free(in);
        return -1;
    }

    /* Open the first available port and list the rest for reference. */
    for (unsigned int i = 0; i < port_count; i++) {
        char name[256];
        int name_len = (int)sizeof(name);
        rtmidi_get_port_name(in, i, name, &name_len);
        printf("midi_input: port %u: %s%s\n", i, name, i == 0 ? "  [selected]" : "");
    }

    rtmidi_open_port(in, 0, "midi-piano input");
    if (!in->ok) {
        fprintf(stderr, "midi_input: failed to open port 0: %s\n", in->msg);
        rtmidi_in_free(in);
        return -1;
    }

    /* Ignore sysex, timing and active-sensing messages. */
    rtmidi_in_ignore_types(in, true, true, true);

    device->midi_in = in;
    device->start_time = monotonic_now();
    return 0;
}

void midi_input_reset_clock(midi_input_device_t *device) {
    device->start_time = monotonic_now();
}

int midi_input_read(midi_input_device_t *device, midi_note_event_t *event) {
    RtMidiInPtr in = (RtMidiInPtr)device->midi_in;
    if (!in)
        return -1;

    unsigned char message[64];

    /* Drain non-note messages until we find a note event or run dry. */
    for (;;) {
        size_t size = sizeof(message);
        rtmidi_in_get_message(in, message, &size);
        if (size == 0)
            return 1; /* nothing pending */

        unsigned char status = message[0] & 0xF0;
        if ((status == MIDI_STATUS_NOTE_ON || status == MIDI_STATUS_NOTE_OFF) && size >= 3) {
            int note = message[1] & 0x7F;
            int velocity = message[2] & 0x7F;
            /* Note-on with velocity 0 is a note-off by convention. */
            int is_on = (status == MIDI_STATUS_NOTE_ON && velocity > 0);

            event->note = note;
            event->velocity = velocity;
            event->is_note_on = is_on;
            event->timestamp = monotonic_now() - device->start_time;
            device->last_event = *event;
            return 0;
        }
        /* Other channel message (CC, pitch bend, ...) — skip and keep reading. */
    }
}

void midi_input_close(midi_input_device_t *device) {
    RtMidiInPtr in = (RtMidiInPtr)device->midi_in;
    if (in) {
        rtmidi_close_port(in);
        rtmidi_in_free(in);
        device->midi_in = NULL;
    }
}
