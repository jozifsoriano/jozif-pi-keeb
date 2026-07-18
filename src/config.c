#include "config.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char g_soundfont_path[512];

/* Well-known soundfont locations, checked in order. */
static const char *soundfont_candidates[] = {
    "assets/soundfonts/GeneralUser_GS_v1.471.sf2",
    "assets/soundfonts/default.sf2",
    "/usr/share/sounds/sf2/FluidR3_GM.sf2",          /* fluid-soundfont-gm */
    "/usr/share/sounds/sf2/default-GM.sf2",
    "/usr/share/sounds/sf2/TimGM6mb.sf2",            /* timgm6mb-soundfont */
    "/usr/local/share/fluidsynth/default.sf2",
    "/opt/homebrew/share/soundfonts/default.sf2",    /* macOS dev machine */
    NULL,
};

static int file_exists(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f)
        return 0;
    fclose(f);
    return 1;
}

void config_init(app_config_t *cfg) {
    memset(cfg, 0, sizeof(*cfg));
    cfg->window_width = 1280;
    cfg->window_height = 720;
    cfg->tolerance_ms = 150;
    cfg->playback_speed = 1.0;
    cfg->autoplay = 0;

    for (int i = 0; soundfont_candidates[i]; i++) {
        if (file_exists(soundfont_candidates[i])) {
            snprintf(cfg->soundfont_path, sizeof(cfg->soundfont_path), "%s",
                     soundfont_candidates[i]);
            break;
        }
    }
    snprintf(g_soundfont_path, sizeof(g_soundfont_path), "%s",
             cfg->soundfont_path);
}

static void strip_newline(char *s) {
    size_t n = strlen(s);
    while (n > 0 && (s[n - 1] == '\n' || s[n - 1] == '\r' || s[n - 1] == ' '))
        s[--n] = '\0';
}

int config_load(app_config_t *cfg, const char *path) {
    FILE *f = fopen(path, "r");
    if (!f)
        return 0; /* config file is optional */

    char line[600];
    while (fgets(line, sizeof(line), f)) {
        if (line[0] == '#' || line[0] == '\n')
            continue;
        char *eq = strchr(line, '=');
        if (!eq)
            continue;
        *eq = '\0';
        char *key = line;
        char *value = eq + 1;
        strip_newline(value);

        if (strcmp(key, "soundfont") == 0) {
            snprintf(cfg->soundfont_path, sizeof(cfg->soundfont_path), "%s", value);
            snprintf(g_soundfont_path, sizeof(g_soundfont_path), "%s", value);
        } else if (strcmp(key, "audio_driver") == 0) {
            snprintf(cfg->audio_driver, sizeof(cfg->audio_driver), "%s", value);
        } else if (strcmp(key, "window_width") == 0) {
            cfg->window_width = atoi(value);
        } else if (strcmp(key, "window_height") == 0) {
            cfg->window_height = atoi(value);
        } else if (strcmp(key, "tolerance_ms") == 0) {
            cfg->tolerance_ms = atoi(value);
        } else if (strcmp(key, "playback_speed") == 0) {
            cfg->playback_speed = atof(value);
        } else {
            fprintf(stderr, "config: unknown key '%s'\n", key);
        }
    }
    fclose(f);
    return 0;
}

const char *config_soundfont_path(void) {
    return g_soundfont_path[0] ? g_soundfont_path : NULL;
}
