#include "wavex/config.h"
#include "wavex/bands.h"
#include "wavex/storage.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef WAVEX_CONFIG_TESTING
#include "wavex/config_test.h"

static wavex_config_file_ops_t config_test_file_ops = {
    remove,
    rename
};

void wavex_config_test_set_file_ops(const wavex_config_file_ops_t *ops)
{
    config_test_file_ops.remove_fn = ops != NULL && ops->remove_fn != NULL
                                        ? ops->remove_fn : remove;
    config_test_file_ops.rename_fn = ops != NULL && ops->rename_fn != NULL
                                         ? ops->rename_fn : rename;
}

#define config_remove(path) config_test_file_ops.remove_fn(path)
#define config_rename(old_path, new_path) \
    config_test_file_ops.rename_fn((old_path), (new_path))
#else
#define config_remove(path) remove(path)
#define config_rename(old_path, new_path) rename((old_path), (new_path))
#endif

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
            !wavex_frequency_is_supported(channel->frequency_hz) ||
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

    const unsigned char *cursor;

    if (text == NULL || value == NULL || *text == '\0') {
        return false;
    }
    /* The on-disk format is deliberately strict: ASCII decimal digits only. */
    for (cursor = (const unsigned char *)text; *cursor != '\0'; ++cursor) {
        if (*cursor < '0' || *cursor > '9') {
            return false;
        }
    }
    errno = 0;
    parsed = strtoul(text, &end, 10);
    if (errno != 0 || *end != '\0' || parsed > maximum) {
        return false;
    }
    *value = parsed;
    return true;
}

static bool config_load_file(const char *path, wavex_config_t *config);

bool wavex_config_save(const char *path, const wavex_config_t *config)
{
    char temporary[1024];
    char backup[1024];
    char previous[1024];
    FILE *file;
    FILE *check;
    wavex_config_t verified;
    size_t i;
    bool ok = true;
    bool primary_exists = false;
    bool backup_exists = false;
    bool backup_rotated = false;
    bool primary_rotated = false;

    if (path == NULL || path[0] == '\0' || !valid_config(config) ||
        strlen(path) + sizeof(".bak.prev.tmp") >= sizeof(temporary)) {
        return false;
    }
    (void)snprintf(temporary, sizeof(temporary), "%s.tmp", path);
    (void)snprintf(backup, sizeof(backup), "%s.bak", path);
    (void)snprintf(previous, sizeof(previous), "%s.bak.prev", path);

    file = fopen(temporary, "w");
    if (file == NULL) return false;
    if (fprintf(file, "WAVEX_RT880_CONFIG %u\nbrightness=%u\ntheme=%u\nselected=%u\n",
                WAVEX_CONFIG_VERSION, config->brightness,
                config->dark_theme ? 1U : 0U,
                (unsigned int)config->channels.selected_index) < 0) ok = false;
    for (i = 0U; ok && i < config->channels.count; ++i) {
        const wavex_channel_t *channel = &config->channels.items[i];
        if (fprintf(file, "channel=%s|%u|%u\n", channel->name,
                    (unsigned int)channel->frequency_hz,
                    (unsigned int)channel->step_hz) < 0) ok = false;
    }
    if (fclose(file) != 0) ok = false;
    if (!ok || !config_load_file(temporary, &verified)) {
        (void)config_remove(temporary);
        return false;
    }

    /* Probe both destinations; only ENOENT is treated as absence. */
    errno = 0;
    check = fopen(path, "r");
    if (check != NULL) {
        primary_exists = true;
        if (fclose(check) != 0) {
            (void)config_remove(temporary);
            return false;
        }
    } else if (errno != ENOENT) {
        (void)config_remove(temporary);
        return false;
    }

    errno = 0;
    check = fopen(backup, "r");
    if (check != NULL) {
        backup_exists = true;
        if (fclose(check) != 0) {
            (void)config_remove(temporary);
            return false;
        }
    } else if (errno != ENOENT) {
        (void)config_remove(temporary);
        return false;
    }

    /*
     * Rotate the older backup first. The current primary remains untouched
     * until its replacement backup can be installed. At most two generations
     * are retained: .bak (previous primary) and .bak.prev (older .bak).
     */
    if (primary_exists && backup_exists) {
        if (config_remove(previous) != 0 && errno != ENOENT) {
            (void)config_remove(temporary);
            return false;
        }
        if (config_rename(backup, previous) != 0) {
            (void)config_remove(temporary);
            return false;
        }
        backup_rotated = true;
    }

    if (primary_exists) {
        if (config_rename(path, backup) != 0) {
            if (backup_rotated) (void)config_rename(previous, backup);
            (void)config_remove(temporary);
            return false;
        }
        primary_rotated = true;
    }

    if (config_rename(temporary, path) != 0) {
        /* Restore the old primary whenever installation of the new one fails. */
        if (primary_rotated) (void)config_rename(backup, path);
        if (backup_rotated) (void)config_rename(previous, backup);
        (void)config_remove(temporary);
        return false;
    }
    return true;
}

static bool config_load_file(const char *path, wavex_config_t *config)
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
        /* Every serialized record is newline-terminated. Reject partial
         * final records as well as lines that do not fit in the input buffer. */
        if (length == 0U || line[length - 1U] != '\n') {
            (void)fclose(file);
            return false;
        }
        line[--length] = '\0';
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
                !parse_number(frequency_text, WAVEX_UHF_MAX_FREQUENCY_HZ, &frequency) ||
                !parse_number(step_text, 4294967295UL, &step) ||
                !wavex_frequency_is_supported((uint32_t)frequency) || step == 0UL ||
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


