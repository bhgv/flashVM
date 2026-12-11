/* Copyright (c) 2026 bhgv
 * [GC:] EN: Adapt event callbacks to the same AVM2 invocation used by bytecode calls.
 * RU: Вызывать обработчики событий через тот же вход AVM2, что и вызовы байткода.
 */
#include "bound_method.hpp"
#include "domain_resource.hpp"
#include "instance.hpp"
#include "loader_scope.hpp"
#include "loader_state.hpp"
#include "../core/object_root_scope.hpp"

namespace fvm_avm2
{
using namespace fvm_movieclip_storage;
namespace
{
enum MethodSlot
{
    MethodDomain,   /* Managed movie domain. */
    MethodReceiver, /* Original this value. */
    MethodIndex,    /* Verified method index within that domain. */
    MethodScope     /* First captured scope of an unbound closure. */
};


/* EN: Recognize a declared callable with receiver and an initialized lexical scope.
 * RU: Распознать вызываемый метод с получателем и подготовленной лексической областью. */
bool callable(const FVM_AVM2Movie &movie, size_t index, const FVM_Value &receiver)
{
    if (index >= movie.methods.size() || receiver.type != FVM_VALUE_OBJECT)
    {
        return false;
    }
    const Method &method = movie.methods[index];
    if (method.entry >= movie.visible || index == movie.entries[method.entry].method)
    {
        return false;
    }
    if (method.klass == FVM_AVM2_NO_CLASS)
    {
        return method.outer <= 1 && (movie.entries[method.entry].state.ready ||
            movie.entries[method.entry].state.initializing) &&
            !movie.entries[method.entry].state.values.empty() &&
            movie.entries[method.entry].state.values[0].object == receiver.object;
    }
    const Class &klass = movie.classes[method.klass];
    return index != klass.static_init && index != klass.instance_init &&
        method.outer_required <= klass.scope.size() && is_subclass(movie, instance(movie, receiver).index, method.klass);
}


/* EN: Guard the execution entry from host reentry until the callback has returned.
 * RU: Защитить вход от повторного вызова хостом до возврата обработчика. */
class CallbackEntry
{
    FVM_Context *context_; /* Owner whose AVM2 stack becomes active. */

  public:


    /* EN: Mark context active at a verified outside-script call site.
     * RU: Отметить context активным при вызове извне скрипта. */
    explicit CallbackEntry(FVM_Context *context) : context_(context)
    {
        context_->avm2_running = true;
    }


