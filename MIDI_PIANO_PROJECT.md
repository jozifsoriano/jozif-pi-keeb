# MIDI Piano Learning Application - Raspberry Pi

A custom C application that turns a Raspberry Pi into an interactive MIDI piano with gamified playalong functionality. Play along with MIDI files, receive real-time feedback, and learn piano through gameplay.

## Project Overview

**Core Features:**
- Real-time MIDI keyboard input
- Fluidsynth piano sound synthesis
- MIDI file parsing and playback
- Gamified note-matching (score, streaks, timing feedback)
- SDL2-based UI for visual feedback
- Runs alongside Mixxx for DJ + learning setup

**Target Platform:** Raspberry Pi 4 (4GB+ recommended)

---

## Architecture

```
┌─────────────────────────────────────────────────────────────┐
│                    MIDI Piano Application                    │
├─────────────────────────────────────────────────────────────┤
│                                                               │
│  INPUT LAYER          PROCESSING LAYER       OUTPUT LAYER   │
│  ────────────────     ─────────────────      ──────────────  │
│                                                               │
│  MIDI Keyboard ─────► Note Matcher ───────► Fluidsynth      │
│  (RtMidi)            (Gamification)        (Audio Output)    │
│       │                                           │          │
│       └──────────────┬─────────────────────────────┘          │
│                      │                                        │
│  MIDI File ────────► Song Timeline                           │
│  (libsmf)           State Manager                            │
│       │                    │                                  │
│       └────────────────────┼──────────────────────────────┐   │
│                            │                              │   │
│                    SDL2 UI Renderer                        │   │
│                    (Visual Feedback)                        │   │
│                                                               │
└─────────────────────────────────────────────────────────────┘
```

**Module Breakdown:**
- `main.c` - Event loop, initialization
- `midi_input.c` - RtMidi keyboard input handling
- `midi_file.c` - MIDI file parsing, timeline management
- `synth.c` - Fluidsynth integration, note playback
- `game.c` - Score calculation, note matching, gamification logic
- `ui.c` - SDL2 rendering, visual feedback
- `config.c` - Settings, soundfont paths, tuning

---

## Development Setup

### Prerequisites

**Raspberry Pi OS (Lite or Desktop)**
```bash
# Update system
sudo apt-get update && sudo apt-get upgrade -y

# Install build tools
sudo apt-get install -y \
  build-essential \
  git \
  cmake \
  pkg-config

# Install libraries
sudo apt-get install -y \
  librtmidi-dev \
  libsmf-dev \
  libfluidsynth-dev \
  portaudio19-dev \
  libsdl2-dev \
  libsdl2-mixer-dev \
  alsa-utils \
  jackd2

# Optional: Quality soundfonts
sudo apt-get install -y fluid-soundfont-gm
```

### Project Structure

```
midi-piano/
├── README.md
├── Makefile
├── CMakeLists.txt (optional, for cross-compilation)
├── src/
│   ├── main.c
│   ├── midi_input.c
│   ├── midi_input.h
│   ├── midi_file.c
│   ├── midi_file.h
│   ├── synth.c
│   ├── synth.h
│   ├── game.c
│   ├── game.h
│   ├── ui.c
│   ├── ui.h
│   ├── config.c
│   └── config.h
├── assets/
│   ├── soundfonts/
│   │   └── GeneralUser_GS_v1.471.sf2
│   └── fonts/
│       └── SourceCodePro-Regular.ttf
├── test/
│   ├── test_game.c
│   └── test_midi_file.c
├── examples/
│   └── sample_songs/
│       └── twinkle_twinkle.mid
└── bin/
    └── midi-piano (compiled binary)
```

---

## Core Components

### 1. MIDI Input (`midi_input.c`)

Capture real-time keyboard input via RtMidi.

```c
#ifndef MIDI_INPUT_H
#define MIDI_INPUT_H

typedef struct {
    int note;           // MIDI note number (0-127)
    int velocity;       // Key press force (0-127)
    double timestamp;   // Seconds since start
} midi_note_event_t;

typedef struct midi_input_device {
    void *midi_in;      // RtMidiIn pointer
    midi_note_event_t last_event;
} midi_input_device_t;

// Initialize MIDI input from connected keyboard
int midi_input_init(midi_input_device_t *device);

// Read next MIDI event (non-blocking)
int midi_input_read(midi_input_device_t *device, midi_note_event_t *event);

// Cleanup
void midi_input_close(midi_input_device_t *device);

#endif
```

