/* Copyright (c) 2026 bhgv
 * EN: Launch detached AVM1 entries using counted graph snapshots.
 * RU: Запуск отделённых функций AVM1 из снимков графов.
 */
#include <stdlib.h>
#include "../standard/async_worker.h"
#include "../standard/async_capture.hpp"
#include "../standard/primitive_state.hpp"
#include "flashvm/crash.h"
#include "flashvm/execution.h"
#include "flashvm/gc.h"
#include "flashvm/table.h"
#include "flashvm/serialization.h"
#include "flashvm/standard.h"
#include "flashvm/async.h"
#include "../core/capability_internal.hpp"
#include "../core/transfer_resource.hpp"
#include "../core/source_debug_view.h"
#include "graph_slot_reader.hpp"

#define FVM_WORKER_NIBBLE_BITS 4 /* Bits represented by one transport letter. */
#define FVM_WORKER_NIBBLE_MASK 15 /* Low-nibble transport mask. */
#define FVM_WORKER_BYTE_LETTERS 2 /* UTF-8 letters per serialized byte. */


/* EN: Deliver a captured failure that escaped this worker invocation. Suppress
 * the generic error used by cooperative stop and leave the worker status intact.
 * RU: Передать снимок ошибки, вышедшей из вызова рабочего потока. Пропустить
 * общую ошибку кооперативной остановки и сохранить код завершения. */
static void report_fault(FVM_Context *context, FVM_Result status, const FVM_AsyncWorkerSetup *setup)
{
    int stopped = 0;
    if (status == FVM_ERROR && fvm_worker_stop_requested(context->worker, &stopped) == FVM_OK && stopped)
    {
        return;
    }
    size_t frames;
    FVM_Result captured, diagnostic;
    if (fvm_crash_info(context, &frames, &captured, &diagnostic) == FVM_OK && frames && captured == status)
    {
        setup->report_fault(context, context->identity, setup->fault_entry);
    }
}


/* EN: Invoke the deserialized worker entry with its rooted arguments. Setup
 * optionally supplies the declaration span and captured state for this worker.
 * RU: Вызвать восстановленную функцию потока с удерживаемыми аргументами.
 * Необязательный setup передаёт позицию объявления и состояние замыкания. */
static FVM_Result invoke_entry(FVM_Context *context, FVM_Object *function, unsigned count,
                               const FVM_Value *args, FVM_Value *output, const FVM_AsyncWorkerSetup *setup)
{
    FVM_AsyncCapture *capture = setup ? setup->capture : 0;
    if (setup)
    {
        function->script_body.origin = setup->entry_origin;
    }
    FVM_Result status = fvm_async_capture_enter(context, function, capture);
    if (status == FVM_OK)
    {
        status = fvm_function_invoke(context, function, 0, count, args, output);
        if (status != FVM_OK && setup && setup->report_fault)
        {
            report_fault(context, status, setup);
        }
        else if (status == FVM_OK && capture)
        {
            status = fvm_async_capture_poll(context);
        }
        fvm_async_capture_leave(context);
    }
    return status;
}


/* [GC:] EN: Restore ordered positional inputs from the rooted graph array.
 * RU: Восстановить позиционные аргументы из удерживаемого массива графа. */
