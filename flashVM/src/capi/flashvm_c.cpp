/* FlashVM: C embedding API: flashvm.
 * File: src/capi/flashvm_c.cpp.
 */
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

extern "C"
{


/* Compute and return abi version. */
unsigned long fvm_abi_version(void)
{
    return FVM_ABI_VERSION;
}


/* Initialize config. */
FVM_Result fvm_config_init(FVM_Config *config)
{
    if (!config)
    {
        return FVM_INVALID_ARGUMENT;
    }

    /* Computation / Вычисление и обновление состояния. */
    std::memset(config, 0, sizeof(*config));
    config->struct_size = (unsigned long)sizeof(*config);
    return FVM_OK;
}


/* Create runtime. */
FVM_Result fvm_runtime_create(const FVM_Config *config, FVM_Runtime **out_runtime)
{
    FVM_Runtime *runtime;
    if (!out_runtime)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out_runtime = 0;
    if (!config || config->struct_size != sizeof(FVM_Config))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (config->features != 0)
    {
        return FVM_UNSUPPORTED;
    }
    runtime = new (std::nothrow) FVM_Runtime;
    if (!runtime)
    {
        return FVM_OUT_OF_MEMORY;
    }

    /* Computation / Вычисление и обновление состояния. */
    runtime->config = *config;
    runtime->gc_workers = 0;
    *out_runtime = runtime;
    return FVM_OK;
}


/* Destroy runtime. */
void fvm_runtime_destroy(FVM_Runtime *runtime)
{
    if (runtime)
    {
        fvm_gc_workers_destroy(runtime->gc_workers);
    }
    delete runtime;
}
/* Create context. */


/* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
FVM_Result fvm_context_create(FVM_Runtime *runtime, FVM_Context **out_context)
/* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
{ /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    FVM_Context *context;
    /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
    if (!out_context)
    { /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
        return FVM_INVALID_ARGUMENT;
    }
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    *out_context = 0;
    /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
    if (!runtime)
    { /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
        return FVM_INVALID_ARGUMENT;
    }
    /* [GC:] Сохраняем корректное состояние сборщика при исключениях. */
    try
    /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
    { /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
        context = new (std::nothrow) FVM_Context;
        /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
    }
    /* [GC:] Сохраняем корректное состояние сборщика при исключениях. */
    catch (...)
    /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
    { /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
        return FVM_OUT_OF_MEMORY;
        /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
    }
    /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
    if (!context)
    { /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
        return FVM_OUT_OF_MEMORY;
    }

    /* Computation / Вычисление и обновление состояния. */
    /* [GC:] Работаем с очередью объектов для итеративного обхода графа. */
    context->exception_pending = context->fault_pending = false;
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    std::memset(&context->fault, 0, sizeof(context->fault));
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    fvm_value_undefined(&context->exception_value);

    /* Computation / Вычисление и обновление состояния. */
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    context->broker = 0;
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    context->identity = fvm_sync_next_identity();
    /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
    if (!context->identity)
    /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
    { /* [GC:] Удаляем запись или область корней после завершения работы с ней. */
        delete context;
        /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
        return FVM_ERROR;
        /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
    }

    /* Computation / Вычисление и обновление состояния. */
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    context->debug_line = context->debug_offset = 0;
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    context->transfer_resources = 0;
    context->styxrpc_movies = 0;
    context->local_channels = 0;
    context->release_local_channels = 0;
    context->channel_constructor = 0;
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    context->async_setup = FVM_AsyncWorkerSetup();
    context->async_setup.mode = context->execution_mode.mode;
    context->shader_jobs = 0;
    context->shader_jobs_tail = 0;
    context->shader_jobs_polling = false;
    context->async_tasks = 0;
    context->async_capture = 0;
    context->async_capture_scope = 0;
    context->async_observers = 0;
    context->async_exchanging = false;
    context->async_event_pending = false;
    context->async_publications = 0;
    context->async_task_id = 0;
    context->worker = 0;
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    context->array_builtin_prototype = 0;
    context->object_builtin_prototype = 0;
    context->standard_library = false;
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    context->standard_text_library = false;
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    context->random_state = FVM_RANDOM_INITIAL_STATE;
    context->last_timer_id = 0;
    context->timers_dispatching = false;
    context->net_streams = 0;
    context->video_read_scope = 0;
    context->avm1_camera = 0;
    context->avm1_microphone = 0;
    context->remoting_head = context->remoting_tail = 0;
    context->remoting_count = 0;
    context->xml_sockets = 0;
    context->xml_socket_registrations = 0;
    context->local_connections = 0;
    context->local_connection_ipc = false;
    context->xml_socket_policy = 0;
    context->xml_socket_policy_data = 0;
    context->avm1_connections_dispatching = false;
    context->timer_origin_ms = context->timer_elapsed_ms = 0;
    context->timer_clock_valid = fvm_timer_read(&context->timer_origin_ms);
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    context->runtime = runtime;
    context->filesystems = 0;
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    context->global = 0;
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    std::memset(&context->swf_info, 0, sizeof(context->swf_info));
    context->avm2_pending = 0;
    context->avm2_font_registry = 0;
    context->avm2_domains = 0;
    context->avm2_api_profile = FVM_AVM2_API_AUTO;
    context->avm2_frame_phases = 0;
    context->avm2_service_frame = 0;
    context->avm2_frame_subscriptions = 0;
    context->gc_weak_objects = 0;
    context->avm2_display_sequence = 0;
    context->avm2_calling_movie = 0;
    context->avm2_running = false;
    context->avm2_loading = false;
    context->swf_is_avm2 = false;
    context->swf_loaded = false;
    context->swf_source_size = 0;
    context->swf_root = 0;
    context->debug_watch_sequence = 0;
    context->debug_clip_sequence = 0;
    context->swf_levels = 0;
    context->swf_library_reader = 0;
    context->swf_library_userdata = 0;
    context->swf_stream_reader = 0;
    context->swf_stream_userdata = 0;
    context->swf_stream_bytes = 0;
    context->swf_importing = false;
    context->swf_rate_override = 0;
    context->swf_frame_fraction = 0;
    context->swf_advancing = false;
    context->swf_sound_source = 0;
    context->movieclip_sound_callback = 0;
    context->movieclip_sound_userdata = 0;
    context->movieclip_sound_busy = false;
    context->sound_analysis = 0;
    context->sound_analysis_userdata = 0;
    context->script_sound_callback = 0;
    context->script_sound_progressive = false;
    context->script_sound_userdata = 0;
    context->script_sound_master[0] = context->script_sound_master[1] = context->script_sound_master[4] = 1;
    context->script_sound_master[2] = context->script_sound_master[3] = 0;
    context->script_sound_sequence = 0;
    context->external_sound_bytes = 0;
    context->script_sound_pending = 0;
    context->script_sound_dispatching = false;
    std::memset(&context->keyboard, 0, sizeof(context->keyboard));
    context->keyboard.struct_size = sizeof(context->keyboard);
    context->keyboard_focus = 0; /* [GC:] No selected clip before host input setup. */
    context->keyboard_focus_offstage = false;
    context->keyboard_focus_revision = 0;
    context->keyboard_dispatching = false;
    context->clip_input_dispatching = false;
    context->mouse_dispatching = false;
    context->cursor_visible = true;
    context->avm2_sampler = 0;
    context->avm2_sample_frame = 0;
    context->avm2_sample_identity = 0;
    context->player9_callback = 0;
    context->player9_userdata = 0;
    context->player9_revision = 0;
    context->player9_callback_active = false;
    context->player9_input_gesture = false;
    context->player9_system_paused = false;
    context->player9_text_adf = 0;
    context->player9_text_mode = 0;
    context->player9_text_antialias = 0;
    context->avm2_use_code_page = false;
    context->avm2_trace_active = false;
    context->avm2_trace_level = 0;
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    context->script_depth = 0;
    /* [GC:] A new context has no active script caller identity. */
    context->script_callee = 0;
    context->script_this_cell = 0;
    context->script_this = 0;
    context->script_this_undefined = false;
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    context->string_depth = 0;
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    context->primitive_depth = 0;
    context->resolve_depth = 0;
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    context->avm1_execution_depth = 0;
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    context->avm1_steps = 0;
    /* [GC:] Initialize persistent value roots before any context objects are published. */
    for (unsigned int i = 0; i < FVM_EXEC_GLOBAL_REGISTER_COUNT; ++i)
    {
        fvm_value_undefined(context->avm1_global_registers + i);
    }
    /* [GC:] Работаем с выбранным режимом планирования сборки. */
    /* [GC:] No constructor/method invocation is active in a new context. */
    context->calling_constructor = context->calling_function = context->calling_owner = 0;
    context->calling_this_undefined = false;
    context->calling_super_depth = FVM_CALL_SCOPE_INFER_SUPER_DEPTH;
    context->calling_setter_owner = 0;
    context->calling_setter_name = 0;
    /* [GC:] Start with the default collector scheduling mode. */
    context->gc_mode = 0;
    /* [GC:] Учитываем выделения для планирования следующего прохода сборки. */
    context->gc_allocations = 0;
    /* [GC:] Учитываем флаг активной сборки и предотвращаем повторный вход. */
    context->gc_collecting = false;
    /* [GC:] Preserve historical context-long string ownership unless explicitly opted in. */
    context->gc_strings_traced = false;
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    context->destroying = false;
    /* [GC:] Учитываем фазу освобождения ресурсов сборщиком. */
    context->gc_releasing = false;
    /* [GC:] Обновляем цепочку активных корней; порядок восстановления должен быть LIFO. */
    context->gc_frames = 0;
    /* [GC:] A new context has no suspended or active display-target activation. */
    context->avm1_target_active = false;
    context->avm1_base_clip = context->avm1_target_clip = 0;
    /* [GC:] Описываем или используем состояние сборщика и его активные корни. */
    context->gc_native_depth = 0;
    /* [GC:] New contexts have no armed finalizer preparation. */
    context->pending_finalizer = 0;
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    context->drag_clip = 0;
    context->drag_lock_center = context->drag_constrained = context->drag_updating = false;
    context->drag_bounds.x_min = context->drag_bounds.y_min = 0;
    context->drag_bounds.x_max = context->drag_bounds.y_max = 0;
    context->drag_last_world_x = context->drag_last_world_y = 0;
    context->drag_revision = 0;
    context->pointer_world_x = context->pointer_world_y = 0;
    context->pumping_input = false;
    context->input_queue_epoch = 0;
    context->max_touch_points = 0;
    context->gesture_event_mask = 0;
    context->multitouch_mode = FVM_MULTITOUCH_MODE_GESTURE;
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    context->input_callback = 0;
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    context->input_userdata = 0;
    /* Initialize stage selection before the new context becomes visible to host callbacks. */
    context->audio_busy = false;
    context->redraw_outline_rgb = 0xff0000;
    context->redraw_outline = false;
    context->stage_update_pending = context->stage_update_allowed = false;
    context->stage_quality = FVM_STAGE_QUALITY_HIGH;
    context->stage_scale_mode = FVM_STAGE_SHOW_ALL;
    context->stage_align = 0;
    context->stage_view_width = 0;
    context->stage_view_height = 0;
    context->stage_show_menu = true;
    context->stage_dispatching_resize = false;
    context->stage_quality_best = false;
    context->avm1_stage_focus_rect = true;
    context->avm1_sound_buffer_seconds = FVM_MOVIECLIP_SOUND_BUFFER_DEFAULT;
    context->stage_background_set = false;
    context->stage_background.r = context->stage_background.g = context->stage_background.b =
        context->stage_background.a = 0;
    context->raster_cache = 0;
    context->preview_layers = 0;
    /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
    if (fvm_object_create(context, &context->global) != FVM_OK)
    /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
    { /* [GC:] Удаляем запись или область корней после завершения работы с ней. */
        delete context;
        /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
        return FVM_OUT_OF_MEMORY;
        /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
    }
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    *out_context = context;
    /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
    return FVM_OK;
    /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
}
/* Destroy context. */


/* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
void fvm_context_destroy(FVM_Context *context)
/* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
{ /* [GC:] Reclaim an exported heap before reading mutable state or releasing its roots. */
    if (fvm_function_context_quiesce(context) != FVM_OK)
    {
        return;
    }

    /* [GC:] Учитываем флаг активной сборки и предотвращаем повторный вход. */
    if (!context || context->destroying || context->gc_collecting || context->gc_native_depth ||
        context->clip_input_dispatching || context->keyboard_dispatching || context->mouse_dispatching ||
        context->pumping_input || context->timers_dispatching || context->async_exchanging || context->swf_advancing ||
        context->avm2_running || context->avm2_loading)
    { /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
        return;
    }


    /* Computation / Вычисление и обновление состояния. */
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    fvm_function_context_cleanup(context);
    fvm_shared_objects_close(context);
    fvm_connections::close_local_connections(context);
    fvm_connections::close_xml_sockets(context);
    fvm_linked_sound_clear(context);
    fvm_avm2::clear_shader_jobs(context);
    fvm_avm2::reset_loader(context);
    context->destroying = true;
    fvm_sampler_stop(*context);
    /* [GC:] Cancel its copied result and native wake before tearing down the heap. */
    fvm_gc_background_cancel(context);
    fvm_audio_context_cleanup(context); /* Host userdata remains borrowed through final output stopping. */
    /* [GC:] Release the native drag root before finalization destroys the object graph. */
    context->drag_clip = 0;
    /* [GC:] Drop listener roots before finalization destroys their graph. */
    fvm_timers_cleanup(context);          /* [GC:] Drop pending callback roots before finalization. */
    fvm_async_observers_cleanup(context);
    context->keyboard_listeners.clear();
    context->mouse_listeners.clear();     /* [GC:] Release pointer observers before finalization. */
    context->selection_listeners.clear(); /* [GC:] Drop focus observers before finalization. */
    context->keyboard_focus = 0;          /* [GC:] Release selection before object finalization. */
    /* [GC:] Учитываем флаг активной сборки и предотвращаем повторный вход. */
    context->gc_collecting = true;
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    fvm_mutex_context_cleanup(context);
    /* [GC:] Обходим корни, ссылки или записи кучи в этой фазе сборки. */
    for (size_t i = 0; i < context->objects.size(); ++i)
    { /* [GC:] Вызываем финализатор; он может сделать объект снова достижимым. */
        fvm_meta_finalize(context, context->objects[i]);
    }
    /* [GC:] Обходим корни, ссылки или записи кучи в этой фазе сборки. */
    for (size_t i = 0; i < context->objects.size(); ++i)
    { /* [GC:] Освобождаем ресурс объекта до удаления его записи из кучи. */
        fvm_release_object_resource(context, context->objects[i]);
    }
    fvm_async_tasks_reap(context, true);
    if (context->release_local_channels)
    {
        context->release_local_channels(context->local_channels);
    }
    /* [GC:] Обходим корни, ссылки или записи кучи в этой фазе сборки. */
    for (size_t i = 0; i < context->objects.size(); ++i)
    { /* [GC:] Удаляем запись или область корней после завершения работы с ней. */
        delete context->objects[i];
    }
    /* [GC:] Обходим корни, ссылки или записи кучи в этой фазе сборки. */
    for (size_t i = 0; i < context->strings.size(); ++i)
    { /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
        delete[] context->strings[i].data;
    }

    /* Cleanup / Освобождение ресурсов. */
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    fvm_standard_text_cleanup(context);
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    fvm_capability_context_cleanup(context);
    fvm_filesystem_cleanup(context);
    fvm_raster_cache_release(context->raster_cache);
    /* [GC:] Удаляем запись или область корней после завершения работы с ней. */
    delete context;
    /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
}


/* EN/RU: See flashvm/avm2_api_profile.h. / См. flashvm/avm2_api_profile.h. */
FVM_Result fvm_context_set_avm2_api_profile(FVM_Context *context, FVM_AVM2ApiProfile profile)
{
    if (!context || (profile != FVM_AVM2_API_AUTO && profile != FVM_AVM2_API_FP9 &&
        profile != FVM_AVM2_API_FP10_0 && profile != FVM_AVM2_API_FP10_1))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (context->swf_loaded || context->avm2_domains || context->swf_importing ||
        context->swf_advancing || context->avm2_running || context->avm2_loading ||
        context->destroying || context->gc_collecting || context->gc_releasing ||
        context->gc_native_depth || context->async_tasks)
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
FVM_Result fvm_load_memory(FVM_Context *context, const void *data, size_t length)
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
    FVM_Result result = fvm_swf_decode(data, length, limit, decoded, &info, &plan);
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
    fvm_linked_sound_clear(context);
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
}
