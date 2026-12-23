#ifndef WAVEX_DIAGNOSTICS_H
#define WAVEX_DIAGNOSTICS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define WAVEX_DIAGNOSTICS_CAPACITY 64U

typedef enum {
    WAVEX_LOG_INFO = 0,
    WAVEX_LOG_WARNING,
    WAVEX_LOG_ERROR
} wavex_log_level_t;

typedef enum {
    WAVEX_EVENT_STARTUP = 1,
    WAVEX_EVENT_CONFIG_LOADED,
    WAVEX_EVENT_CONFIG_DEFAULTS,
    WAVEX_EVENT_CONFIG_SAVED,
    WAVEX_EVENT_CONFIG_SAVE_FAILED,
    WAVEX_EVENT_VFO_TUNED,
    WAVEX_EVENT_CHANNEL_ADDED,
    WAVEX_EVENT_CHANNEL_UPDATED,
    WAVEX_EVENT_CHANNEL_DELETED,
    WAVEX_EVENT_CHANNEL_SELECTED,
    WAVEX_EVENT_MENU_ACTION,
    WAVEX_EVENT_SCAN_TOGGLED,
    WAVEX_EVENT_DISPLAY_CHANGED
} wavex_event_code_t;

typedef struct {
    uint32_t sequence;
    wavex_log_level_t level;
    wavex_event_code_t code;
    int32_t value;
} wavex_log_entry_t;

typedef struct {
    wavex_log_entry_t entries[WAVEX_DIAGNOSTICS_CAPACITY];
    size_t next;
    size_t count;
    uint32_t next_sequence;
} wavex_diagnostics_t;

void wavex_diagnostics_init(wavex_diagnostics_t *diagnostics);
void wavex_diagnostics_record(wavex_diagnostics_t *diagnostics,
                              wavex_log_level_t level,
                              wavex_event_code_t code,
                              int32_t value);
size_t wavex_diagnostics_count(const wavex_diagnostics_t *diagnostics);
bool wavex_diagnostics_get(const wavex_diagnostics_t *diagnostics,
                           size_t chronological_index,
                           wavex_log_entry_t *entry);
void wavex_diagnostics_clear(wavex_diagnostics_t *diagnostics);

#endif
