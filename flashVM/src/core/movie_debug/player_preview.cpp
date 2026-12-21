/* Copyright (c) 2026 bhgv
 * [GC:] EN: Request Test Movie ticks and publish copied results in the IDE's display context.
 * RU: Запрашивать такты Test Movie и публиковать копии в контексте отображения IDE.
 */
#include "flashvm/movie_preview.h"
#include "player_preview_state.hpp"
#include "../runtime.hpp"
#include "../../../ports/monotonic_port.h"
#include "flashvm/gc_roots.h"
#include "flashvm/execution.h"
#include "flashvm/userdata.h"
#include <cstring>
#include <new>

namespace
{
using namespace fvm_preview;


/* [GC:] EN: Cancel, wake and join the exact guest. Repeated close is safe.
 * RU: Отменить, разбудить и присоединить поток гостя. Повторный вызов безопасен. */
void stop(State &preview)
{
    if (preview.thread)
    {
        fvm_port_sync_lock(preview.sync);
        preview.cancelled = true;
        fvm_port_sync_signal_all(preview.sync);
        fvm_port_sync_unlock(preview.sync);
        fvm_port_thread_join(preview.thread);
        preview.thread = 0;
    }
}


/* [GC:] EN: Retire the native mailbox held by the editor's AS object.
 * RU: Освободить почтовый ящик, которым владеет объект AS в редакторе. */
void release(void *state)
{
    State *preview = static_cast<State *>(state);
    if (preview)
    {
        stop(*preview);
        if (preview->sync)
        {
            fvm_port_sync_destroy(preview->sync);
        }
        delete preview;
    }
}


/* EN: Set a copied scalar on the rooted local handle in owner.
 * RU: Записать скопированное число в удерживаемый дескриптор в owner. */
FVM_Result number(FVM_Context *owner, FVM_Object *handle, const char *key, double value)
{
    FVM_Value field;
    fvm_value_number(&field, value);
    return fvm_object_set(owner, handle, key, &field);
}


/* [GC:] EN: Poll copied results and request a tick. The latch covers only
 * mailbox fields and never the work of advancing or rendering the guest.
 * RU: Забрать копии результатов и запросить такт. Блокировка защищает только
 * поля почтового ящика. Исполнение и растер гостя выполняются без неё. */
FVM_Result tick(FVM_Context *owner, FVM_Object *handle, unsigned argc, const FVM_Value *,
    FVM_Value *out, void *state)
{
    if (argc)
    {
        fvm_value_boolean(out, false);
        return FVM_OK;
    }
    State &preview = *static_cast<State *>(state);
    fvm_detail::vector<unsigned char> pixels;
    char trace[FVM_PAIRED_TRACE_BYTES];
    size_t trace_size = 0;
    fvm_port_sync_lock(preview.sync);
    const bool running = !preview.cancelled && !preview.failed;
    const unsigned long frame = preview.frame;
    const unsigned width = preview.width;
    const unsigned height = preview.height;
    const double rate = preview.rate;
    const unsigned long trace_revision = preview.trace_revision;
    if (trace_revision != preview.seen_trace)
    {
        trace_size = preview.trace_size;
        std::memcpy(trace, preview.trace, trace_size);
    }
    pixels.swap(preview.pixels);
    if (running && !preview.advance)
    {
        preview.advance = true;
        fvm_port_sync_signal_all(preview.sync);
    }
    fvm_port_sync_unlock(preview.sync);

    FVM_Result result = FVM_OK;
    if (trace_revision != preview.seen_trace)
    {
        result = fvm_paired_movie_text(owner, handle, "output", trace, trace_size);
        if (result == FVM_OK)
        {
            preview.seen_trace = trace_revision;
        }
    }
    if (result == FVM_OK && frame)
    {
        result = number(owner, handle, "frame", frame);
    }
    if (result == FVM_OK && rate)
    {
        result = number(owner, handle, "rate", rate);
    }
    if (result == FVM_OK && !pixels.empty())
    {
        result = fvm_paired_movie_pixels(owner, handle, width, height, pixels);
    }
    fvm_value_boolean(out, running && result == FVM_OK);
    return FVM_OK;
}


/* EN: Queue a copied stage pointer transition. Coalesce only adjacent moves
 * and retain a release if the queue fills before the guest polls it.
 * RU: Поставить в очередь копию события сцены. Объединять соседние движения
 * и сохранять отпускание при переполнении до опроса гостем. */
FVM_Result pointer(FVM_Context *, FVM_Object *, unsigned argc, const FVM_Value *args,
    FVM_Value *out, void *state)
{
    fvm_value_boolean(out, false);
    if (argc != 3 || args[0].type != FVM_VALUE_NUMBER || args[1].type != FVM_VALUE_NUMBER ||
        args[2].type != FVM_VALUE_NUMBER)
    {
        return FVM_OK;
    }
    const double phase = args[0].number;
    if (phase != FVM_MOUSE_EVENT_MOVE && phase != FVM_MOUSE_EVENT_DOWN && phase != FVM_MOUSE_EVENT_UP)
    {
        return FVM_OK;
    }
    State &preview = *static_cast<State *>(state);
    const Pointer event = {static_cast<FVM_MouseEventType>(phase), args[1].number, args[2].number};
    fvm_port_sync_lock(preview.sync);
    bool accepted = !preview.cancelled && !preview.failed;
    if (accepted)
    {
        size_t &count = preview.input_count;
        if (count && phase == FVM_MOUSE_EVENT_MOVE && preview.inputs[count - 1].phase == FVM_MOUSE_EVENT_MOVE)
        {
            preview.inputs[count - 1] = event;
        }
        else if (count < PointerCapacity)
        {
            preview.inputs[count++] = event;
        }
        else if (phase == FVM_MOUSE_EVENT_UP)
        {
            preview.inputs[count - 1] = event;
        }
        else
        {
            accepted = false;
        }
        fvm_port_sync_signal_all(preview.sync);
    }
    fvm_port_sync_unlock(preview.sync);
    fvm_value_boolean(out, accepted);
    return FVM_OK;
}


/* EN: Close this exact preview. A repeated close is harmless.
 * RU: Закрыть данный предпросмотр. Повторный вызов безопасен. */
FVM_Result close(FVM_Context *, FVM_Object *, unsigned argc, const FVM_Value *, FVM_Value *out, void *state)
{
    if (argc)
    {
        return FVM_INVALID_ARGUMENT;
    }
    stop(*static_cast<State *>(state));
    fvm_value_undefined(out);
    return FVM_OK;
}


/* [GC:] EN: Construct one rooted handle from a copied FWS snapshot and adopt
 * the guest on success. Extracted methods retain the exact original handle.
 * RU: Создать удержанный дескриптор из копии FWS и при успехе передать ему
 * гостя. Извлечённые методы сохраняют исходный дескриптор. */
FVM_Result open(FVM_Context *owner, FVM_Object *, unsigned argc, const FVM_Value *args,
    FVM_Value *out, void *)
{
    fvm_value_undefined(out);
    if (argc != 1)
    {
        return FVM_INVALID_ARGUMENT;
    }
    State *preview = new (std::nothrow) State();
    bool ready = false;
    try
    {
        FVM_ExecutionOptions execution;
        execution.struct_size = sizeof(execution);
        ready = preview && fvm_execution_get_options(owner, &execution) == FVM_OK &&
            fvm_paired_preview_bytes(args[0], preview->swf);
        if (ready)
        {
            preview->font.capture(*owner);
            preview->mode = execution.mode;
            preview->sync = fvm_port_sync_create();
            preview->thread = preview->sync ? fvm_port_thread_start(run, preview) : 0;
            ready = preview->thread != 0;
        }
    }
    catch (const std::bad_alloc &)
    {
        ready = false;
    }
    if (!ready)
    {
        release(preview);
        return FVM_OK;
    }
    FVM_GCRootScope *roots;
    FVM_Result result = fvm_gc_roots_begin(owner, &roots);
    if (result != FVM_OK)
    {
        release(preview);
        return result;
    }
    FVM_Value handle;
    fvm_value_undefined(&handle);
    result = fvm_object_create(owner, &handle.object);
    if (result == FVM_OK)
    {
        handle.type = FVM_VALUE_OBJECT;
        result = fvm_gc_roots_add(roots, &handle);
    }
    if (result == FVM_OK)
    {
        result = fvm_object_define_method_rooted(owner, handle.object, "tick", tick, preview, handle.object);
    }
    if (result == FVM_OK)
    {
        result = fvm_object_define_method_rooted(owner, handle.object, "pointer", pointer, preview, handle.object);
    }
    if (result == FVM_OK)
    {
        result = fvm_object_define_method_rooted(owner, handle.object, "close", close, preview, handle.object);
    }
    if (result == FVM_OK)
    {
        result = fvm_userdata_attach(owner, handle.object, preview, release);
    }
    if (result == FVM_OK)
    {
        *out = handle;
    }
    else
    {
        release(preview);
    }
    fvm_gc_roots_end(roots);
    return result;
}


/* [GC:] EN: Dispatch only a native preview operation rooted on the supplied guest handle.
 * RU: Вызвать только штатную операцию предпросмотра или отладки данного дескриптора. */
FVM_Result preview_command(FVM_Context *owner, unsigned argc, const FVM_Value *args,
    unsigned operands, const char *name, FVM_NativeFunction expected, FVM_Value *out,
    bool *debug_guest = NULL)
{
    if (argc != operands + 1 || args[0].type != FVM_VALUE_OBJECT || !args[0].object ||
        args[0].object->owner != owner)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_NativeEntry entry;
    FVM_Object *handle = args[0].object;
    if (fvm_lookup_native_method(handle, name, &entry) != FVM_OK ||
        entry.root != handle || !entry.callback ||
        (entry.callback != expected && entry.callback != fvm_paired_debug_movie_callback(name)))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (debug_guest)
    {
        *debug_guest = entry.callback != expected;
    }
    return entry.callback(owner, handle, operands, args + 1, out, entry.userdata);
}


/* EN: Poll the retained isolated guest from the paired AS3 owner's turn.
 * RU: Опросить сохранённого гостя из такта владельца AS3. */
FVM_Result terminal_tick(FVM_Context *owner, FVM_Object *, unsigned argc, const FVM_Value *args,
    FVM_Value *out, void *)
{
    FVM_Value running;
    bool debug_guest;
    FVM_Result result = preview_command(owner, argc, args, 0, "tick", tick, &running, &debug_guest);
    if (result != FVM_OK)
    {
        return result;
    }
    if (!debug_guest && (running.type != FVM_VALUE_BOOLEAN || !running.boolean))
    {
        fvm_value_undefined(out);
        out->type = FVM_VALUE_NULL;
        return FVM_OK;
    }

    const char *const fields[] = {"rate", "revision", "image", "output", "debugStop",
        "debugLine", "debugText", 0, "debugUnit", "debugPointAck", "debugPointStatus", "debugTasks"};
    const size_t count = debug_guest ? sizeof(fields) / sizeof(*fields) : 4;
    FVM_Value values[sizeof(fields) / sizeof(*fields)];
    for (size_t field = 0; field < count; ++field)
    {
        FVM_Value &value = values[field];
        if (!fields[field])
        {
            value = running;
            continue;
        }
        result = fvm_object_get(owner, args[0].object, fields[field], &value);
        if (result != FVM_OK && result != FVM_NOT_FOUND)
        {
            return result;
        }
        if (result == FVM_NOT_FOUND || value.type == FVM_VALUE_UNDEFINED)
        {
            if (field <= 1 || field == 4 || field == 5 || (field > 7 && field < 11))
            {
                fvm_value_number(&value, 0);
            }
            else
            {
                fvm_value_undefined(&value);
                value.type = FVM_VALUE_NULL;
            }
        }
    }
    return fvm_exec_literal_array(owner, count, values, out);
}


/* EN: Join the retained guest thread through the preview's existing retirement path.
 * RU: Присоединить поток гостя, используя штатное завершение предпросмотра. */
FVM_Result terminal_close(FVM_Context *owner, FVM_Object *, unsigned argc, const FVM_Value *args,
    FVM_Value *out, void *)
{
    return preview_command(owner, argc, args, 0, "close", close, out);
}


/* EN: Forward a guest-local pointer transition using its existing mailbox.
 * RU: Передать событие указателя в координатах гостя через штатный почтовый ящик. */
FVM_Result terminal_pointer(FVM_Context *owner, FVM_Object *, unsigned argc, const FVM_Value *args,
    FVM_Value *out, void *)
{
    return preview_command(owner, argc, args, 3, "pointer", pointer, out);
}


/* EN: Submit a control and the acknowledged stop token to the exact debug guest.
 * RU: Передать команду и подтверждённый номер остановки конкретному гостю отладки. */
FVM_Result terminal_control(FVM_Context *owner, FVM_Object *, unsigned argc, const FVM_Value *args,
    FVM_Value *out, void *)
{
    return preview_command(owner, argc, args, 2, "control", 0, out);
}


/* EN: Queue a source point on the caller's rooted debug guest with unit and line operands.
 * RU: Поставить точку исходника в очередь удерживаемого гостя по номеру модуля и строки. */
FVM_Result terminal_source_point(FVM_Context *owner, FVM_Object *, unsigned argc, const FVM_Value *args,
    FVM_Value *out, void *)
{
    const unsigned operands = argc == 5 ? 4 : 3;
    return preview_command(owner, argc, args, operands, "point", 0, out);
}


/* EN: Fetch one bounded Watch page from the exact retained guest and stop in query.
 * RU: Прочитать ограниченную страницу Watch у указанного гостя на остановке из query. */
FVM_Result terminal_watch_page(FVM_Context *owner, FVM_Object *, unsigned argc, const FVM_Value *args,
    FVM_Value *out, void *)
{
    return preview_command(owner, argc, args, 1, "watchPage", 0, out);
}


/* EN: Select a live debugger task by the ID from the last copied task list.
 * RU: Выбрать живую задачу по ID из последнего снимка списка задач. */
FVM_Result terminal_select_task(FVM_Context *owner, FVM_Object *, unsigned argc, const FVM_Value *args,
    FVM_Value *out, void *)
{
    return preview_command(owner, argc, args, 1, "selectTask", 0, out);
}


/* EN: Request replacement of a scalar belonging to the displayed timeline stop.
 * RU: Запросить замену скаляра, принадлежащего показанной остановке таймлайна. */
FVM_Result terminal_watch_value(FVM_Context *owner, FVM_Object *, unsigned argc, const FVM_Value *args,
    FVM_Value *out, void *)
{
    return preview_command(owner, argc, args, 5, "setWatchValue", 0, out);
}


/* EN: Return the platform's monotonic clock in milliseconds for preview pacing.
 * RU: Вернуть монотонное время платформы в миллисекундах для тактов предпросмотра. */
FVM_Result terminal_clock(FVM_Context *, FVM_Object *, unsigned argc, const FVM_Value *,
    FVM_Value *out, void *)
{
    double now = 0;
    if (argc || !fvm_port_monotonic_ms(&now))
    {
        return FVM_ERROR;
    }
    fvm_value_number(out, now);
    return FVM_OK;
}


}


