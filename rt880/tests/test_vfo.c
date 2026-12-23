#include "wavex/vfo.h"

#include <assert.h>
#include <stdint.h>

int main(void)
{
    wavex_vfo_t vfo;

    assert(wavex_vfo_init(&vfo, 400000000U, 480000000U,
                          430000000U, 12500U));
    assert(vfo.frequency_hz == 430000000U);
    assert(vfo.step_hz == 12500U);

    assert(wavex_vfo_step_up(&vfo));
    assert(vfo.frequency_hz == 430012500U);
    assert(wavex_vfo_step_down(&vfo));
    assert(vfo.frequency_hz == 430000000U);

    assert(wavex_vfo_set_step(&vfo, 25000U));
    assert(wavex_vfo_step_up(&vfo));
    assert(vfo.frequency_hz == 430025000U);

    assert(!wavex_vfo_set_frequency(&vfo, 399999999U));
    assert(vfo.frequency_hz == 430025000U);
    assert(!wavex_vfo_set_step(&vfo, 0U));
    assert(vfo.step_hz == 25000U);

    assert(wavex_vfo_init(&vfo, 100U, 200U, 100U, 50U));
    assert(!wavex_vfo_step_down(&vfo));
    assert(vfo.frequency_hz == 100U);
    assert(wavex_vfo_set_frequency(&vfo, 200U));
    assert(!wavex_vfo_step_up(&vfo));
    assert(vfo.frequency_hz == 200U);

    assert(!wavex_vfo_init(&vfo, 200U, 100U, 150U, 1U));
    assert(!wavex_vfo_init(&vfo, 100U, 200U, 99U, 1U));
    assert(!wavex_vfo_init(&vfo, 100U, 200U, 150U, 0U));
    assert(!wavex_vfo_init(0, 100U, 200U, 150U, 1U));

    assert(wavex_vfo_init(&vfo, 0U, UINT32_MAX,
                          UINT32_MAX - 2U, 10U));
    assert(!wavex_vfo_step_up(&vfo));
    assert(vfo.frequency_hz == UINT32_MAX - 2U);

    assert(wavex_vfo_init(&vfo, 0U, UINT32_MAX, 2U, 10U));
    assert(!wavex_vfo_step_down(&vfo));
    assert(vfo.frequency_hz == 2U);

    return 0;
}
