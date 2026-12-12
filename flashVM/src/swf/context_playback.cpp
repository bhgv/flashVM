/* Copyright (c) 2026 bhgv
 * EN: Own the loaded movie's root and advance its timeline with elapsed host time.
 * RU: Удерживать корень загруженного фильма и продвигать его шкалу по времени хоста.
 */
#include "../core/runtime.hpp"
#include "../standard/movieclip_constants.h"
#include "decode.hpp"
#include "frame_rate.h"
#include <cfloat>


/* [GC:] EN/RU: See flashvm/swf.h. / См. flashvm/swf.h. */
extern "C" FVM_Result fvm_swf_root(FVM_Context *context, FVM_Object **out)
{
    return fvm_swf_root_ex(context, 0, out);
}


/* [GC:] EN/RU: See flashvm/swf.h. / См. flashvm/swf.h. */
extern "C" FVM_Result fvm_swf_root_ex(FVM_Context *context, unsigned long flags, FVM_Object **out)
{
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = 0;
    if (!context || context->destroying || context->gc_collecting || context->gc_releasing ||
        (flags & ~FVM_SWF_IMPORT_MUTE_ROOT_STREAMS))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (context->swf_bytes.empty())
    {
        return FVM_UNSUPPORTED;
    }
    if (!context->swf_root)
    {
        FVM_Object *root = 0;
        const FVM_Result status = fvm_movieclip_import_loaded(context, flags, &root);
        if (status != FVM_OK)
        {
            return status;
        }
        context->swf_root = root;
        context->avm2_pending = 0;
    }
    *out = context->swf_root;
    return FVM_OK;
}


/* EN/RU: See flashvm/flashvm.h. / См. flashvm/flashvm.h. */
extern "C" FVM_Result fvm_advance(FVM_Context *context, double milliseconds)
{
    if (!context || context->destroying || context->gc_collecting || context->gc_releasing ||
        context->movieclip_sound_busy || context->swf_advancing ||
        context->avm2_running || context->avm2_loading || !(milliseconds >= 0.0 && milliseconds <= DBL_MAX))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (context->swf_bytes.empty())
    {
        return FVM_UNSUPPORTED;
    }
    const unsigned int rate = context->swf_info.frame_rate_fixed8 ? context->swf_info.frame_rate_fixed8 :
        FVM_SWF_FALLBACK_RATE_FIXED8;
    const double period = FVM_SWF_MILLISECONDS_PER_SECOND * FVM_SWF_RATE_SCALE / rate;
    const double frames = context->swf_frame_fraction + milliseconds / period;
    if (frames >= FVM_MOVIECLIP_MAX_TICKS_PER_CALL + 1.0)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const unsigned int ticks = static_cast<unsigned int>(frames);
    if (!ticks)
    {
        context->swf_frame_fraction = frames;
        context->swf_advancing = true;
        const FVM_Result result = fvm_avm1_poll_connections(context, 0);
        context->swf_advancing = false;
        return result;
    }
    FVM_Object *root;
    const FVM_Result loaded = fvm_swf_root(context, &root);
    if (loaded != FVM_OK)
    {
        return loaded;
    }

    /* EN: Consume the batch before script effects. An error never replays ticks.
     * RU: Учесть порцию до действий скрипта. После ошибки такты не повторяются. */
    context->swf_frame_fraction = frames - ticks;
    context->swf_advancing = true;
    const FVM_Result result = fvm_movieclip_advance(context, root, ticks);
    context->swf_advancing = false;
    return result;
}