/* EN/RU: See player_preview.h. / См. player_preview.h. */
extern "C" FVM_Result fvm_paired_preview_install(FVM_Context *context, FVM_Object *input)
{
    FVM_Result result = fvm_object_define_method_rooted(context, input, "openMoviePreview", open, 0, 0);
    if (result == FVM_OK)
    {
        result = fvm_paired_debug_movie_install(context, input);
    }
    FVM_Value terminal;
    if (result == FVM_OK && fvm_get_global(context, "styxTerminal", &terminal) == FVM_OK &&
        terminal.type == FVM_VALUE_OBJECT && terminal.object)
    {
        result = fvm_paired_debug_terminal_install(context, terminal.object);
        if (result == FVM_OK)
        {
            result = fvm_object_define_method_rooted(context, terminal.object, "controlMovieDebug", terminal_control, 0, 0);
        }
        if (result == FVM_OK)
        {
            result = fvm_object_define_method_rooted(context, terminal.object, "setMovieDebugPoint",
                terminal_source_point, 0, 0);
        }
        if (result == FVM_OK)
        {
            result = fvm_object_define_method_rooted(context, terminal.object, "readMovieDebugPage",
                terminal_watch_page, 0, 0);
        }
        if (result == FVM_OK)
        {
            result = fvm_object_define_method_rooted(context, terminal.object, "selectMovieDebugTask",
                terminal_select_task, 0, 0);
        }
        if (result == FVM_OK)
        {
            result = fvm_object_define_method_rooted(context, terminal.object, "editMovieDebugValue",
                terminal_watch_value, 0, 0);
        }
        if (result == FVM_OK)
        {
            result = fvm_object_define_method_rooted(context, terminal.object, "openMoviePreview", open, 0, 0);
        }
        if (result == FVM_OK)
        {
            result = fvm_object_define_method_rooted(context, terminal.object, "tickMoviePreview", terminal_tick, 0, 0);
        }
        if (result == FVM_OK)
        {
            result = fvm_object_define_method_rooted(context, terminal.object, "closeMoviePreview", terminal_close, 0, 0);
        }
        if (result == FVM_OK)
        {
            result = fvm_object_define_method_rooted(context, terminal.object, "pointMoviePreview", terminal_pointer, 0, 0);
        }
        if (result == FVM_OK)
        {
            result = fvm_object_define_method_rooted(context, terminal.object, "moviePreviewClock", terminal_clock, 0, 0);
        }
    }
    return result;
}
