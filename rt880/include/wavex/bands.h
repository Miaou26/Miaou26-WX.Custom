#ifndef WAVEX_BANDS_H
#define WAVEX_BANDS_H

#include <stdbool.h>
#include <stdint.h>

/* Software-supported RT-880 segments; not a statement of legal privileges. */
#define WAVEX_VHF_MIN_FREQUENCY_HZ 136000000U
#define WAVEX_VHF_MAX_FREQUENCY_HZ 174000000U
#define WAVEX_UHF_MIN_FREQUENCY_HZ 400000000U
#define WAVEX_UHF_MAX_FREQUENCY_HZ 480000000U

static inline bool wavex_frequency_is_supported(uint32_t frequency_hz)
{
    return (frequency_hz >= WAVEX_VHF_MIN_FREQUENCY_HZ &&
            frequency_hz <= WAVEX_VHF_MAX_FREQUENCY_HZ) ||
           (frequency_hz >= WAVEX_UHF_MIN_FREQUENCY_HZ &&
            frequency_hz <= WAVEX_UHF_MAX_FREQUENCY_HZ);
}

#endif