static FVM_Result invoke_arguments(FVM_Context *context, FVM_Object *packet, FVM_Value *output,
                                   const FVM_AsyncWorkerSetup *setup)
{
    FVM_Value length;
    FVM_Result status = fvm_object_get(context, packet, "length", &length);
    if (status != FVM_OK)
    {
        return status;
    }
    if (length.type != FVM_VALUE_NUMBER || !(length.number >= 2 &&
        length.number <= 1 + FVM_WORKER_FUNCTION_INPUTS))
    {
        return FVM_INVALID_ARGUMENT;
    }
    unsigned int count = static_cast<unsigned int>(length.number);
    if (count != length.number)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Value values[1 + FVM_WORKER_FUNCTION_INPUTS];
    for (unsigned int i = 0; i < count; ++i)
    {
        status = fvm_table_get_index(context, packet, i, values + i);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    if (values[0].type != FVM_VALUE_OBJECT || !values[0].object ||
        values[0].object->resource_kind != FVM_RESOURCE_SCRIPT_FUNCTION)
    {
        return FVM_UNSUPPORTED;
    }
    return invoke_entry(context, values[0].object, count - 1, values + 1, output, setup);
}


/* EN/RU: See async_worker.h. / См. async_worker.h. */
extern "C" FVM_Result fvm_async_worker_context(FVM_Context *context, const FVM_AsyncWorkerSetup *setup)
{
    FVM_Result result = fvm_standard_install(context);
    if (result == FVM_OK && setup)
    {
        result = fvm_execution_set_mode(context, setup->mode, 0);
        if (result == FVM_OK)
        {
            result = fvm_context_set_avm2_api_profile(context, setup->api_profile);
        }
    }
    if (result == FVM_OK && setup && setup->movie_version)
    {
        /* EN: Prepare the loaded language profile before restoring the closure.
         * RU: Настроить язык загруженного SWF до восстановления замыкания. */
        result = fvm_primitive_activate_loaded(context);
        if (result == FVM_OK)
        {
            context->swf_info.version = setup->movie_version;
            context->swf_loaded = true;
        }
    }
    if (result == FVM_OK && setup)
    {
        result = fvm_async_install(context);
    }
    if (result == FVM_OK && setup && setup->report_fault)
    {
        /* EN: Diagnostics are best-effort; neither allocation can reject a task.
         * RU: Диагностика необязательна. Нехватка памяти не прерывает запуск. */
        fvm_crash_configure(context, FVM_CRASH_BACKTRACE, 0, 0, 0);
        fvm_debug_install_sources(context, setup->fault_sources);
        fvm_async_worker_fault_reporter(context, setup->report_fault);
    }
    if (result == FVM_OK && setup)
    {
        fvm_async_worker_setup(context, setup);
        if (setup->install)
        {
            result = setup->install(context, setup->state);
        }
    }
    return result;
}


/* Restore the copied closure or argument packet in the worker context.
 * RU: Восстановить замыкание либо пакет аргументов в контексте потока.
 * context/input/output are worker-owned; state borrows immutable native setup. */
static FVM_Result invoke_snapshot(FVM_Context *context, const FVM_Value *input,
                                  FVM_Value *output, void *state)
{
    FVM_Value function;
    const FVM_AsyncWorkerSetup *setup = static_cast<const FVM_AsyncWorkerSetup *>(state);
    FVM_Result result = fvm_async_worker_context(context, setup);
    if (result != FVM_OK)
    {
        return result;
    }
    const size_t size = fvm_value_string_size(input) / FVM_WORKER_BYTE_LETTERS;
    unsigned char *bytes = (unsigned char *)malloc(size);
    if (!bytes)
    {
        return FVM_OUT_OF_MEMORY;
    }
    /* Launch encodes each byte as two letters a..p, a counted UTF-8 string. */
    for (size_t i = 0; i < size; ++i)
    {
        unsigned int high = (unsigned int)(input->string[FVM_WORKER_BYTE_LETTERS * i] - 'a');
        unsigned int low = (unsigned int)(input->string[FVM_WORKER_BYTE_LETTERS * i + 1] - 'a');
        bytes[i] = (unsigned char)((high << FVM_WORKER_NIBBLE_BITS) | low);
    }
    result = fvm_worker_input_read(context, bytes, size, setup ? setup->input_holds : NULL, &function);
    free(bytes);
    if (result != FVM_OK)
    {
        return result;
    }
    if (function.type != FVM_VALUE_OBJECT || !function.object)
    {
        return FVM_UNSUPPORTED;
    }
    if (function.object->resource_kind == FVM_RESOURCE_SCRIPT_FUNCTION)
    {
        result = invoke_entry(context, function.object, 0, 0, output, setup);
    }
    else
    {
        result = fvm_gc_pin(context, function.object);
        if (result == FVM_OK)
        {
            result = invoke_arguments(context, function.object, output, setup);
            fvm_gc_unpin(context, function.object);
        }
    }
    if (result == FVM_OK && setup && setup->discard_result)
    {
        fvm_value_undefined(output);
    }
    return result;
}


/* [GC:] EN/RU: See async_worker.h. / См. async_worker.h. */
extern "C" FVM_Result fvm_worker_run_prepared(FVM_Context *owner, const FVM_Config *config,
    FVM_Object *function, unsigned int count, const FVM_Value *args, FVM_AsyncWorkerSetup *setup,
    FVM_Worker **out)
{
    unsigned char *bytes = 0;
    size_t size = 0;
    size_t i;
    char *encoded = 0;
    FVM_Value value;
    FVM_Value input;
    FVM_Result result;
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = 0;
    if (!owner || !config || config->struct_size != sizeof(FVM_Config) ||
        !function || function->owner != owner || count > FVM_WORKER_FUNCTION_INPUTS || (count && !args))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (function->resource_kind != FVM_RESOURCE_SCRIPT_FUNCTION ||
        function->script_body.callback || fvm_function_transfer_enabled(owner))
    {
        return FVM_UNSUPPORTED;
    }
    fvm_value_undefined(&value);
    value.type = FVM_VALUE_OBJECT;
    value.object = function;
    if (count)
    {
        FVM_Value values[1 + FVM_WORKER_FUNCTION_INPUTS];
        values[0] = value;
        for (unsigned int n = 0; n < count; ++n)
        {
            values[n + 1] = args[n];
        }
        result = fvm_exec_literal_array(owner, count + 1, values, &value);
        if (result != FVM_OK)
        {
            return result;
        }
        result = fvm_gc_pin(owner, value.object);
        if (result != FVM_OK)
        {
            return result;
        }
        /* [GC:] Code arguments may carry compiler-declared stateless helpers. */
        const FVM_GraphSlotReader reader = {NULL, NULL, NULL, setup != NULL, false, NULL};
        if (setup)
        {
            result = fvm_worker_input_write(owner, &value, &bytes, &size, &reader, &setup->input_holds);
        }
        else
        {
            result = fvm_serialize_graph_slots(owner, &value, &bytes, &size, &reader);
        }
        fvm_gc_unpin(owner, value.object);
    }
    else
    {
        result = fvm_value_serialize(owner, &value, &bytes, &size);
    }
    if (result == FVM_OK)
    {
        if (size > ((size_t)-1 - 1) / FVM_WORKER_BYTE_LETTERS)
        {
            result = FVM_OUT_OF_MEMORY;
        }
        else
        {
            encoded = (char *)malloc(FVM_WORKER_BYTE_LETTERS * size + 1);
            if (!encoded)
            {
                result = FVM_OUT_OF_MEMORY;
            }
        }
    }
    if (result == FVM_OK)
    {
        for (i = 0; i < size; ++i)
        {
            encoded[FVM_WORKER_BYTE_LETTERS * i] = (char)('a' + (bytes[i] >> FVM_WORKER_NIBBLE_BITS));
            encoded[FVM_WORKER_BYTE_LETTERS * i + 1] = (char)('a' + (bytes[i] & FVM_WORKER_NIBBLE_MASK));
        }
        encoded[FVM_WORKER_BYTE_LETTERS * size] = 0;
        result = fvm_value_string_bytes(&input, encoded, FVM_WORKER_BYTE_LETTERS * size);
        if (result == FVM_OK)
        {
            if (setup)
            {
                setup->entry_origin = function->script_body.origin;
            }
            result = fvm_worker_run(config, invoke_snapshot, &input, setup, out);
        }
    }
    if (result != FVM_OK && setup)
    {
        fvm_worker_input_free(setup->input_holds);
        setup->input_holds = NULL;
    }
    free(encoded);
    fvm_serialized_free(bytes);
    return result;
}

/* [GC:] EN/RU: See worker.h. / См. worker.h. */
extern "C" FVM_Result fvm_worker_run_function_args(FVM_Context *owner, const FVM_Config *config,
    FVM_Object *function, unsigned int count, const FVM_Value *args, FVM_Worker **out)
{
    return fvm_worker_run_prepared(owner, config, function, count, args, 0, out);
}


/* [GC:] EN/RU: See worker.h. / См. worker.h. */
extern "C" FVM_Result fvm_worker_run_function(FVM_Context *owner, const FVM_Config *config,
    FVM_Object *function, FVM_Worker **out)
{
    return fvm_worker_run_function_args(owner, config, function, 0, 0, out);
}
