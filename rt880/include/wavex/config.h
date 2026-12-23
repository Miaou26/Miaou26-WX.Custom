#ifndef WAVEX_CONFIG_H
#define WAVEX_CONFIG_H

#include "wavex/channels.h"

#include <stdbool.h>

#define WAVEX_CONFIG_VERSION 1U
#define WAVEX_CONFIG_DEFAULT_BRIGHTNESS 7U

typedef struct {
    unsigned int brightness;
    bool dark_theme;
    wavex_channels_t channels;
} wavex_config_t;

void wavex_config_defaults(wavex_config_t *config);
bool wavex_config_save(const char *path, const wavex_config_t *config);
bool wavex_config_load(const char *path, wavex_config_t *config);

#endif
