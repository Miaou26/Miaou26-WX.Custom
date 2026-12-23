#include "wavex/hal.h"

#include <stddef.h>

#define WAVEX_HAL_REQUIRED_SIZE offsetof(wavex_hal_t, radio_tune)
#define WAVEX_HAL_KNOWN_CAPABILITIES WAVEX_HAL_CAP_RADIO_TUNE

bool wavex_hal_validate(const wavex_hal_t *hal)
{
    if (hal == NULL || hal->abi_version != WAVEX_HAL_ABI_VERSION ||
        hal->struct_size < WAVEX_HAL_REQUIRED_SIZE ||
        (hal->capabilities & ~WAVEX_HAL_KNOWN_CAPABILITIES) != 0U ||
        hal->start == NULL || hal->stop == NULL ||
        hal->display_present == NULL || hal->input_read == NULL ||
        hal->storage_read == NULL || hal->storage_write == NULL) {
        return false;
    }

    if ((hal->capabilities & WAVEX_HAL_CAP_RADIO_TUNE) != 0U) {
        if (hal->struct_size < sizeof(*hal) ||
            hal->radio_tune == NULL || hal->radio_get_status == NULL) {
            return false;
        }
    }

    return true;
}

bool wavex_hal_start(const wavex_hal_t *hal)
{
    return wavex_hal_validate(hal) && hal->start(hal->context);
}

void wavex_hal_stop(const wavex_hal_t *hal)
{
    if (wavex_hal_validate(hal)) {
        hal->stop(hal->context);
    }
}
