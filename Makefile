CC      ?= gcc
PKGS     = rtmidi smf fluidsynth sdl2
CFLAGS  += -Wall -Wextra -O2 -std=c11 $(shell pkg-config --cflags $(PKGS))
LDLIBS  += $(shell pkg-config --libs $(PKGS)) -lpthread -lm

SRC    = src/main.c src/midi_input.c src/midi_file.c src/synth.c src/game.c src/ui.c src/config.c
OBJ    = $(SRC:.c=.o)
TARGET = bin/midi-piano

all: $(TARGET)

$(TARGET): $(OBJ)
	@mkdir -p bin
	$(CC) $(OBJ) $(LDLIBS) -o $(TARGET)

%.o: %.c $(wildcard src/*.h)
	$(CC) $(CFLAGS) -c $< -o $@

# --- Tests -----------------------------------------------------------
# test_game has no external deps; test_midi_file needs libsmf + the
# bundled sample song (run from the repo root).

bin/test_game: test/test_game.c src/game.c
	@mkdir -p bin
	$(CC) -Wall -Wextra -O2 -std=c11 $^ -lm -o $@

bin/test_midi_file: test/test_midi_file.c src/midi_file.c
	@mkdir -p bin
	$(CC) -Wall -Wextra -O2 -std=c11 $(shell pkg-config --cflags smf) $^ \
		$(shell pkg-config --libs smf) -lm -o $@

test: bin/test_game bin/test_midi_file
	./bin/test_game
	./bin/test_midi_file

run: $(TARGET)
	./$(TARGET) examples/sample_songs/twinkle_twinkle.mid

demo: $(TARGET)
	./$(TARGET) --autoplay examples/sample_songs/twinkle_twinkle.mid

clean:
	rm -f $(OBJ) $(TARGET) bin/test_game bin/test_midi_file

.PHONY: all clean run demo test
