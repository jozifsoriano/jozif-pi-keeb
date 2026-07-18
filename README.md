# MIDI Piano — Raspberry Pi Learning Game

A C application that turns a Raspberry Pi into an interactive MIDI piano
trainer. Plug in a MIDI keyboard, load a `.mid` file, and play along —
falling notes scroll toward an on-screen keyboard while you earn points
for accurate, well-timed playing.

- **Input:** real-time MIDI keyboard via RtMidi
- **Sound:** Fluidsynth piano synthesis (ALSA/JACK/CoreAudio)
- **Songs:** standard MIDI files parsed with libsmf
- **UI:** SDL2 — scrolling note timeline, 88-key piano display, score/combo
  HUD, floating hit feedback (built-in bitmap font, no TTF dependency)
- **Game:** Perfect/Good/OK timing windows, combo streaks, accuracy tracking

## Install dependencies

**Raspberry Pi OS / Debian:**

```bash
sudo apt-get update
sudo apt-get install -y build-essential git pkg-config \
  librtmidi-dev libsmf-dev libfluidsynth-dev libsdl2-dev \
  alsa-utils fluid-soundfont-gm
```

**macOS (development):** `brew install rtmidi libsmf fluid-synth sdl2 pkg-config`

## Build & run

```bash
make                # builds bin/midi-piano
make test           # runs unit + integration tests
make run            # play along with the bundled Twinkle Twinkle
make demo           # --autoplay: watch/listen without a keyboard
```

Or with CMake: `mkdir build && cd build && cmake .. && make && ctest`

```
Usage: bin/midi-piano [options] <midi_file.mid>
  --autoplay        Synth plays the song itself (demo mode)
  --speed <f>       Playback speed multiplier (0.5 - 2.0)
  --driver <name>   Fluidsynth audio driver (alsa, jack, coreaudio, ...)
  --soundfont <sf2> Path to a soundfont file
  --config <file>   Load key=value config file
```

**Controls:** `SPACE` pause/resume · `R` restart · `ESC`/`Q` quit

## Scoring

| Hit           | Window  | Points          |
| ------------- | ------- | --------------- |
| PERFECT       | ±50 ms  | 100 × 1.5 = 150 |
| GOOD          | ±100 ms | 75 × 1.2 = 90   |
| OK            | ±150 ms | 50 × 1.0 = 50   |
| EARLY / LATE  | in tolerance, outside OK | 0 (breaks combo) |
| MISS          | wrong note / passed by   | −25 (breaks combo) |

Every completed 10-note streak adds a +10 bonus to the next hit.

## Configuration

Optional `midi-piano.conf` in the working directory (`key=value`):

```ini
soundfont=/usr/share/sounds/sf2/FluidR3_GM.sf2
audio_driver=alsa
window_width=1280
window_height=720
tolerance_ms=150
playback_speed=1.0
```

Soundfonts are auto-detected from `assets/soundfonts/` and the standard
`/usr/share/sounds/sf2/` locations.

## Project layout

```
src/
  main.c        event loop, argument parsing, note matching, autoplay
  midi_input.c  RtMidi keyboard input (C API, non-blocking polling)
  midi_file.c   libsmf parsing → sorted note timeline + windowed queries
  synth.c       Fluidsynth engine + audio driver
  game.c        timing windows, scoring, combos, accuracy
  ui.c          SDL2 renderer: falling notes, piano keys, HUD, feedback
  config.c      defaults, soundfont discovery, key=value config files
test/           assert-based unit + integration tests
examples/       sample songs (twinkle_twinkle.mid, generated 100 BPM)
```

## Troubleshooting

- **Keyboard not detected** — `aconnect -l` to list ALSA MIDI devices; the
  app opens the first available input port.
- **Audio latency** — use JACK:
  `jackd -P80 -p16 -t2000 -dalsa -r44100 -p512 -n3` then run with
  `--driver jack`. This also lets the synth co-exist with Mixxx.
- **No soundfont** — install `fluid-soundfont-gm` or pass
  `--soundfont path/to/font.sf2`.

## Roadmap

Phases 1–3 of the [project spec](MIDI_PIANO_PROJECT.md) are implemented
(core input/parsing/synthesis, gamification, visual keyboard + timeline).
Phase 4 ideas: multi-track/difficulty support, high-score persistence
(SQLite), richer Mixxx/JACK integration.

## License

MIT — contributions welcome.
