#include "wavex/config.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool valid_config(const wavex_config_t *config)
{
    size_t i;

    if (config == NULL || config->brightness < 1U ||
        config->brightness > 10U ||
        config->channels.count > WAVEX_CHANNEL_MAX_COUNT ||
        (config->channels.count == 0U &&
         config->channels.selected_index != 0U) ||
        (config->channels.count > 0U &&
         config->channels.selected_index >= config->channels.count)) {
        return false;
    }

    for (i = 0U; i < config->channels.count; ++i) {
        const wavex_channel_t *channel = &config->channels.items[i];
        size_t length = 0U;
        while (length < WAVEX_CHANNEL_NAME_LENGTH &&
               channel->name[length] != '\0') {
            if (channel->name[length] == '|' ||
                channel->name[length] == '\r' ||
                channel->name[length] == '\n') {
                return false;
            }
            ++length;
        }
        if (length == 0U || length >= WAVEX_CHANNEL_NAME_LENGTH ||
            channel->frequency_hz < 400000000U ||
            channel->frequency_hz > 480000000U ||
            channel->step_hz == 0U) {
            return false;
        }
    }
    return true;
}

void wavex_config_defaults(wavex_config_t *config)
{
    if (config == NULL) {
        return;
    }
    config->brightness = WAVEX_CONFIG_DEFAULT_BRIGHTNESS;
    config->dark_theme = false;
    wavex_channels_init(&config->channels);
}

static bool parse_number(const char *text, unsigned long maximum,
                         unsigned long *value)
{
    char *end;
    unsigned long parsed;

    if (text == NULL || value == NULL || *text == '\0' ||
        *text == '-' || *text == '+') {
        return false;
    }
    errno = 0;
    parsed = strtoul(text, &end, 10);
    if (errno != 0 || *end != '\0' || parsed > maximum) {
        return false;
    }
    *value = parsed;
    return true;
}

bool wavex_config_save(const char *path, const wavex_config_t *config)
{
    char temporary[1024];
    char backup[1024];
    FILE *file;
    size_t i;
    bool ok = true;

    if (path == NULL || path[0] == '\0' || !valid_config(config) ||
        strlen(path) + 5U >= sizeof(temporary)) {
        return false;
    }
    (void)snprintf(temporary, sizeof(temporary), "%s.tmp", path);
    (void)snprintf(backup, sizeof(backup), "%s.bak", path);
    file = fopen(temporary, "w");
    if (file == NULL) {
        return false;
    }

    if (fprintf(file, "WAVEX_RT880_CONFIG %u\nbrightness=%u\ntheme=%u\nselected=%u\n",
                WAVEX_CONFIG_VERSION, config->brightness,
                config->dark_theme ? 1U : 0U,
                (unsigned int)config->channels.selected_index) < 0) {
        ok = false;
    }
    for (i = 0U; ok && i < config->channels.count; ++i) {
        const wavex_channel_t *channel = &config->channels.items[i];
        if (fprintf(file, "channel=%s|%u|%u\n", channel->name,
                    (unsigned int)channel->frequency_hz,
                    (unsigned int)channel->step_hz) < 0) {
            ok = false;
        }
    }
    if (fclose(file) != 0) {
        ok = false;
    }
    if (!ok) {
        (void)remove(temporary);
        return false;
    }
    if (rename(temporary, path) == 0) {
        return true;
    }

    /* Some C libraries do not replace an existing destination with rename(). */
    (void)remove(backup);
    if (rename(path, backup) != 0) {
        (void)remove(temporary);
        return false;
    }
    if (rename(temporary, path) != 0) {
        (void)rename(backup, path);
        (void)remove(temporary);
        return false;
    }
    (void)remove(backup);
    return true;
}

bool wavex_config_load(const char *path, wavex_config_t *config)
{
    char line[128];
    char *separator;
    unsigned long value;
    FILE *file;
    wavex_config_t loaded;
    size_t line_number = 0U;
    bool selected_seen = false;
    bool io_error;

    if (path == NULL || config == NULL) {
        return false;
    }
    file = fopen(path, "r");
    if (file == NULL) {
        return false;
    }
    wavex_config_defaults(&loaded);

    while (fgets(line, sizeof(line), file) != NULL) {
        size_t length = strlen(line);
        ++line_number;
        if (length == 0U || line[length - 1U] != '\n') {
            if (!feof(file)) {
                (void)fclose(file);
                return false;
            }
        } else {
            line[--length] = '\0';
        }
        if (length > 0U && line[length - 1U] == '\r') {
            line[--length] = '\0';
        }

        if (line_number == 1U) {
            if (strcmp(line, "WAVEX_RT880_CONFIG 1") != 0) {
                (void)fclose(file);
                return false;
            }
        } else if (line_number == 2U) {
            if (strncmp(line, "brightness=", 11U) != 0 ||
                !parse_number(line + 11U, 10UL, &value) || value < 1UL) {
                (void)fclose(file);
                return false;
            }
            loaded.brightness = (unsigned int)value;
        } else if (line_number == 3U) {
            if (strncmp(line, "theme=", 6U) != 0 ||
                !parse_number(line + 6U, 1UL, &value)) {
                (void)fclose(file);
                return false;
            }
            loaded.dark_theme = value != 0UL;
        } else if (line_number == 4U) {
            if (strncmp(line, "selected=", 9U) != 0 ||
                !parse_number(line + 9U, WAVEX_CHANNEL_MAX_COUNT, &value)) {
                (void)fclose(file);
                return false;
            }
            loaded.channels.selected_index = (size_t)value;
            selected_seen = true;
        } else {
            char *name;
            char *frequency_text;
            char *step_text;
            unsigned long frequency;
            unsigned long step;

            if (strncmp(line, "channel=", 8U) != 0 ||
                loaded.channels.count >= WAVEX_CHANNEL_MAX_COUNT) {
                (void)fclose(file);
                return false;
            }
            name = line + 8U;
            separator = strchr(name, '|');
            if (separator == NULL) {
                (void)fclose(file);
                return false;
            }
            *separator = '\0';
            frequency_text = separator + 1;
            separator = strchr(frequency_text, '|');
            if (separator == NULL) {
                (void)fclose(file);
                return false;
            }
            *separator = '\0';
            step_text = separator + 1;
            if (strchr(step_text, '|') != NULL ||
                !parse_number(frequency_text, 480000000UL, &frequency) ||
                !parse_number(step_text, 4294967295UL, &step) ||
                frequency < 400000000UL || step == 0UL ||
                !wavex_channels_add(&loaded.channels, name,
                                    (uint32_t)frequency, (uint32_t)step)) {
                (void)fclose(file);
                return false;
            }
        }
    }

    io_error = ferror(file) != 0;
    if (fclose(file) != 0) {
        io_error = true;
    }
    if (io_error || line_number < 4U || !selected_seen ||
        !valid_config(&loaded)) {
        return false;
    }
    *config = loaded;
    return true;
}
