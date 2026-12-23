#include "wavex/vfo.h"

bool wavex_vfo_init(wavex_vfo_t *vfo,
                    uint32_t minimum_hz,
                    uint32_t maximum_hz,
                    uint32_t initial_hz,
                    uint32_t step_hz)
{
    if (vfo == 0 || minimum_hz > maximum_hz ||
        initial_hz < minimum_hz || initial_hz > maximum_hz ||
        step_hz == 0U) {
        return false;
    }

    vfo->minimum_hz = minimum_hz;
    vfo->maximum_hz = maximum_hz;
    vfo->frequency_hz = initial_hz;
    vfo->step_hz = step_hz;
    return true;
}

bool wavex_vfo_set_frequency(wavex_vfo_t *vfo, uint32_t frequency_hz)
{
    if (vfo == 0 || frequency_hz < vfo->minimum_hz ||
        frequency_hz > vfo->maximum_hz) {
        return false;
    }

    vfo->frequency_hz = frequency_hz;
    return true;
}

bool wavex_vfo_set_step(wavex_vfo_t *vfo, uint32_t step_hz)
{
    if (vfo == 0 || step_hz == 0U) {
        return false;
    }

    vfo->step_hz = step_hz;
    return true;
}

bool wavex_vfo_step_up(wavex_vfo_t *vfo)
{
    if (vfo == 0 || vfo->step_hz == 0U ||
        vfo->frequency_hz > vfo->maximum_hz ||
        vfo->step_hz > vfo->maximum_hz - vfo->frequency_hz) {
        return false;
    }

    vfo->frequency_hz += vfo->step_hz;
    return true;
}

bool wavex_vfo_step_down(wavex_vfo_t *vfo)
{
    if (vfo == 0 || vfo->step_hz == 0U ||
        vfo->frequency_hz < vfo->minimum_hz ||
        vfo->step_hz > vfo->frequency_hz - vfo->minimum_hz) {
        return false;
    }

    vfo->frequency_hz -= vfo->step_hz;
    return true;
}
