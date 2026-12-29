/* Copyright (c) 2026 bhgv
 * EN: Canonical movie replacement and pre-load native API profile selection.
 * RU: Замена канонического фильма и выбор профиля нативных имён до загрузки.
 */
#include "../swf/air_profile.hpp"
#include "../core/sampler_state.hpp"
#include "../standard/async_tasks.hpp" /* Reap detached script workers at teardown. */
#include "../standard/timers.hpp" /* Context-owned timer initialization and teardown. */


#include "../multimedia/audio/channel.hpp" /* Stop registered host outputs before releasing the context. */
#include "../core/runtime.hpp"
#include "../core/source_origin.hpp"
#include "../gc/background/workers.hpp"
#include "../core/filesystem_internal.h"
#include "../core/call_scope_constants.h"
#include "../core/random_constants.h"
#include "../core/timer.hpp"
#include "../core/capability_internal.hpp"
#include "../core/object_root_scope.hpp"
#include "../avm2/loader.hpp"
#include "../avm2/standard_workers.hpp"
#include "../avm2/stage3d_objects.hpp"
#include "../avm2/shader_job_async.hpp"
#include "../swf/decode.hpp"
#include "../avm2/domain_resource.hpp"
#include "../standard/primitive_state.hpp"
#include <new>
#include <cstring>
#include "flashvm/metamethod.h"
#include "../standard/shared/shared_object.hpp"
#include "../standard/connection/connections.hpp"
#include "../render/movie_raster_cache.hpp"
#include "../standard/linked_sound_completion.hpp"
#include "../standard/movieclip_legacy_options_constants.h"

/* EN: Freeze host policy before the first movie, worker or script callback.
 * RU: Фиксировать политику до первого фильма, worker или вызова скрипта. */
static bool can_select_profile(const FVM_Context *context)
{
    return context && !context->swf_loaded && !context->avm2_domains && !context->swf_importing &&
        !context->swf_advancing && !context->avm2_running && !context->avm2_loading &&
        !context->destroying && !context->gc_collecting && !context->gc_releasing &&
        !context->gc_native_depth && !context->async_tasks;
}


