/* Copyright (c) 2026 bhgv
 * [GC:] EN: Snapshot AVM2 code and lexical state into an isolated native worker.
 * RU: Снять снимок кода и лексического состояния AVM2 для изолированного потока.
 */
#include "worker.hpp"
#include "activation_slots.hpp"
#include "bound_method.hpp"
#include "domain_resource.hpp"
#include "instance.hpp"
#include "loader_scope.hpp"
#include "worker_classes.hpp"
#include "worker_globals.hpp"
#include "with_scope.hpp"
#include "worker_input.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/transfer_resource.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "../standard/movieclip_storage.hpp"
#include "flashvm/execution.h"
#include "flashvm/table.h"
#include <new>

namespace fvm_avm2
{
using namespace fvm_movieclip_storage;

namespace
{


/* EN: Preserve the layout of a captured field independently of its value.
 * RU: Сохранять раскладку захваченного поля независимо от значения. */
struct CapturedField
{
    size_t slot;   /* Verified activation slot, or NO_SLOT for a with receiver. */
    bool isolated; /* The owner-only value remains unavailable in the worker. */
};


/* EN: Owned native state with no pointers into either VM heap.
 * RU: Собственное нативное состояние без указателей на кучи обеих VM. */
struct Program
{
    fvm_detail::vector<unsigned char> bytes;       /* Copy of the domain's ABC. */
    fvm_detail::vector<FVM_AVM2BlockImage> blocks;  /* Boundaries and frame registration. */
    fvm_detail::vector<WorkerScope> scopes;        /* Outer scope stack of the entry. */
    fvm_detail::vector<CapturedField> captures;    /* Activation fields parallel to captured values. */
    WorkerGlobals globals;                        /* Ready packages and their fixed slots. */
    WorkerClasses classes;                        /* Ready classes and their entered fields. */
    WorkerInput input;                            /* Serialized arguments, receiver, captures, globals and statics. */
    size_t visible;                               /* First unavailable script entry. */
    size_t method;                                /* Worker entry point. */
    unsigned int arguments;                       /* Argument count preceding snapshot values. */
    size_t receiver;                              /* Packet slot of a bound instance, or NO_SLOT. */
    size_t globals_offset;                        /* First global slot in the packet. */


    /* EN: Prepare empty owned buffers. RU: Подготовить пустые собственные буферы. */
    Program() : visible(0), method(0), arguments(0), receiver(FVM_AVM2_NO_SLOT), globals_offset(0)
    {
    }