#define WAVEX_CONFIG_STORAGE_KEY "rt880.config.v1"

bool wavex_config_save_storage(const wavex_storage_t *storage,
                               const wavex_config_t *config)
{
    char buffer[WAVEX_STORAGE_VALUE_MAX_SIZE];
    size_t used = 0U;
    size_t i;
    int written;

    if (storage == NULL || !valid_config(config)) return false;
    written = snprintf(buffer, sizeof(buffer),
                       "WAVEX_RT880_CONFIG %u\nbrightness=%u\ntheme=%u\nselected=%u\n",
                       WAVEX_CONFIG_VERSION, config->brightness,
                       config->dark_theme ? 1U : 0U,
                       (unsigned int)config->channels.selected_index);
    if (written < 0 || (size_t)written >= sizeof(buffer)) return false;
    used = (size_t)written;
    for (i = 0U; i < config->channels.count; ++i) {
        const wavex_channel_t *channel = &config->channels.items[i];
        written = snprintf(buffer + used, sizeof(buffer) - used,
                           "channel=%s|%u|%u\n", channel->name,
                           (unsigned int)channel->frequency_hz,
                           (unsigned int)channel->step_hz);
        if (written < 0 || (size_t)written >= sizeof(buffer) - used)
            return false;
        used += (size_t)written;
    }
    return wavex_storage_write(storage, WAVEX_CONFIG_STORAGE_KEY,
                               buffer, used);
}

bool wavex_config_load_storage(const wavex_storage_t *storage,
                               wavex_config_t *config)
{
    char buffer[WAVEX_STORAGE_VALUE_MAX_SIZE + 1U];
    size_t length = 0U;
    size_t line_number = 0U;
    char *cursor;
    wavex_config_t loaded;
    bool selected_seen = false;

    if (storage == NULL || config == NULL ||
        !wavex_storage_read(storage, WAVEX_CONFIG_STORAGE_KEY, buffer,
                            WAVEX_STORAGE_VALUE_MAX_SIZE, &length) ||
        length == 0U || length > WAVEX_STORAGE_VALUE_MAX_SIZE ||
        memchr(buffer, '\0', length) != NULL) return false;
    buffer[length] = '\0';
    wavex_config_defaults(&loaded);
    cursor = buffer;

    while (*cursor != '\0') {
        char *line = cursor;
        char *newline = strchr(cursor, '\n');
        size_t line_length;
        unsigned long value;

        if (newline != NULL) {
            *newline = '\0';
            cursor = newline + 1;
        } else {
            /* The serializer always terminates every record with a newline. */
            return false;
        }
        line_length = strlen(line);
        if (line_length > 0U && line[line_length - 1U] == '\r')
            line[--line_length] = '\0';
        if (line_length == 0U) return false;
        ++line_number;

        if (line_number == 1U) {
            if (strcmp(line, "WAVEX_RT880_CONFIG 1") != 0) return false;
        } else if (line_number == 2U) {
            if (strncmp(line, "brightness=", 11U) != 0 ||
                !parse_number(line + 11U, 10UL, &value) || value < 1UL)
                return false;
            loaded.brightness = (unsigned int)value;
        } else if (line_number == 3U) {
            if (strncmp(line, "theme=", 6U) != 0 ||
                !parse_number(line + 6U, 1UL, &value)) return false;
            loaded.dark_theme = value != 0UL;
        } else if (line_number == 4U) {
            if (strncmp(line, "selected=", 9U) != 0 ||
                !parse_number(line + 9U, WAVEX_CHANNEL_MAX_COUNT, &value))
                return false;
            loaded.channels.selected_index = (size_t)value;
            selected_seen = true;
        } else {
            char *name;
            char *frequency_text;
            char *step_text;
            char *separator;
            unsigned long frequency;
            unsigned long step;

            if (strncmp(line, "channel=", 8U) != 0 ||
                loaded.channels.count >= WAVEX_CHANNEL_MAX_COUNT) return false;
            name = line + 8U;
            separator = strchr(name, '|');
            if (separator == NULL) return false;
            *separator = '\0';
            frequency_text = separator + 1;
            separator = strchr(frequency_text, '|');
            if (separator == NULL) return false;
            *separator = '\0';
            step_text = separator + 1;
            if (strchr(step_text, '|') != NULL ||
                !parse_number(frequency_text, WAVEX_UHF_MAX_FREQUENCY_HZ, &frequency) ||
                !parse_number(step_text, 4294967295UL, &step) ||
                !wavex_frequency_is_supported((uint32_t)frequency) || step == 0UL ||
                !wavex_channels_add(&loaded.channels, name,
                                    (uint32_t)frequency, (uint32_t)step))
                return false;
        }
    }

    if (line_number < 4U || !selected_seen || !valid_config(&loaded))
        return false;
    *config = loaded;
    return true;
}


bool wavex_config_load(const char *path, wavex_config_t *config)
{
    char backup_path[1024];
    char previous_path[1024];

    if (path == NULL || config == NULL || path[0] == '\0' ||
        strlen(path) + sizeof(".bak.prev") > sizeof(backup_path)) {
        return false;
    }

    /* Prefer the newest valid generation, then fall back one generation. */
    if (config_load_file(path, config)) return true;

    (void)snprintf(backup_path, sizeof(backup_path), "%s.bak", path);
    if (config_load_file(backup_path, config)) return true;

    (void)snprintf(previous_path, sizeof(previous_path), "%s.bak.prev", path);
    return config_load_file(previous_path, config);
}
