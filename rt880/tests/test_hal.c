#include "wavex/hal.h"
#include "wavex/hal_host.h"

#include <assert.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    bool started;
    unsigned displays;
    uint32_t hz;
} mock_t;

static bool start(void *p)
{
    ((mock_t *)p)->started = true;
    return true;
}

static void stop(void *p)
{
    ((mock_t *)p)->started = false;
}

static bool display(void *p, const wavex_radio_view_t *v,
                    unsigned b, bool d)
{
    mock_t *m = p;
    (void)d;
    if (!m->started || v == NULL || b < 1U || b > 10U) return false;
    ++m->displays;
    return true;
}

static bool input(void *p, wavex_hal_input_event_t *e)
{
    (void)p;
    if (e == NULL) return false;
    e->code = WAVEX_HAL_INPUT_UP;
    return true;
}

static bool read_store(void *p, const char *k, void *b, size_t c, size_t *n)
{
    (void)p;
    (void)k;
    if (b == NULL || c < 2U || n == NULL) return false;
    memcpy(b, "ok", 2U);
    *n = 2U;
    return true;
}

static bool write_store(void *p, const char *k, const void *d, size_t n)
{
    (void)p;
    return k != NULL && d != NULL && n > 0U;
}

static bool tune(void *p, uint32_t hz)
{
    ((mock_t *)p)->hz = hz;
    return true;
}

static bool status(void *p, wavex_hal_radio_status_t *s)
{
    if (s == NULL) return false;
    s->frequency_hz = ((mock_t *)p)->hz;
    s->available = true;
    return true;
}

int main(void)
{
    wavex_hal_t h;
    wavex_hal_host_context_t host;
    mock_t m = {0};
    wavex_hal_input_event_t e;
    wavex_hal_radio_status_t rs;
    wavex_radio_view_t v = {0};
    char bytes[4];
    size_t len = 0U;

    wavex_hal_host_init(&h, &host);
    assert(wavex_hal_validate(&h));
    assert(wavex_hal_start(&h));
    assert(h.input_read(h.context, &e) && e.code == WAVEX_HAL_INPUT_NONE);
    v.frequency_hz = 433500000U;
    assert(h.display_present(h.context, &v, 7U, false));
    assert(host.has_last_view && host.last_view.frequency_hz == 433500000U);
    assert(!h.storage_read(h.context, "cfg", bytes, sizeof(bytes), &len));
    wavex_hal_stop(&h);
    assert(!host.started);
    assert(!h.display_present(h.context, &v, 7U, false));
    assert(!h.input_read(h.context, &e));

    memset(&h, 0, sizeof(h));
    h.abi_version = WAVEX_HAL_ABI_VERSION;
    h.struct_size = sizeof(h);
    h.context = &m;
    h.start = start;
    h.stop = stop;
    h.display_present = display;
    h.input_read = input;
    h.storage_read = read_store;
    h.storage_write = write_store;
    h.capabilities = WAVEX_HAL_CAP_RADIO_TUNE;
    h.radio_tune = tune;
    h.radio_get_status = status;
    assert(wavex_hal_validate(&h) && wavex_hal_start(&h));
    assert(h.display_present(h.context, &v, 5U, true) && m.displays == 1U);
    assert(h.input_read(h.context, &e) && e.code == WAVEX_HAL_INPUT_UP);
    assert(h.storage_read(h.context, "cfg", bytes, sizeof(bytes), &len));
    assert(len == 2U && memcmp(bytes, "ok", 2U) == 0);
    assert(h.storage_write(h.context, "cfg", "x", 1U));
    assert(h.radio_tune(h.context, 446000000U));
    assert(h.radio_get_status(h.context, &rs));
    assert(rs.available && rs.frequency_hz == 446000000U);
    wavex_hal_stop(&h);
    assert(!m.started);

    /* Older HAL implementations may provide only the required ABI prefix. */
    h.capabilities = 0U;
    h.struct_size = offsetof(wavex_hal_t, radio_tune);
    assert(wavex_hal_validate(&h));
    h.capabilities = WAVEX_HAL_CAP_RADIO_TUNE;
    assert(!wavex_hal_validate(&h));
    h.struct_size = sizeof(h);
    h.radio_get_status = NULL;
    assert(!wavex_hal_validate(&h));
    h.radio_get_status = status;
    h.capabilities = UINT32_C(0x80000000);
    assert(!wavex_hal_validate(&h));
    h.capabilities = WAVEX_HAL_CAP_RADIO_TUNE;
    h.abi_version++;
    assert(!wavex_hal_validate(&h));

    puts("RT-880 HAL tests: OK");
    return 0;
}
