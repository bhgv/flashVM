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
#include "loader_state.hpp"
#include "worker_classes.hpp"
#include "worker_plans.hpp"
#include "worker_return.hpp"
#include "../core/worker_context.h"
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
const unsigned long PlanTableSlot = 1; /* Private managed task edge to the original launch domains. */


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
    WorkerPlans plans;                            /* Verified application plans and their saved state. */
    fvm_detail::vector<WorkerScope> scopes;        /* Outer scope stack of the entry. */
    fvm_detail::vector<CapturedField> captures;    /* Activation fields parallel to captured values. */
    WorkerInput input;                            /* Serialized arguments, receiver, captures, globals and statics. */
    size_t method;                                /* Worker entry point. */
    unsigned int arguments;                       /* Argument count preceding snapshot values. */
    size_t receiver;                              /* Packet slot of a bound instance, or NO_SLOT. */


    /* EN: Prepare empty owned buffers. RU: Подготовить пустые собственные буферы. */
    Program() : method(0), arguments(0), receiver(FVM_AVM2_NO_SLOT)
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
            return receiver == movie.classes[method.klass].scope.back().object ? FVM_OK : FVM_UNSUPPORTED;
        }
        const FVM_Value value = object(receiver);
        const WorkerGraphCapture graph = {movie, 0, 0, 0, slots.plans(), 0};
        FVM_Object *fields = 0;
        size_t klass = 0, plan = 0;
        if (!class_method_receiver(movie, program.method, value) ||
            graph.describe(*receiver, fields, klass, plan) != FVM_OK)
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
        WorkerScope image = {GlobalScope, 0, 0, 0};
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
                        values.push_back(*stored);
                        FVM_Value &value = values.back();
                        if (!isolated_capture(scope.object, j))
                        {
                            const FVM_Result read = read_capture(movie, scope.object, j, value);
                            if (read != FVM_OK)
                            {
                                return read;
                            }
                            const FVM_Result tested = slots.accepts(value, portable);
                            if (tested != FVM_OK)
                            {
                                return tested;
                            }
                        }
                        if (!portable)
                        {
                            fvm_value_undefined(&value);
                        }
                        const CapturedField field = {j, !portable};
                        program.captures.push_back(field);
                        ++image.fields;
                    }
                }
            }
        }
        else
        {
            const FVM_Result result = describe_worker_scope(movie, scope, work, image, slots.plans());
            if (result != FVM_OK)
            {
                return result;
            }
        }
        program.scopes.push_back(image);
    }
    return FVM_OK;
}


/* [GC:] EN: Restore captures and invoke the same verified method as normal bytecode.
 * RU: Восстановить захваты и вызвать тот же проверенный метод, что и из байткода. */