**Implementation notes:**
- Use polling with small timeouts (~5ms) to avoid blocking
- Track key-down and key-up separately
- Normalize velocities for consistent gameplay

### 2. MIDI File Parsing (`midi_file.c`)

Load .mid files and step through playback timeline.

```c
#ifndef MIDI_FILE_H
#define MIDI_FILE_H

typedef struct {
    int note;           // MIDI note (0-127)
    double time_sec;    // Absolute time in song
    int duration_ms;    // How long note should be held
    int track;          // Which track this came from
} song_note_t;

typedef struct {
    song_note_t *notes;
    int note_count;
    double total_duration_sec;
    double tempo_bpm;
    int ticks_per_quarter;
} midi_file_t;

// Load and parse MIDI file
midi_file_t *midi_file_load(const char *filepath);

// Get notes active at current playhead time (±tolerance_ms)
song_note_t *midi_file_get_active_notes(midi_file_t *file, 
                                         double current_time_sec,
                                         int tolerance_ms,
                                         int *count);

// Free memory
void midi_file_free(midi_file_t *file);

#endif
```

**Key functions:**
- Parse using libsmf for standard MIDI compliance
- Extract track 0 (melody) by default, but support multi-track
- Tempo changes and time signature tracking
- Return notes within ±100ms window of current time

### 3. Sound Synthesis (`synth.c`)

Fluidsynth integration for piano sound.

```c
#ifndef SYNTH_H
#define SYNTH_H

typedef struct {
    void *synth;        // Fluidsynth synth object
    void *settings;     // Fluidsynth settings
    int soundfont_id;   // Loaded soundfont
    int channel;        // MIDI channel (usually 0)
} synth_engine_t;

// Initialize Fluidsynth with soundfont
int synth_init(synth_engine_t *engine, const char *soundfont_path);

// Play a note
void synth_note_on(synth_engine_t *engine, int note, int velocity);

// Stop a note
void synth_note_off(synth_engine_t *engine, int note);

// Update audio processing (call regularly)
void synth_update(synth_engine_t *engine);

// Cleanup
void synth_close(synth_engine_t *engine);

#endif
```