    /* EN: Clear the active state on returns and exceptions.
     * RU: Снять признак активности при возврате и исключении. */
    ~CallbackEntry()
    {
        context_->avm2_running = false;
    }
};
}


/* EN/RU: See bound_method.hpp. / См. bound_method.hpp. */
FVM_Result bind_method(Script &script, size_t index, const FVM_Value &receiver, FVM_Value &out)
{
    if (!callable(script.movie, index, receiver))
    {
        return FVM_ERROR;
    }
    FVM_Object *bound = 0;
    const FVM_Result result = fvm_object_create(script.context, &bound);
    if (result != FVM_OK)
    {
        return result;
    }
    bound->resource_kind = FVM_RESOURCE_AVM2_FUNCTION;
    bound->indexed[MethodDomain] = object(script.movie.resource);
    bound->indexed[MethodReceiver] = receiver;
    bound->indexed[MethodIndex] = number(static_cast<double>(index));
    out = object(bound);
    return FVM_OK;
}


/* EN/RU: See bound_method.hpp. / См. bound_method.hpp. */
bool same_method(const FVM_Object *first, const FVM_Object *second)
{
    FVM_Object *receiver = load_object(first, MethodReceiver);
    return first == second || (receiver && receiver == load_object(second, MethodReceiver) &&
        load_object(first, MethodDomain) == load_object(second, MethodDomain) &&
        load_slot(first, MethodIndex).number == load_slot(second, MethodIndex).number);
}


/* EN/RU: See bound_method.hpp. / См. bound_method.hpp. */
FVM_Object *function_domain(const FVM_Object *function)
{
    return load_object(function, MethodDomain);
}


/* EN/RU: See bound_method.hpp. / См. bound_method.hpp. */
size_t function_index(const FVM_Object *function)
{
    return static_cast<size_t>(load_slot(function, MethodIndex).number);
}


/* EN/RU: See bound_method.hpp. / См. bound_method.hpp. */
FVM_Value function_scope(const FVM_Object *function, size_t slot)
{
    return load_slot(function, MethodScope + slot);
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::new_function(const Instruction &ins)
{
    FVM_Object *function = 0;
    const FVM_Result result = fvm_object_create(script_.context, &function);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope retained(script_.context, function);
    function->resource_kind = FVM_RESOURCE_AVM2_FUNCTION;
    function->indexed[MethodDomain] = object(script_.movie.resource);
    function->indexed[MethodIndex] = number(static_cast<double>(ins.index));
    for (size_t i = 0; i < ins.arguments; ++i)
    {
        const FVM_Result cost = script_.work.step();
        if (cost != FVM_OK)
        {
            return cost;
        }
        function->indexed[MethodScope + i] = i < outer_count_ ? outer_[i] : scopes_[i - outer_count_];
    }
    stack_.push_back(object(function));
    return FVM_OK;
}


/* EN/RU: See bound_method.hpp. / См. bound_method.hpp. */
FVM_Result invoke_function(FVM_Context *context, FVM_Object *function, const FVM_Value &receiver,
                           size_t count, const FVM_Value *args, size_t available, unsigned int depth,
                           FVM_ExecutionWorkScope &work, FVM_Value &out)
{
    if (!function || function->owner != context || function->resource_kind != FVM_RESOURCE_AVM2_FUNCTION)
    {
        return FVM_ERROR;
    }
    FVM_ObjectRootScope retained(context, function);
    FVM_AVM2Movie *movie = fvm_avm2_domain_plan(function_domain(function));
    FVM_Object *root = 0;
    const size_t index = function_index(function);
    if (!movie || movie->fault != FVM_OK || index >= movie->methods.size() ||
        private_object(movie->library, "root", root) != FVM_OK)
    {
        return FVM_ERROR;
    }
    const Method &method = movie->methods[index];
    const FVM_Value bound = load_slot(function, MethodReceiver);
    Script script(context, *movie, method.entry, root, work);
    if (method.enclosing == FVM_AVM2_NO_METHOD)
    {
        if (!callable(*movie, index, bound))
        {
            return FVM_ERROR;
        }
        const FVM_Value *outer = method.klass == FVM_AVM2_NO_CLASS ? 0 : movie->classes[method.klass].scope.begin();
        return fvm_native_result(context, Activation::invoke(script, index, bound, count, args, available, depth, out, outer), &out);
    }
    FVM_Value outer[FVM_AVM2_CLASS_SCOPES];
    for (size_t i = 0; i < method.outer; ++i)
    {
        outer[i] = function_scope(function, i);
    }
    const FVM_Value &target = receiver.type == FVM_VALUE_NULL || receiver.type == FVM_VALUE_UNDEFINED ?
        script.global() : receiver;
    return fvm_native_result(context, Activation::invoke(script, index, target, count, args, available, depth, out, outer), &out);
}


/* EN/RU: See bound_method.hpp. / См. bound_method.hpp. */
FVM_Result deliver_method(FVM_Object *bound, const FVM_Value &event, FVM_ExecutionWorkScope &work)
{
    return deliver_function(bound, 1, &event, work);
}


/* EN/RU: See bound_method.hpp. / См. bound_method.hpp. */
FVM_Result deliver_function(FVM_Object *bound, size_t count, const FVM_Value *args, FVM_ExecutionWorkScope &work)
{
    FVM_Object *domain = function_domain(bound);
    FVM_AVM2Movie *movie = fvm_avm2_domain_plan(domain);
    if (!movie || movie->fault != FVM_OK || !loader_scope_active(domain))
    {
        return FVM_OK;
    }
    FVM_Context *context = movie->owner;
    if (context->avm2_running)
    {
        return FVM_ERROR;
    }
    const unsigned long configured = context->runtime->config.memory_limit_bytes;
    const size_t limit = configured ? configured : FVM_SWF_DEFAULT_LIMIT;
    FVM_Value ignored;
    FVM_Value receiver;
    default_value(ObjectType, receiver);
    CallbackEntry active(context);
    return invoke_function(context, bound, receiver, count, args, limit, 0, work, ignored);
}
}