FVM_Result invoke(FVM_AVM2Movie &movie, FVM_Object *root, const Program &program, FVM_Object *packet,
                  size_t limit, FVM_ExecutionWorkScope &work, FVM_Value &out, const WorkerPlanLookup &plans)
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
            const FVM_Result result = restore_worker_scope(script, image, value, &plans);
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
        size_t available = configured ? configured : FVM_SWF_DEFAULT_LIMIT;
        FVM_Object *table = 0;
        if (result == FVM_OK)
        {
            result = fvm_object_create(context, &table);
        }
        FVM_ObjectRootScope retained(context, table);
        FVM_ExecutionWorkScope work(context);
        if (result == FVM_OK)
        {
            result = program.plans.restore_code(*table, available, work);
        }
        WorkerPlanLookup plans;
        if (result == FVM_OK)
        {
            result = plans.read(*table);
        }
        if (result == FVM_OK)
        {
            result = program.plans.allocate(plans, available);
        }
        FVM_AVM2Movie *movie = program.plans.entry(plans);
        FVM_Value packet;
        if (result == FVM_OK)
        {
            result = movie ? program.input.read(*movie, packet, plans) : FVM_INVALID_ARGUMENT;
        }
        if (result != FVM_OK)
        {
            return result;
        }
        FVM_ObjectRootScope packet_root(context, packet.object);
        result = program.plans.restore_state(plans, *packet.object, available, work);
        FVM_Object *root = 0;
        if (result == FVM_OK)
        {
            result = private_object(movie->library, "root", root);
        }
        fvm_detail::vector<FVM_Value> completed(1);
        FVM_ValueVectorRootScope retained_result(context, completed);
        if (result == FVM_OK)
        {
            context->avm2_running = true;
            result = invoke(*movie, root, program, packet.object, available + movie->state_bytes, work, completed[0], plans);
            context->avm2_running = false;
        }
        const bool loading = !context->avm2_loads.empty();
        if (result == FVM_OK && loading)
        {
            result = finish_worker_loads(context, work);
        }
        if (result == FVM_OK && setup->discard_result)
        {
            fvm_value_undefined(out);
        }
        else if (result == FVM_OK && completed[0].type == FVM_VALUE_OBJECT)
        {
            /* A session lease can travel back only through the inherited route. */
            const bool inherited = context->async_setup.record_codec == setup->record_codec;
            result = fvm_worker_value_write(context, &completed[0], setup->object_result, inherited, movie, &plans,
                loading || fvm_worker_has_avm2_import(context->worker) ? &work : 0);
            fvm_value_undefined(out);
        }
        else if (result == FVM_OK)
        {
            *out = completed[0];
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
                      FVM_Object &task, FVM_Worker **out)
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
    Program *program = new (std::nothrow) Program;
    if (!program)
    {
        return FVM_OUT_OF_MEMORY;
    }
    setup->program = program;
    setup->release_program = release_program;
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
        FVM_Object *table = 0;
        FVM_Result result = fvm_object_create(owner, &table);
        FVM_ObjectRootScope rooted_table(owner, table);
        size_t limit = config->memory_limit_bytes ? config->memory_limit_bytes : FVM_SWF_DEFAULT_LIMIT;
        WorkerSourceGroups groups;
        if (result == FVM_OK)
        {
            result = program->plans.capture_code(movie, *table, groups, limit, work);
        }
        if (result == FVM_OK)
        {
            WorkerDiscoveredPlans discovered;
            const Method &method = movie.methods[program->method];
            FVM_Object *receiver = method.enclosing == FVM_AVM2_NO_METHOD && method.klass != FVM_AVM2_NO_CLASS &&
                !method.static_member ? bound_receiver(function) : 0;
            if (receiver)
            {
                values.push_back(object(receiver));
            }
            result = discover_worker_plans(movie, values, work, discovered);
            values.resize(count);
            for (WorkerDiscoveredPlans::const_iterator i = discovered.begin(); result == FVM_OK && i != discovered.end(); ++i)
            {
                result = program->plans.capture_code(*i->second, *table, groups, limit, work);
            }
        }
        WorkerPlanLookup plans;
        WorkerSlots slots(movie, work, &plans);
        if (result == FVM_OK)
        {
            result = plans.read(*table);
        }
        if (result == FVM_OK)
        {
            result = snapshot_scopes(movie, function, *program, values, slots, work);
        }
        if (result == FVM_OK)
        {
            result = program->plans.capture_state(plans, values, slots, work);
        }
        if (result == FVM_OK)
        {
            result = program->input.write(movie, values, work, plans);
        }
        if (result != FVM_OK)
        {
            return result;
        }
        task.indexed[PlanTableSlot] = object(table);
        FVM_Value unused;
        fvm_value_undefined(&unused);
        return fvm_worker_run(config, worker_entry, &unused, setup, out);
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* [GC:] EN/RU: See worker.hpp. / См. worker.hpp. */
FVM_Result read_worker_result(FVM_Object &task, const FVM_WorkerValue *record, FVM_Value &out)
{
    FVM_Object *table = load_object(&task, PlanTableSlot);
    FVM_ObjectRootScope rooted(task.owner, table);
    release_worker_domains(task);
    WorkerPlanLookup plans;
    const FVM_Result result = table ? plans.read(*table) : FVM_INVALID_ARGUMENT;
    FVM_AVM2Movie *entry = fvm_avm2_domain_plan(task.resource_result.object);
    return result == FVM_OK ? fvm_worker_value_read(task.owner, record, &out, entry, &plans) : result;
}


/* [GC:] EN/RU: See worker.hpp. / См. worker.hpp. */
void release_worker_domains(FVM_Object &task)
{
    task.indexed.erase(PlanTableSlot);
}
}