extern "C"
{


/* EN/RU: See flashvm/avm2_api_profile.h. / См. flashvm/avm2_api_profile.h. */
FVM_Result fvm_context_set_avm2_local_sandbox(FVM_Context *context, FVM_AVM2LocalSandbox mode)
{
    if (!can_select_profile(context) || (mode != FVM_AVM2_LOCAL_AUTO && mode != FVM_AVM2_LOCAL_FILE &&
        mode != FVM_AVM2_LOCAL_NETWORK && mode != FVM_AVM2_LOCAL_TRUSTED))
    {
        return FVM_INVALID_ARGUMENT;
    }
    context->avm2_local_sandbox = mode;
    return FVM_OK;
}


/* EN/RU: See flashvm/avm2_api_profile.h. / См. flashvm/avm2_api_profile.h. */
FVM_Result fvm_context_set_avm2_api_profile(FVM_Context *context, FVM_AVM2ApiProfile profile)
{
    if (!can_select_profile(context) || (profile != FVM_AVM2_API_AUTO && profile != FVM_AVM2_API_FP9 &&
        profile != FVM_AVM2_API_FP10_0 && profile != FVM_AVM2_API_FP10_1 &&
        profile != FVM_AVM2_API_FP10_2 && profile != FVM_AVM2_API_FP10_3 &&
        profile != FVM_AVM2_API_FP11_0 && profile != FVM_AVM2_API_FP11_1 &&
        profile != FVM_AVM2_API_FP11_2 && profile != FVM_AVM2_API_FP11_3 &&
        profile != FVM_AVM2_API_FP11_4 && profile != FVM_AVM2_API_FP11_5 &&
        profile != FVM_AVM2_API_FP11_6 && profile != FVM_AVM2_API_FP11_7 &&
        profile != FVM_AVM2_API_FP11_8 && profile != FVM_AVM2_API_FP11_9 &&
        profile != FVM_AVM2_API_FP12 && profile != FVM_AVM2_API_FP13 &&
        profile != FVM_AVM2_API_FP14 && profile != FVM_AVM2_API_FP15 &&
        profile != FVM_AVM2_API_FP16 && profile != FVM_AVM2_API_FP17 &&
        profile != FVM_AVM2_API_FP18 && profile != FVM_AVM2_API_FP19 &&
        profile != FVM_AVM2_API_FP20 && profile != FVM_AVM2_API_FP21 &&
        profile != FVM_AVM2_API_FP22 && profile != FVM_AVM2_API_FP23 &&
        profile != FVM_AVM2_API_FP24 && profile != FVM_AVM2_API_FP25 &&
        profile != FVM_AVM2_API_FP26 && profile != FVM_AVM2_API_FP27 &&
        profile != FVM_AVM2_API_FP28 && profile != FVM_AVM2_API_FP29 &&
        profile != FVM_AVM2_API_FP30 && profile != FVM_AVM2_API_FP31 &&
        profile != FVM_AVM2_API_FP32))
    {
        return FVM_INVALID_ARGUMENT;
    }
    context->avm2_api_profile = profile;
    return FVM_OK;
}


/* EN/RU: See flashvm/avm2_api_profile.h. / См. flashvm/avm2_api_profile.h. */
FVM_Result fvm_context_get_avm2_api_profile(const FVM_Context *context, FVM_AVM2ApiProfile *out)
{
    if (!context || !out || context->destroying)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = context->avm2_api_profile;
    return FVM_OK;
}


/* EN: Replace context's canonical SWF from length borrowed bytes on success.
 * RU: При успехе заменить SWF контекста из length заимствованных байтов. */
static FVM_Result load_root(FVM_Context *context, const void *data, size_t length, unsigned int air_version)
{
    if (!context || (!data && length) || context->movieclip_sound_busy || context->swf_advancing || context->swf_importing ||
        context->destroying || context->gc_collecting || context->gc_releasing ||
        context->avm2_running || context->avm2_loading)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_SWFInfo info;
    info.struct_size = sizeof(info);

    /* Initialization / Инициализация локального состояния. */
    fvm_detail::vector<unsigned char> decoded;
    unsigned long configured = context->runtime->config.memory_limit_bytes;
    size_t limit = configured ? (size_t)configured : (size_t)FVM_SWF_DEFAULT_LIMIT;
    FVM_AVM2Movie plan;
    plan.api_profile = context->avm2_api_profile;
    FVM_Result result = fvm_swf_decode(data, length, limit, decoded, &info, &plan, 0, air_version);
    if (result != FVM_OK)
    {
        return result;
    }

    FVM_Object *domain = 0;
    result = fvm_avm2_make_domain(context, plan, &domain);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope retained(context, domain);
    result = fvm_primitive_activate_loaded(context);
    if (result != FVM_OK)
    {
        if (domain)
        {
            fvm_release_object_resource(context, domain);
        }
        return result;
    }
    if (context->swf_loaded)
    {
        fvm_avm2::reset_standard_workers(context);
    }
    fvm_linked_sound_clear(context);
    fvm_stage_video_reset(context);
    fvm_avm2::retire_stage3d(context);
    context->avm2_pending = domain;
    context->avm2_display_sequence = 0;
    context->swf_is_avm2 = domain != 0;
    fvm_avm2::clear_shader_jobs(context);
    fvm_avm2::reset_loader(context);
    context->swf_bytes.swap(decoded);
    fvm_debug_movie_replaced(context);
    context->swf_info = info;
    context->swf_loaded = true;
    context->swf_source_size = length;
    if (context->keyboard_focus_offstage)
    {
        context->keyboard_focus = 0; /* [GC:] Retire the old Stage's unpublished selection. */
        context->keyboard_focus_offstage = false;
        ++context->keyboard_focus_revision;
    }
    context->swf_root = 0;
    context->swf_levels = 0;
    context->swf_rate_override = 0;
    context->swf_frame_fraction = 0;
    context->player9_system_paused = false;
    return FVM_OK;
}


/* [GC:] EN: Player only. RU: Только Player. */
FVM_Result fvm_load_memory(FVM_Context *context, const void *data, size_t length)
{
    return load_root(context, data, length, 0);
}


/* [GC:] EN/RU: See flashvm/air.h / См. flashvm/air.h. */
FVM_Result fvm_air_load_memory(FVM_Context *context, FVM_AIRProfile profile, const void *data, size_t length)
{
    const unsigned int version = fvm_air::header(profile);
    return version ? load_root(context, data, length, version) : FVM_INVALID_ARGUMENT;
}
}
