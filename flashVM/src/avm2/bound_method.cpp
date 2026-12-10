/* Copyright (c) 2026 bhgv
 * [GC:] EN: Adapt event callbacks to the same AVM2 invocation used by bytecode calls.
 * RU: Вызывать обработчики событий через тот же вход AVM2, что и вызовы байткода.
 */
#include "bound_method.hpp"
#include "domain_resource.hpp"
#include "instance.hpp"
#include "loader_scope.hpp"
#include "loader_state.hpp"

namespace fvm_avm2
{
using namespace fvm_movieclip_storage;
namespace
{
enum MethodSlot
{
    MethodDomain,   /* Managed movie domain. */
    MethodReceiver, /* Original this value. */
    MethodIndex     /* Verified method index within that domain. */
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
        method.outer <= klass.scope.size() && is_subclass(movie, instance(movie, receiver).index, method.klass);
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
    bound->resource_kind = FVM_RESOURCE_AVM2_BOUND_METHOD;
    bound->indexed[MethodDomain] = object(script.movie.resource);
    bound->indexed[MethodReceiver] = receiver;
    bound->indexed[MethodIndex] = number(static_cast<double>(index));
    out = object(bound);
    return FVM_OK;
}


/* EN/RU: See bound_method.hpp. / См. bound_method.hpp. */
bool same_method(const FVM_Object *first, const FVM_Object *second)
{
    return load_object(first, MethodDomain) == load_object(second, MethodDomain) &&
        load_object(first, MethodReceiver) == load_object(second, MethodReceiver) &&
        load_slot(first, MethodIndex).number == load_slot(second, MethodIndex).number;
}


/* EN/RU: See bound_method.hpp. / См. bound_method.hpp. */
FVM_Result deliver_method(FVM_Object *bound, const FVM_Value &event, FVM_ExecutionWorkScope &work)
{
    FVM_Object *domain = load_object(bound, MethodDomain);
    FVM_AVM2Movie *movie = fvm_avm2_domain_plan(domain);
    if (!movie || movie->fault != FVM_OK || !loader_scope_active(domain))
    {
        return FVM_OK;
    }
    FVM_Context *context = movie->owner;
    FVM_Object *root = 0;
    const size_t index = static_cast<size_t>(load_slot(bound, MethodIndex).number);
    const FVM_Value receiver = load_slot(bound, MethodReceiver);
    if (context->avm2_running || !callable(*movie, index, receiver) ||
        private_object(movie->library, "root", root) != FVM_OK)
    {
        return FVM_ERROR;
    }
    const Method &method = movie->methods[index];
    const FVM_Value *outer = method.klass == FVM_AVM2_NO_CLASS ? 0 : movie->classes[method.klass].scope.begin();
    const unsigned long configured = context->runtime->config.memory_limit_bytes;
    const size_t limit = configured ? configured : FVM_SWF_DEFAULT_LIMIT;
    Script script(context, *movie, method.entry, root, work);
    FVM_Value ignored;
    CallbackEntry active(context);
    return Activation::invoke(script, index, receiver, 1, &event, limit, 0, ignored, outer);
}
}
