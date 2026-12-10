/* Copyright (c) 2026 bhgv
 * [GC:] EN: Snapshot AVM2 code and lexical state into an isolated native worker.
 * RU: Снять снимок кода и лексического состояния AVM2 для изолированного потока.
 */
#include "worker.hpp"
#include "activation_slots.hpp"
#include "bound_method.hpp"
#include "domain_resource.hpp"
#include "loader_scope.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/transfer_resource.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "../standard/movieclip_storage.hpp"
#include "flashvm/execution.h"
#include "flashvm/table.h"
#include <cstdlib>
#include <new>

namespace fvm_avm2
{
using namespace fvm_movieclip_storage;

namespace
{
enum ScopeKind
{
    GlobalScope,     /* Existing script entry in the copied plan. */
    CapturedScope,   /* Activation with a set of initialized fields. */
    RepeatedScope    /* An earlier scope in this closure. */
};

enum SlotFlag
{
    Initialized = 1, /* Source had written the fixed slot. */
    Unshared = 2     /* Owner-only reference. Reading it in the worker is an error. */
};

struct ScopeImage
{
    ScopeKind kind; /* How to restore the value in the outer scope stack. */
    size_t index;   /* Script, method or previous scope index. */
    size_t fields;  /* Number of stored activation fields in this scope. */
};


/* EN: Owned native state with no pointers into either VM heap.
 * RU: Собственное нативное состояние без указателей на кучи обеих VM. */
struct Program
{
    fvm_detail::vector<unsigned char> bytes;       /* Copy of the domain's ABC. */
    fvm_detail::vector<FVM_AVM2BlockImage> blocks;  /* Boundaries and frame registration. */
    fvm_detail::vector<ScopeImage> scopes;         /* Outer scope stack of the entry. */
    fvm_detail::vector<size_t> captures;           /* Domain field indices parallel to captured values. */
    fvm_detail::vector<size_t> globals;            /* Script entries initialized in the owner. */
    fvm_detail::vector<unsigned char> flags;       /* Global slot flags in argument-packet order. */
    unsigned char *values;                        /* Serialized arguments, captures and globals. */
    size_t size;                                  /* Bytes of values. */
    size_t visible;                               /* First unavailable script entry. */
    size_t method;                                /* Worker entry point. */
    unsigned int arguments;                       /* Argument count preceding snapshot values. */


    /* EN: Prepare empty owned buffers. RU: Подготовить пустые собственные буферы. */
    Program() : values(0), size(0), visible(0), method(0), arguments(0)
    {
    }