**Audio routing:**
- Connect Fluidsynth output to PortAudio (Pi's audio out)
- Or use JACK for integration with Mixxx
- Buffer size: 512 samples for latency < 20ms

### 4. Gamification (`game.c`)

Score calculation and note matching logic.

```c
#ifndef GAME_H
#define GAME_H

typedef struct {
    int score;
    int combo_streak;
    int notes_hit;
    int notes_missed;
    float accuracy_pct;  // (notes_hit / total_notes) * 100
} game_state_t;

typedef enum {
    HIT_PERFECT,    // ±50ms
    HIT_GOOD,       // ±100ms
    HIT_OK,         // ±150ms
    HIT_MISS,       // Outside window
    HIT_EARLY,      // Note before expected time
    HIT_LATE,       // Note after expected time
} hit_quality_t;

// Initialize game
void game_init(game_state_t *state);

// Check user's note against expected note
hit_quality_t game_check_note(game_state_t *state,
                              midi_note_event_t played,
                              song_note_t *expected,
                              int tolerance_ms);

// Update score based on hit quality
int game_calculate_points(hit_quality_t quality, int combo);

// Reset game state
void game_reset(game_state_t *state);

#endif
```

**Scoring system:**
- Perfect (±50ms): 100 pts + 1.5x combo multiplier
- Good (±100ms): 75 pts + 1.2x combo
- OK (±150ms): 50 pts + 1.0x combo
- Miss: -25 pts, combo breaks
- Streak bonus: +10 pts per 10-note streak

### 5. UI/Graphics (`ui.c`)

SDL2-based visual feedback.

```c
#ifndef UI_H
#define UI_H

typedef struct {
    void *window;
    void *renderer;
    int width;
    int height;
} ui_context_t;

// Initialize SDL2 window
int ui_init(ui_context_t *ui, int width, int height);

// Render game state each frame
void ui_render(ui_context_t *ui,
               game_state_t *game,
               midi_file_t *song,
               double playhead_time_sec);

// Display floating feedback ("+100", "PERFECT")
void ui_show_feedback(ui_context_t *ui, const char *text, int x, int y);

// Highlight piano key visualization
void ui_highlight_key(ui_context_t *ui, int midi_note, int color);

// Cleanup
void ui_close(ui_context_t *ui);

#endif
```

**Visual Elements:**
- Scrolling note timeline (top) - shows upcoming notes
- Piano keyboard display (middle) - highlights pressed keys
- Score/combo display (bottom-left)
- Hit feedback (center, floating) - "PERFECT", "GOOD", etc.
- Accuracy meter (bottom-right)

---

## Build & Compile

### Makefile Approach (Simple)

```makefile
CC = gcc
CFLAGS = -Wall -Wextra -O2 -std=c11
LDFLAGS = -lrtmidi -lsmf -lfluidsynth -lportaudio -lSDL2 -lpthread -lm

SRC = src/main.c src/midi_input.c src/midi_file.c src/synth.c src/game.c src/ui.c src/config.c
OBJ = $(SRC:.c=.o)
TARGET = bin/midi-piano

all: $(TARGET)

$(TARGET): $(OBJ)
	mkdir -p bin
	$(CC) $(OBJ) $(LDFLAGS) -o $(TARGET)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJ) $(TARGET)

run: $(TARGET)
	./$(TARGET)

.PHONY: all clean run
```

### CMake Approach (Cross-compilation)

```cmake
cmake_minimum_required(VERSION 3.10)
project(midi-piano C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -O2 -Wall -Wextra")

# Find packages
find_package(PkgConfig REQUIRED)
pkg_check_modules(RTMIDI rtmidi)
pkg_check_modules(SMF smf)
pkg_check_modules(FLUIDSYNTH fluidsynth)
pkg_check_modules(PORTAUDIO portaudio-2.0)
pkg_check_modules(SDL2 sdl2)

# Source files
set(SOURCES
    src/main.c
    src/midi_input.c
    src/midi_file.c
    src/synth.c
    src/game.c
    src/ui.c
    src/config.c
)

add_executable(midi-piano ${SOURCES})

target_include_directories(midi-piano PRIVATE src)
target_link_libraries(midi-piano
    ${RTMIDI_LIBRARIES}
    ${SMF_LIBRARIES}
    ${FLUIDSYNTH_LIBRARIES}
    ${PORTAUDIO_LIBRARIES}
    ${SDL2_LIBRARIES}
    pthread
    m
)
```

**Compile on Pi:**
```bash
# Clone/setup repo
git clone <your-repo> && cd midi-piano

# Build
make clean && make

# Run
./bin/midi-piano

# Or with CMake
mkdir build && cd build
cmake ..
make
./midi-piano
```

---

## Main Loop (`main.c` skeleton)

```c
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "midi_input.h"
#include "midi_file.h"
#include "synth.h"
#include "game.h"
#include "ui.h"
#include "config.h"

int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <midi_file.mid>\n", argv[0]);
        return 1;
    }

    // ===== Initialize =====
    midi_input_device_t midi_device;
    midi_file_t *song = NULL;
    synth_engine_t synth;
    game_state_t game_state;
    ui_context_t ui;

    printf("[*] Initializing MIDI input...\n");
    if (midi_input_init(&midi_device) != 0) {
        fprintf(stderr, "Failed to initialize MIDI input\n");
        return 1;
    }

    printf("[*] Loading MIDI file: %s\n", argv[1]);
    song = midi_file_load(argv[1]);
    if (!song) {
        fprintf(stderr, "Failed to load MIDI file\n");
        midi_input_close(&midi_device);
        return 1;
    }

    printf("[*] Initializing synthesizer...\n");
    if (synth_init(&synth, config_soundfont_path()) != 0) {
        fprintf(stderr, "Failed to initialize synth\n");
        midi_file_free(song);
        midi_input_close(&midi_device);
        return 1;
    }

    printf("[*] Initializing UI...\n");
    if (ui_init(&ui, 1280, 720) != 0) {
        fprintf(stderr, "Failed to initialize UI\n");
        synth_close(&synth);
        midi_file_free(song);
        midi_input_close(&midi_device);
        return 1;
    }

    game_init(&game_state);

    // ===== Main Loop =====
    int running = 1;
    clock_t start_time = clock();
    double playhead_time = 0.0;
    const int TARGET_FPS = 60;
    const double FRAME_TIME = 1.0 / TARGET_FPS;

    printf("[*] Starting playback...\n");

    while (running) {
        // Calculate elapsed time
        double elapsed = (double)(clock() - start_time) / CLOCKS_PER_SEC;
        playhead_time = elapsed;

        // ===== Input: Read MIDI Keyboard =====
        midi_note_event_t keyboard_input;
        if (midi_input_read(&midi_device, &keyboard_input) == 0) {
            // Player pressed a key
            synth_note_on(&synth, keyboard_input.note, keyboard_input.velocity);

            // Check against expected notes
            song_note_t *expected = midi_file_get_active_notes(
                song, playhead_time, 150, NULL  // 150ms tolerance window
            );
            if (expected) {
                hit_quality_t quality = game_check_note(
                    &game_state, keyboard_input, expected, 150
                );
                int points = game_calculate_points(quality, game_state.combo_streak);
                game_state.score += points;

                // Visual feedback
                ui_show_feedback(&ui, quality_to_string(quality), 640, 360);
            }
        }

        // ===== Processing: Update Synth =====
        synth_update(&synth);

        // ===== Output: Render UI =====
        ui_render(&ui, &game_state, song, playhead_time);

        // Frame cap
        usleep((int)(FRAME_TIME * 1000000));

        // Check for quit (ESC key or window close)
        // TODO: Add SDL event handling
    }

    // ===== Cleanup =====
    printf("[*] Shutting down...\n");
    ui_close(&ui);
    synth_close(&synth);
    midi_file_free(song);
    midi_input_close(&midi_device);

    printf("[*] Final Score: %d | Accuracy: %.1f%%\n",
           game_state.score, game_state.accuracy_pct);

    return 0;
}
```

---

## Development Roadmap

### Phase 1: Core (Week 1-2)
- [ ] MIDI input (detect keyboard, read notes)
- [ ] MIDI file parsing (load .mid, extract notes)
- [ ] Fluidsynth basic playback
- [ ] Simple CLI output for testing

### Phase 2: Gamification (Week 3)
- [ ] Score calculation
- [ ] Accuracy checking (±tolerance windows)
- [ ] Combo streak system
- [ ] Basic UI (SDL2 window + text)

### Phase 3: Polish (Week 4)
- [ ] Visual piano keyboard
- [ ] Scrolling note timeline
- [ ] Hit feedback animations
- [ ] Settings menu (tempo, soundfont selection)

### Phase 4: Advanced (Post-MVP)
- [ ] Multi-track support
- [ ] Difficulty levels (beginner/intermediate/expert)
- [ ] Playback speed control (0.5x - 2.0x)
- [ ] High score leaderboard (SQLite)
- [ ] Mixxx integration via JACK

---

## Testing Strategy

### Unit Tests (CUnit or custom)

```c
// test/test_game.c

void test_perfect_hit() {
    game_state_t state;
    game_init(&state);

    midi_note_event_t played = {.note = 60, .timestamp = 1.0};
    song_note_t expected = {.note = 60, .time_sec = 1.0};

    hit_quality_t result = game_check_note(&state, played, &expected, 50);
    assert(result == HIT_PERFECT);
    assert(state.combo_streak == 1);
}

void test_miss() {
    game_state_t state;
    game_init(&state);

    midi_note_event_t played = {.note = 60, .timestamp = 1.5};
    song_note_t expected = {.note = 60, .time_sec = 1.0};

    hit_quality_t result = game_check_note(&state, played, &expected, 150);
    assert(result == HIT_MISS);
    assert(state.combo_streak == 0);
}
```

### Integration Testing
- Plug in real MIDI keyboard, verify note detection
- Load sample .mid files, verify playback sync
- Audio output routing to speakers/USB interface

---

## Troubleshooting

**MIDI Keyboard Not Detected**
```bash
# List MIDI devices
aconnect -l

# Use ALSA directly if RtMidi fails
alsactl init
```

**Audio Latency Issues**
```bash
# Use JACK for low-latency (< 10ms)
jackd -P80 -p16 -t2000 -dalsa -P -r44100 -p512 -n3

# Check buffer size (smaller = lower latency, higher CPU)
```

**Fluidsynth Not Loading Soundfont**
```bash
# Verify soundfont exists
ls /usr/share/sounds/sf2/

# Set correct path in config.c
```

---

## References

- **RtMidi**: http://www.music.mcgill.ca/~gary/rtmidi/
- **libsmf**: http://smf.sourceforge.net/
- **Fluidsynth**: http://www.fluidsynth.org/
- **SDL2**: https://wiki.libsdl.org/
- **JACK Audio**: https://jackaudio.org/

---

## License & Contribution

This project is open source (MIT license). Contributions welcome—fork and submit PRs!

