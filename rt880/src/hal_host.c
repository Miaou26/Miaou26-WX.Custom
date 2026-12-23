#include "wavex/hal_host.h"
#include <string.h>
static bool host_start(void *p) { wavex_hal_host_context_t *c=p; if(!c)return false; c->started=true; return true; }
static void host_stop(void *p) { wavex_hal_host_context_t *c=p; if(c)c->started=false; }
static bool host_display(void *p,const wavex_radio_view_t *v,unsigned int b,bool dark)
{
 wavex_hal_host_context_t *c=p;
 if(!c||!c->started||!v||b<1U||b>10U)return false;
 c->last_view=*v; c->last_brightness=b; c->last_dark_theme=dark; c->has_last_view=true; return true;
}
static bool host_input(void *p,wavex_hal_input_event_t *e)
{ if(!p||!((wavex_hal_host_context_t *)p)->started||!e)return false; e->code=WAVEX_HAL_INPUT_NONE; return true; }
static bool host_read(void *p,const char *k,void *b,size_t n,size_t *l)
{ (void)p;(void)k;(void)b;(void)n;(void)l;return false; }
static bool host_write(void *p,const char *k,const void *d,size_t n)
{ (void)p;(void)k;(void)d;(void)n;return false; }
void wavex_hal_host_init(wavex_hal_t *h,wavex_hal_host_context_t *c)
{
 if(!h)return; memset(h,0,sizeof(*h)); if(c)memset(c,0,sizeof(*c));
 h->abi_version=WAVEX_HAL_ABI_VERSION; h->struct_size=sizeof(*h); h->context=c;
 h->start=host_start; h->stop=host_stop; h->display_present=host_display;
 h->input_read=host_input; h->storage_read=host_read; h->storage_write=host_write;
}
