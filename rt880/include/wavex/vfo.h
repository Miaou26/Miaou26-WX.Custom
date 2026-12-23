#ifndef WAVEX_VFO_H
#define WAVEX_VFO_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint32_t minimum_hz;
    uint32_t maximum_hz;
    uint32_t frequency_hz;
    uint32_t step_hz;
} wavex_vfo_t;

/* The range is a software guard only, not a statement of legal RF bands. */
bool wavex_vfo_init(wavex_vfo_t *vfo,
                    uint32_t minimum_hz,
                    uint32_t maximum_hz,
                    uint32_t initial_hz,
                    uint32_t step_hz);
bool wavex_vfo_set_frequency(wavex_vfo_t *vfo, uint32_t frequency_hz);
bool wavex_vfo_set_step(wavex_vfo_t *vfo, uint32_t step_hz);
bool wavex_vfo_step_up(wavex_vfo_t *vfo);
bool wavex_vfo_step_down(wavex_vfo_t *vfo);

#endif
