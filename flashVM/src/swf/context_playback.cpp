/* Copyright (c) 2026 bhgv
 * EN: Expose SWF import and advance the context-owned movie with elapsed host time.
 * RU: Предоставлять импорт SWF и продвигать фильм контекста по времени хоста.
 */
#include "../avm2/fre_status.hpp"
#include "air_profile.hpp"
#include "../core/runtime.hpp"
#include "../standard/movieclip_constants.h"
#include "decode.hpp"
#include "frame_rate.h"
#include "import_assets.hpp"
#include "flashvm/movieclip.h"
#include "flashvm/stage.h"
#include <cfloat>


/* EN/RU: See decode.hpp. / См. decode.hpp. */
FVM_Result fvm_movieclip_import_loaded(FVM_Context *c, unsigned long flags, FVM_Object **out)
{
    return fvm_swf::import_from(c, 0, c->swf_source_size, c->swf_is_avm2 ? "root1" : "_root", flags, 0, out);
}


/* EN/RU: See flashvm/movieclip.h. / См. flashvm/movieclip.h. */
extern "C" FVM_Result fvm_movieclip_load_swf_ex(
    FVM_Context *c, const void *input, size_t size, const char *name, unsigned long flags, FVM_Object **out)
{
    if (!input)
    {
        if (out)
        {
            *out = 0;
        }
        return FVM_INVALID_ARGUMENT;
    }
    return fvm_swf::import_from(c, input, size, name, flags, 0, out);
}


/* EN/RU: See flashvm/movieclip.h. / См. flashvm/movieclip.h. */
extern "C" FVM_Result
fvm_movieclip_load_swf(FVM_Context *c, const void *input, size_t size, const char *name, FVM_Object **out)
{
    return fvm_movieclip_load_swf_ex(c, input, size, name, 0, out);
}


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
        (flags && flags != FVM_SWF_IMPORT_MUTE_ROOT_STREAMS && flags != FVM_SWF_IMPORT_RETAIN_ROOT_STREAMS))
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


/* EN/RU: See flashvm/stage.h. / См. flashvm/stage.h. */
extern "C" FVM_Result fvm_stage_get_frame_rate(FVM_Context *context, double *out)
{
    if (!context || !out || context->destroying || context->gc_collecting || context->gc_releasing)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (context->swf_bytes.empty())
    {
        return FVM_NOT_FOUND;
    }
    const unsigned int authored = context->swf_info.frame_rate_fixed8 ? context->swf_info.frame_rate_fixed8 :
        FVM_SWF_FALLBACK_RATE_FIXED8;
    *out = context->swf_rate_override ? context->swf_rate_override : authored / FVM_SWF_RATE_SCALE;
    return FVM_OK;
}


/* [GC:] EN: Only successful, unpaused AIR playback may deliver guest
 * messages. Keep the existing reentry guard through the last listener.
 * RU: Доставлять уведомления только после успешного продвижения AIR без
 * паузы. Удерживать защиту от повторного входа до последнего слушателя. */
static FVM_Result finish_advance(FVM_Context *context, FVM_Result result)
{
    if (result == FVM_OK && context->fre_extensions && context->swf_root &&
        !context->player9_system_paused && fvm_air::retained(context->swf_info.version))
    {
        result = fvm_fre_air_pump(context);
    }
    context->swf_advancing = false;
    return result;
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
    if (context->player9_system_paused)
    {
        context->swf_advancing = true;
        return finish_advance(context, fvm_avm1_poll_connections(context, 0));
    }
    double rate = 0;
    const FVM_Result clock = fvm_stage_get_frame_rate(context, &rate);
    if (clock != FVM_OK)
    {
        return clock;
    }
    const double period = FVM_SWF_MILLISECONDS_PER_SECOND / rate;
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
        return finish_advance(context, fvm_avm1_poll_connections(context, 0));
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
    return finish_advance(context, fvm_movieclip_advance(context, root, ticks));
}
