#include "wavex/hal.h"
bool wavex_hal_validate(const wavex_hal_t *hal)
{
 if (hal == 0 || hal->abi_version != WAVEX_HAL_ABI_VERSION ||
     hal->struct_size < sizeof(wavex_hal_t) || hal->start == 0 ||
     hal->stop == 0 || hal->display_present == 0 || hal->input_read == 0 ||
     hal->storage_read == 0 || hal->storage_write == 0) return false;
 if ((hal->capabilities & WAVEX_HAL_CAP_RADIO_TUNE) != 0U &&
     (hal->radio_tune == 0 || hal->radio_get_status == 0)) return false;
 return true;
}
bool wavex_hal_start(const wavex_hal_t *hal)
{ return wavex_hal_validate(hal) && hal->start(hal->context); }
void wavex_hal_stop(const wavex_hal_t *hal)
{ if (wavex_hal_validate(hal)) hal->stop(hal->context); }
