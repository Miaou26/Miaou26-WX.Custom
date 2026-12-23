#include "wavex/diagnostics.h"

#include <assert.h>
#include <stdio.h>

int main(void)
{
    wavex_diagnostics_t diagnostics;
    wavex_log_entry_t entry;
    uint32_t expected_first;

    wavex_diagnostics_init(&diagnostics);
    assert(wavex_diagnostics_count(&diagnostics) == 0U);
    assert(!wavex_diagnostics_get(&diagnostics, 0U, &entry));

    wavex_diagnostics_record(&diagnostics, WAVEX_LOG_INFO,
                             WAVEX_EVENT_STARTUP, 0);
    wavex_diagnostics_record(&diagnostics, WAVEX_LOG_WARNING,
                             WAVEX_EVENT_CONFIG_DEFAULTS, 1);
    assert(wavex_diagnostics_count(&diagnostics) == 2U);
    assert(wavex_diagnostics_get(&diagnostics, 0U, &entry));
    assert(entry.sequence == 1U && entry.code == WAVEX_EVENT_STARTUP);
    assert(wavex_diagnostics_get(&diagnostics, 1U, &entry));
    assert(entry.level == WAVEX_LOG_WARNING);

    for (expected_first = 0U; expected_first < WAVEX_DIAGNOSTICS_CAPACITY + 5U;
         ++expected_first) {
        wavex_diagnostics_record(&diagnostics, WAVEX_LOG_INFO,
                                 WAVEX_EVENT_VFO_TUNED,
                                 (int32_t)expected_first);
    }
    assert(wavex_diagnostics_count(&diagnostics) == WAVEX_DIAGNOSTICS_CAPACITY);
    assert(wavex_diagnostics_get(&diagnostics, 0U, &entry));
    assert(entry.value == 5);
    assert(entry.sequence == 8U);
    assert(wavex_diagnostics_get(&diagnostics, WAVEX_DIAGNOSTICS_CAPACITY - 1U,
                                 &entry));
    assert(entry.value == (int32_t)(WAVEX_DIAGNOSTICS_CAPACITY + 4U));

    wavex_diagnostics_clear(&diagnostics);
    assert(wavex_diagnostics_count(&diagnostics) == 0U);
    wavex_diagnostics_record(&diagnostics, WAVEX_LOG_ERROR,
                             WAVEX_EVENT_CONFIG_SAVE_FAILED, -1);
    assert(wavex_diagnostics_get(&diagnostics, 0U, &entry));
    assert(entry.sequence == WAVEX_DIAGNOSTICS_CAPACITY + 8U);
    puts("RT-880 diagnostics tests: OK");
    return 0;
}
