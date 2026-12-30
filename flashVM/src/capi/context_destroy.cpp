/* Copyright (c) 2026 bhgv
 * [GC:] EN: Tear down owner-local services, workers and managed objects in order.
 * RU: Последовательно освобождать службы владельца, потоки и управляемые объекты.
 */
#include "../core/sampler_state.hpp"
#include "../standard/async_tasks.hpp" /* Reap detached script workers at teardown. */
#include "../standard/timers.hpp" /* Context-owned timer initialization and teardown. */


#include "../multimedia/audio/channel.hpp" /* Stop registered host outputs before releasing the context. */
#include "../core/runtime.hpp"
#include "../core/native_module_context.hpp"
#include "../avm2/standard_workers.hpp"
#include "../core/cursor_image.hpp"
#include "../core/game_input_registry.hpp"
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
#include "../../ports/compute_acceleration.h"
#include "../core/compute_provider.hpp"
#ifdef RENDER_JOBS
#include "flashvm/render_queue.h"
#endif
#include "../standard/linked_sound_completion.hpp"
#include "../standard/movieclip_legacy_options_constants.h"

extern "C"
{

/* Destroy context. */


/* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
void fvm_context_destroy(FVM_Context *context)
/* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
{
    /* [GC:] Reclaim an exported heap before reading mutable state or releasing its roots. */
    if (fvm_function_context_quiesce(context) != FVM_OK)
    {
        return;
    }

    /* [GC:] Учитываем флаг активной сборки и предотвращаем повторный вход. */
    if (!context || context->destroying || context->gc_collecting || context->gc_native_depth ||
        context->clip_input_dispatching || context->keyboard_dispatching || context->mouse_dispatching ||
        context->pumping_input || context->timers_dispatching || context->async_exchanging || context->swf_advancing ||
        context->avm2_running || context->avm2_loading || context->native_module_busy)
    { /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
        return;
    }


    /* Computation / Вычисление и обновление состояния. */
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    /* EN: Prevent a module operation or nested destruction during all owner cleanup.
     * RU: Запретить операцию модуля и вложенное уничтожение до конца очистки. */
    context->native_module_busy = true;
    fvm_avm2::close_standard_workers(context);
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
    fvm_gc_background_shutdown(context);
    fvm_audio_context_cleanup(context); /* Host userdata remains borrowed through final output stopping. */
    /* [GC:] Release the native drag root before finalization destroys the object graph. */
    context->drag_clip = 0;
    /* [GC:] Drop listener roots before finalization destroys their graph. */
    fvm_timers_cleanup(context);          /* [GC:] Drop pending callback roots before finalization. */
    fvm_async_observers_cleanup(context);
    context->keyboard_listeners.clear();
    context->mouse_listeners.clear();     /* [GC:] Release pointer observers before finalization. */
    context->selection_listeners.clear(); /* [GC:] Drop focus observers before finalization. */
    context->audio_manager = 0;
    context->audio_names = 0;
    context->audio_select = 0;
    context->audio_userdata = 0;
    context->game_input_devices = 0;      /* [GC:] Drop controller identities before heap finalization. */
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
#ifdef RENDER_JOBS
    fvm_render_queue_destroy(context->text_halo_queue);
#endif
    fvm_raster_cache_release(context->text_halo_cache);
    fvm_raster_cache_release(context->text_row_cache);
    fvm_game_input_cleanup(context);
    fvm_cursor_image_cleanup(context);
    fvm_native_module_context_detach(context);
    /* [GC:] Удаляем запись или область корней после завершения работы с ней. */
    delete context;
    /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
}
}