    /* EN: Release the serialized values. RU: Освободить сериализованные значения. */
    ~Program()
    {
        std::free(values);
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


/* EN: Resolve a captured global receiver without running any initializers.
 * RU: Разрешить захваченный глобальный объект без запуска инициализаторов. */
FVM_Result global_index(const FVM_AVM2Movie &movie, FVM_Object *object, FVM_ExecutionWorkScope &work, size_t &out)
{
    for (size_t i = 0; i < movie.visible; ++i)
    {
        const FVM_Result step = work.step();
        if (step != FVM_OK)
        {
            return step;
        }
        const ScriptState &state = movie.entries[i].state;
        if ((state.ready || state.initializing) && state.values[0].object == object)
        {
            out = i;
            return FVM_OK;
        }
    }
    return FVM_UNSUPPORTED;
}


/* [GC:] EN: Copy the closure's scope chain and gather entered activation slots.
 * RU: Скопировать цепочку областей замыкания и собрать записанные слоты активаций. */
FVM_Result snapshot_scopes(FVM_AVM2Movie &movie, FVM_Object *function, Program &program,
                           fvm_detail::vector<FVM_Value> &values, FVM_ExecutionWorkScope &work)
{
    const Method &method = movie.methods[program.method];
    if (method.enclosing == FVM_AVM2_NO_METHOD)
    {
        return method.klass == FVM_AVM2_NO_CLASS ? FVM_OK : FVM_UNSUPPORTED;
    }
    for (size_t i = 0; i < method.outer; ++i)
    {
        const FVM_Value scope = function_scope(function, i);
        ScopeImage image = {GlobalScope, 0, 0};
        if (activation_scope(movie, scope))
        {
            image.kind = CapturedScope;
            image.index = capture_method(scope.object);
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
                const Method &defining = movie.methods[image.index];
                for (size_t j = defining.activation; j < defining.activation + defining.activation_count; ++j)
                {
                    const FVM_Result step = work.step();
                    if (step != FVM_OK || values.size() == FVM_EXEC_MAX_LITERAL_ENTRIES)
                    {
                        return step == FVM_OK ? FVM_OUT_OF_MEMORY : step;
                    }
                    const FVM_Value *stored = stored_capture(scope.object, j);
                    if (stored)
                    {
                        program.captures.push_back(j);
                        values.push_back(*stored);
                        ++image.fields;
                    }
                }
            }
        }
        else
        {
            const FVM_Result result = global_index(movie, scope.object, work, image.index);
            if (result != FVM_OK)
            {
                return result;
            }
        }
        program.scopes.push_back(image);
    }
    return FVM_OK;
}


/* [GC:] EN: Snapshot scalar package state as it is at launch, including a running initializer.
 * RU: Скопировать скалярное состояние пакетов в момент запуска, включая активный инициализатор. */
FVM_Result snapshot_globals(FVM_AVM2Movie &movie, Program &program, fvm_detail::vector<FVM_Value> &values,
                            FVM_ExecutionWorkScope &work)
{
    for (size_t i = 0; i < movie.visible; ++i)
    {
        const FVM_Result step = work.step();
        if (step != FVM_OK)
        {
            return step;
        }
        const Entry &entry = movie.entries[i];
        if (!entry.state.ready && !entry.state.initializing)
        {
            continue;
        }
        if (entry.slot_count > FVM_EXEC_MAX_LITERAL_ENTRIES - values.size())
        {
            return FVM_OUT_OF_MEMORY;
        }
        program.globals.push_back(i);
        for (size_t slot = 0; slot < entry.slot_count; ++slot)
        {
            unsigned char flags = movie.slots[entry.slots + slot].initialized ? Initialized : 0;
            FVM_Value value = entry.state.values[slot + 1];
            if (value.type == FVM_VALUE_OBJECT || value.metatable ||
                (!entry.state.isolated.empty() && entry.state.isolated[slot]))
            {
                flags |= Unshared;
                fvm_value_undefined(&value);
            }
            program.flags.push_back(flags);
            values.push_back(value);
        }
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


/* [GC:] EN: Restore ready globals without replaying the owner's script initializers.
 * RU: Восстановить готовые глобалы без повтора инициализаторов владельца. */
FVM_Result restore_globals(FVM_AVM2Movie &movie, FVM_Object *root, const Program &program, FVM_Object *packet,
                           size_t limit, FVM_ExecutionWorkScope &work)
{
    size_t cursor = program.arguments + program.captures.size();
    size_t flag = 0;
    for (size_t i = 0; i < program.globals.size(); ++i)
    {
        const size_t index = program.globals[i];
        Script script(movie.owner, movie, index, root, work);
        const FVM_Result ready = script.prepare_global(limit);
        if (ready != FVM_OK)
        {
            return ready;
        }
        Entry &entry = movie.entries[index];
        if (entry.slot_count > limit - movie.state_bytes)
        {
            return FVM_OUT_OF_MEMORY;
        }
        movie.state_bytes += entry.slot_count;
        entry.state.isolated.resize(entry.slot_count);
        for (size_t slot = 0; slot < entry.slot_count; ++slot)
        {
            const unsigned char flags = program.flags[flag++];
            FVM_Result result = fvm_table_get_index(movie.owner, packet, cursor++, &entry.state.values[slot + 1]);
            if (result != FVM_OK)
            {
                return result;
            }
            entry.state.isolated[slot] = (flags & Unshared) != 0;
            movie.slots[entry.slots + slot].initialized = (flags & Initialized) != 0;
        }
        entry.state.ready = true;
    }
    return FVM_OK;
}


/* [GC:] EN: Restore captures and invoke the same verified method as normal bytecode.
 * RU: Восстановить захваты и вызвать тот же проверенный метод, что и из байткода. */
FVM_Result invoke(FVM_AVM2Movie &movie, FVM_Object *root, const Program &program, FVM_Object *packet,
                  size_t limit, FVM_ExecutionWorkScope &work, FVM_Value &out)
{
    fvm_detail::vector<FVM_Value> outer;
    FVM_ValueVectorRootScope retained(movie.owner, outer);
    outer.reserve(program.scopes.size());
    size_t captured = 0;
    for (size_t i = 0; i < program.scopes.size(); ++i)
    {
        const ScopeImage &image = program.scopes[i];
        if (image.kind == GlobalScope)
        {
            outer.push_back(movie.entries[image.index].state.values[0]);
        }
        else if (image.kind == RepeatedScope)
        {
            outer.push_back(outer[image.index]);
        }
        else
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
                store_capture(scope, program.captures[captured], value);
            }
        }
    }
    FVM_Value args[FVM_WORKER_FUNCTION_INPUTS];
    for (unsigned int i = 0; i < program.arguments; ++i)
    {
        const FVM_Result result = fvm_table_get_index(movie.owner, packet, i, &args[i]);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    Script script(movie.owner, movie, movie.methods[program.method].entry, root, work);
    return fvm_native_result(movie.owner, Activation::invoke(script, program.method, script.global(),
        program.arguments, args, limit, 0, out, outer.empty() ? 0 : outer.begin()), &out);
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
        FVM_Value packet;
        if (result == FVM_OK)
        {
            result = fvm_worker_input_read(context, program.values, program.size, setup->input_holds, &packet);
        }
        if (result != FVM_OK)
        {
            return result;
        }
        if (packet.type != FVM_VALUE_OBJECT || !packet.object || packet.object->resource_kind != FVM_RESOURCE_ARRAY)
        {
            return FVM_INVALID_ARGUMENT;
        }
        FVM_ObjectRootScope packet_root(context, packet.object);
        FVM_AVM2Movie &movie = *fvm_avm2_domain_plan(domain);
        movie.visible = program.visible;
        FVM_ExecutionWorkScope work(context);
        const size_t code_size = fvm_avm2_domain_bytes(movie);
        if (code_size > limit)
        {
            return FVM_OUT_OF_MEMORY;
        }
        const size_t available = limit - code_size;
        result = restore_globals(movie, root, program, packet.object, available, work);
        if (result == FVM_OK)
        {
            context->avm2_running = true;
            result = invoke(movie, root, program, packet.object, available, work, *out);
            context->avm2_running = false;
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
    FVM_Object *domain = function_domain(function);
    if (function->owner != owner || !loader_scope_active(domain))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_AVM2Movie &movie = *fvm_avm2_domain_plan(domain);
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
        FVM_Result result = snapshot_scopes(movie, function, *program, values, work);
        if (result == FVM_OK)
        {
            result = snapshot_globals(movie, *program, values, work);
        }
        FVM_Value packet;
        if (result == FVM_OK)
        {
            result = fvm_exec_literal_array(owner, static_cast<unsigned int>(values.size()), values.begin(), &packet);
        }
        if (result == FVM_OK)
        {
            FVM_ObjectRootScope packet_root(owner, packet.object);
            result = fvm_worker_input_write(owner, &packet, &program->values, &program->size, 0, &setup->input_holds);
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
