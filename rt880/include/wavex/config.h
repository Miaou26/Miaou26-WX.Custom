#ifndef WAVEX_CONFIG_H
#define WAVEX_CONFIG_H

#include "wavex/channels.h"
#include "wavex/storage.h"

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
bool wavex_config_save_storage(const wavex_storage_t *storage,
                               const wavex_config_t *config);
bool wavex_config_load_storage(const wavex_storage_t *storage,
                               wavex_config_t *config);

#endif
