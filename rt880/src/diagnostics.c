#include "wavex/diagnostics.h"

void wavex_diagnostics_init(wavex_diagnostics_t *diagnostics)
{
    size_t i;

    if (diagnostics == 0) {
        return;
    }
    for (i = 0U; i < WAVEX_DIAGNOSTICS_CAPACITY; ++i) {
        diagnostics->entries[i].sequence = 0U;
        diagnostics->entries[i].level = WAVEX_LOG_INFO;
        diagnostics->entries[i].code = WAVEX_EVENT_STARTUP;
        diagnostics->entries[i].value = 0;
    }
    diagnostics->next = 0U;
    diagnostics->count = 0U;
    diagnostics->next_sequence = 1U;
}

void wavex_diagnostics_record(wavex_diagnostics_t *diagnostics,
                              wavex_log_level_t level,
                              wavex_event_code_t code,
                              int32_t value)
{
    wavex_log_entry_t *entry;

    if (diagnostics == 0 || (int)level < (int)WAVEX_LOG_INFO ||
        (int)level > (int)WAVEX_LOG_ERROR ||
        (int)code < (int)WAVEX_EVENT_STARTUP ||
        (int)code > (int)WAVEX_EVENT_DISPLAY_CHANGED) {
        return;
    }

    entry = &diagnostics->entries[diagnostics->next];
    entry->sequence = diagnostics->next_sequence++;
    entry->level = level;
    entry->code = code;
    entry->value = value;
    diagnostics->next = (diagnostics->next + 1U) % WAVEX_DIAGNOSTICS_CAPACITY;
    if (diagnostics->count < WAVEX_DIAGNOSTICS_CAPACITY) {
        ++diagnostics->count;
    }
}

size_t wavex_diagnostics_count(const wavex_diagnostics_t *diagnostics)
{
    return diagnostics != 0 ? diagnostics->count : 0U;
}

bool wavex_diagnostics_get(const wavex_diagnostics_t *diagnostics,
                           size_t chronological_index,
                           wavex_log_entry_t *entry)
{
    size_t oldest;

    if (diagnostics == 0 || entry == 0 ||
        chronological_index >= diagnostics->count) {
        return false;
    }
    oldest = (diagnostics->next + WAVEX_DIAGNOSTICS_CAPACITY -
              diagnostics->count) % WAVEX_DIAGNOSTICS_CAPACITY;
    *entry = diagnostics->entries[
        (oldest + chronological_index) % WAVEX_DIAGNOSTICS_CAPACITY];
    return true;
}

void wavex_diagnostics_clear(wavex_diagnostics_t *diagnostics)
{
    if (diagnostics == 0) {
        return;
    }
    diagnostics->next = 0U;
    diagnostics->count = 0U;
}
