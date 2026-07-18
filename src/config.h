#ifndef CONFIG_H
#define CONFIG_H

typedef struct {
    char soundfont_path[512];
    char audio_driver[32];      /* "" = platform default, or "alsa"/"jack"/... */
    int window_width;
    int window_height;
    int tolerance_ms;           /* Widest hit window passed to the game */
    double playback_speed;      /* 1.0 = normal */
    int autoplay;               /* 1 = synth plays the song (no keyboard needed) */
} app_config_t;

/* Fill cfg with defaults, locating a soundfont from well-known paths. */
void config_init(app_config_t *cfg);

/* Optionally override defaults from a simple key=value file.
 * Missing file is not an error. Returns 0 on success. */
int config_load(app_config_t *cfg, const char *path);

/* Path of the soundfont chosen by the last config_init/config_load.
 * Returns NULL if none was found. */
const char *config_soundfont_path(void);

#endif