  private:
    Program(const Program &); /* Unique ownership of serialized values. */
    Program &operator=(const Program &);
};


/* EN: Release owned code and values after the worker has joined.
 * RU: Освободить код и значения после join рабочего потока. */
void release_program(void *state)
{
    delete static_cast<Program *>(state);
}


/* [GC:] EN: Append the bound receiver or closure scopes to the rooted arguments.
 * RU: Добавить связанного получателя или области замыкания к удерживаемым аргументам. */
FVM_Result snapshot_scopes(FVM_AVM2Movie &movie, FVM_Object *function, Program &program,
                           fvm_detail::vector<FVM_Value> &values, WorkerSlots &slots, FVM_ExecutionWorkScope &work)
{
    const Method &method = movie.methods[program.method];
    if (method.enclosing == FVM_AVM2_NO_METHOD)
    {
        if (method.klass == FVM_AVM2_NO_CLASS)
        {
            return FVM_OK;
        }
        FVM_Object *receiver = bound_receiver(function);
        if (!receiver)
        {
            return FVM_UNSUPPORTED;
        }
        if (method.static_member)
        {
            return FVM_OK;
        }
        const FVM_Value value = object(receiver);
        const WorkerGraphCapture graph = {movie, 0, 0, 0};
        FVM_Object *fields = 0;
        size_t klass = 0;
        if (!class_method_receiver(movie, program.method, value) ||
            graph.describe(*receiver, fields, klass) != FVM_OK)
        {
            return FVM_UNSUPPORTED;
        }
        if (values.size() == FVM_EXEC_MAX_LITERAL_ENTRIES)
        {
            return FVM_OUT_OF_MEMORY;
        }
        program.receiver = values.size();
        values.push_back(value);
        return FVM_OK;
    }
    for (size_t i = 0; i < method.outer; ++i)
    {
        const FVM_Value scope = function_scope(function, i);
        WorkerScope image = {GlobalScope, 0, 0};
        if (with_scope_value(scope))
        {
            const FVM_Result step = work.step();
            if (step != FVM_OK || values.size() == FVM_EXEC_MAX_LITERAL_ENTRIES)
            {
                return step == FVM_OK ? FVM_OUT_OF_MEMORY : step;
            }
            image.kind = WithScope;
            const CapturedField receiver = {FVM_AVM2_NO_SLOT, false};
            program.captures.push_back(receiver);
            values.push_back(scope_receiver_value(scope));
        }
        else if (activation_scope(movie, scope))
        {
            image.kind = CapturedScope;
            image.index = capture_layout(scope.object);
            for (size_t j = 0; j < i; ++j)
            {
                if (scope.object == function_scope(function, j).object)
                {
                    image.kind = RepeatedScope;
                    image.index = j;
                    break;
                }
            }
            if (image.kind == CapturedScope)
            {
                size_t first, end;
                capture_slots(movie, image.index, first, end);
                for (size_t j = first; j < end; ++j)
                {
                    const FVM_Result step = work.step();
                    if (step != FVM_OK || values.size() == FVM_EXEC_MAX_LITERAL_ENTRIES)
                    {
                        return step == FVM_OK ? FVM_OUT_OF_MEMORY : step;
                    }
                    const FVM_Value *stored = stored_capture(scope.object, j);
                    if (stored)
                    {
                        bool portable = false;
                        if (!isolated_capture(scope.object, j))
                        {
                            const FVM_Result tested = slots.accepts(*stored, portable);
                            if (tested != FVM_OK)
                            {
                                return tested;
                            }
                        }
                        FVM_Value value = *stored;
                        if (!portable)
                        {
                            fvm_value_undefined(&value);
                        }
                        const CapturedField field = {j, !portable};
                        program.captures.push_back(field);
                        values.push_back(value);
                        ++image.fields;
                    }
                }
            }
        }
        else
        {
            const FVM_Result result = describe_worker_scope(movie, scope, work, image);
            if (result != FVM_OK)
            {
                return result;
            }
        }
        program.scopes.push_back(image);
    }
    return FVM_OK;
}


/* EN: Rebuild verified code in the receiving context, with its own native code cache.
 * RU: Воссоздать проверенный код в принимающем контексте с собственным кешем JIT. */
FVM_Result prepare(const Program &program, size_t limit, FVM_AVM2Movie &plan)
{
    fvm_detail::vector<FVM_AVM2BlockSource> sources;
    const unsigned char *bytes = program.bytes.begin();
    for (size_t i = 0; i < program.blocks.size(); ++i)
    {
        const FVM_AVM2BlockImage &image = program.blocks[i];
        FVM_AVM2BlockSource source;
        source.data = bytes;
        source.size = image.size;
        source.frame = image.frame;
        source.lazy = image.lazy;
        const FVM_Result result = fvm_abc_read(bytes, image.size, source.layout);
        if (result != FVM_OK)
        {
            return result;
        }
        sources.push_back(source);
        bytes += image.size;
    }
    const fvm_detail::vector<FVM_AVM2SymbolSource> symbols;
    plan.enabled = true;
    return fvm_avm2_prepare(plan, sources, symbols, limit);
}


/* [GC:] EN: Restore captures and invoke the same verified method as normal bytecode.
 * RU: Восстановить захваты и вызвать тот же проверенный метод, что и из байткода. */
FVM_Result invoke(FVM_AVM2Movie &movie, FVM_Object *root, const Program &program, FVM_Object *packet,
                  size_t limit, FVM_ExecutionWorkScope &work, FVM_Value &out)
{
    const Method &method = movie.methods[program.method];
    Script script(movie.owner, movie, method.entry, root, work);
    fvm_detail::vector<FVM_Value> outer;
    FVM_ValueVectorRootScope retained(movie.owner, outer);
    outer.reserve(program.scopes.size());
    size_t captured = 0;
    for (size_t i = 0; i < program.scopes.size(); ++i)
    {
        const WorkerScope &image = program.scopes[i];
        if (image.kind == RepeatedScope)
        {
            outer.push_back(outer[image.index]);
        }
        else if (image.kind == WithScope)
        {
            FVM_Value receiver, value;
            FVM_Result result = fvm_table_get_index(movie.owner, packet, program.arguments + captured++, &receiver);
            if (result == FVM_OK)
            {
                result = retain_with_scope(movie.owner, receiver, value);
            }
            if (result != FVM_OK)
            {
                return result;
            }
            outer.push_back(value);
        }
        else if (image.kind == CapturedScope)
        {
            FVM_Object *scope = 0;
            FVM_Result result = create_activation_scope(movie, image.index, scope);
            if (result != FVM_OK)
            {
                return result;
            }
            outer.push_back(object(scope));
            for (size_t j = 0; j < image.fields; ++j, ++captured)
            {
                FVM_Value value;
                result = fvm_table_get_index(movie.owner, packet, program.arguments + captured, &value);
                if (result != FVM_OK)
                {
                    return result;
                }
                const CapturedField &field = program.captures[captured];
                store_capture(scope, field.slot, value, field.isolated);
            }
        }
        else
        {
            FVM_Value value;
            const FVM_Result result = restore_worker_scope(script, image, value);
            if (result != FVM_OK)
            {
                return result;
            }
            outer.push_back(value);
        }
    }
    fvm_detail::vector<FVM_Value> args(program.arguments);
    FVM_ValueVectorRootScope arguments_root(movie.owner, args);
    for (unsigned int i = 0; i < program.arguments; ++i)
    {
        const FVM_Result result = fvm_table_get_index(movie.owner, packet, i, &args[i]);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    const bool direct_class = method.enclosing == FVM_AVM2_NO_METHOD && method.klass != FVM_AVM2_NO_CLASS;
    const fvm_detail::vector<FVM_Value> &scope = direct_class ? movie.classes[method.klass].scope : outer;
    FVM_Value receiver = script.global();
    if (program.receiver != FVM_AVM2_NO_SLOT)
    {
        const FVM_Result result = fvm_table_get_index(movie.owner, packet, program.receiver, &receiver);
        if (result != FVM_OK || !class_method_receiver(movie, program.method, receiver))
        {
            return result == FVM_OK ? FVM_INVALID_ARGUMENT : result;
        }
    }
    else if (direct_class)
    {
        receiver = scope.back();
    }
    return fvm_native_result(movie.owner, Activation::invoke(script, program.method, receiver,
        program.arguments, args.empty() ? 0 : args.begin(), limit, 0, out, scope.empty() ? 0 : scope.begin()), &out);
}


/* [GC:] EN: Bind a new native root to the detached worker domain.
 * RU: Привязать новый нативный корень к изолированному домену потока. */
FVM_Result bind_root(FVM_Context *context, FVM_Object *root, FVM_AVM2Movie &plan, FVM_Object *&domain)
{
    FVM_Object *data = 0;
    FVM_Object *library = 0;
    FVM_Result result = state(root, data);
    if (result == FVM_OK)
    {
        result = fvm_object_create(context, &library);
    }
    if (result == FVM_OK)
    {
        library->properties["root"] = object(root);
        data->properties["library"] = object(library);
        result = fvm_avm2_make_domain(context, plan, &domain);
    }
    if (result == FVM_OK)
    {
        fvm_avm2_bind_domain(data, library, domain);
    }
    return result;
}


/* [GC:] EN: Set up host services, re-link ABC and invoke worker code in its own heap.
 * RU: Настроить службы хоста, связать ABC и вызвать код в отдельной куче потока. */
extern "C" FVM_Result worker_entry(FVM_Context *context, const FVM_Value *, FVM_Value *out, void *state)
{
    const FVM_AsyncWorkerSetup *setup = static_cast<const FVM_AsyncWorkerSetup *>(state);
    const Program &program = *static_cast<const Program *>(setup->program);
    try
    {
        FVM_Result result = fvm_async_worker_context(context, setup);
        const unsigned long configured = context->runtime->config.memory_limit_bytes;
        const size_t limit = configured ? configured : FVM_SWF_DEFAULT_LIMIT;
        FVM_AVM2Movie plan;
        if (result == FVM_OK)
        {
            result = prepare(program, limit, plan);
        }
        FVM_Object *root = 0;
        if (result == FVM_OK)
        {
            result = fvm_movieclip_create(context, "", 1, &root);
        }
        FVM_ObjectRootScope retained(context, root);
        FVM_Object *domain = 0;
        if (result == FVM_OK)
        {
            result = bind_root(context, root, plan, domain);
        }
        if (result != FVM_OK)
        {
            return result;
        }
        FVM_AVM2Movie &movie = *fvm_avm2_domain_plan(domain);
        movie.visible = program.visible;
        FVM_ExecutionWorkScope work(context);
        const size_t code_size = fvm_avm2_domain_bytes(movie);
        if (code_size > limit)
        {
            return FVM_OUT_OF_MEMORY;
        }
        const size_t available = limit - code_size;
        result = program.classes.allocate(movie, available);
        FVM_Value packet;
        if (result == FVM_OK)
        {
            result = program.input.read(movie, packet);
        }
        if (result != FVM_OK)
        {
            return result;
        }
        FVM_ObjectRootScope packet_root(context, packet.object);
        result = program.globals.restore(movie, root, packet.object, program.globals_offset, available, work);
        if (result == FVM_OK)
        {
            result = program.classes.restore(movie, root, packet.object, available, work);
        }
        if (result == FVM_OK)
        {
            context->avm2_running = true;
            result = invoke(movie, root, program, packet.object, available, work, *out);
            context->avm2_running = false;
        }
        if (result == FVM_OK && out->type == FVM_VALUE_OBJECT)
        {
            /* A session lease can travel back only through the inherited route. */
            const bool inherited = context->async_setup.record_codec == setup->record_codec;
            result = fvm_worker_value_write(context, out, setup->object_result, inherited, &movie);
            fvm_value_undefined(out);
        }
        return result;
    }
    catch (const std::bad_alloc &)
    {
        context->avm2_running = false;
        return FVM_OUT_OF_MEMORY;
    }
    catch (...)
    {
        context->avm2_running = false;
        return FVM_ERROR;
    }
}
}


/* EN/RU: See worker.hpp. / См. worker.hpp. */
FVM_Result run_worker(FVM_Context *owner, const FVM_Config *config, FVM_Object *function,
                      unsigned int count, const FVM_Value *args, FVM_AsyncWorkerSetup *setup,
                      FVM_Worker **out)
{
    if (function_index(function) == FVM_AVM2_NO_METHOD)
    {
        return FVM_UNSUPPORTED;
    }
    FVM_Object *domain = function_domain(function);
    if (function->owner != owner || !loader_scope_active(domain))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_AVM2Movie &movie = *fvm_avm2_domain_plan(domain);
    if (movie.external_bases)
    {
        return FVM_UNSUPPORTED;
    }
    Program *program = new (std::nothrow) Program;
    if (!program)
    {
        return FVM_OUT_OF_MEMORY;
    }
    setup->program = program;
    setup->release_program = release_program;
    program->visible = movie.visible;
    program->method = function_index(function);
    program->arguments = count;
    try
    {
        fvm_detail::vector<FVM_Value> values;
        FVM_ValueVectorRootScope retained(owner, values);
        values.reserve(count);
        for (unsigned int i = 0; i < count; ++i)
        {
            values.push_back(args[i]);
        }
        FVM_ExecutionWorkScope work(owner);
        WorkerSlots slots(movie, work);
        FVM_Result result = snapshot_scopes(movie, function, *program, values, slots, work);
        if (result == FVM_OK)
        {
            program->globals_offset = values.size();
            result = program->globals.capture(movie, values, slots, work);
        }
        if (result == FVM_OK)
        {
            result = program->classes.capture(movie, values, slots, work);
        }
        if (result == FVM_OK)
        {
            result = program->input.write(movie, values, work);
        }
        if (result != FVM_OK)
        {
            return result;
        }
        program->bytes = movie.abc_bytes;
        program->blocks = movie.abc_blocks;
        FVM_Value unused;
        fvm_value_undefined(&unused);
        return fvm_worker_run(config, worker_entry, &unused, setup, out);
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}
}
