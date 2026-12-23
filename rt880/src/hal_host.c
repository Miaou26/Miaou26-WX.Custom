#include "wavex/hal_host.h"

#include <string.h>

static bool host_start(void *opaque)
{
    wavex_hal_host_context_t *context = opaque;
    if (context == 0) return false;
    context->started = true;
    return true;
}
static void host_stop(void *opaque)
{
    wavex_hal_host_context_t *context = opaque;
    if (context != 0) context->started = false;
}
static bool host_display(void *opaque, const wavex_radio_view_t *view,
                         unsigned int brightness, bool dark_theme)
{
    wavex_hal_host_context_t *context = opaque;
    if (context == 0 || !context->started || view == 0 ||
        brightness < 1U || brightness > 10U) return false;
    context->last_view = *view;
    context->last_brightness = brightness;
    context->last_dark_theme = dark_theme;
    context->has_last_view = true;
    return true;
}
static bool host_input(void *opaque, wavex_hal_input_event_t *event)
{
    wavex_hal_host_context_t *context = opaque;
    if (context == 0 || !context->started || event == 0) return false;
    event->code = WAVEX_HAL_INPUT_NONE;
    return true;
}
static bool host_storage_read(void *opaque, const char *key, void *buffer,
                              size_t capacity, size_t *length)
{
    (void)opaque; (void)key; (void)buffer; (void)capacity; (void)length;
    return false;
}
static bool host_storage_write(void *opaque, const char *key,
                               const void *data, size_t length)
{
    (void)opaque; (void)key; (void)data; (void)length;
    return false;
}
void wavex_hal_host_init(wavex_hal_t *hal,
                         wavex_hal_host_context_t *context)
{
    if (hal == 0) return;
    memset(hal, 0, sizeof(*hal));
    if (context != 0) memset(context, 0, sizeof(*context));
    hal->abi_version = WAVEX_HAL_ABI_VERSION;
    hal->struct_size = sizeof(*hal);
    hal->context = context;
    hal->start = host_start;
    hal->stop = host_stop;
    hal->display_present = host_display;
    hal->input_read = host_input;
    hal->storage_read = host_storage_read;
    hal->storage_write = host_storage_write;
}
