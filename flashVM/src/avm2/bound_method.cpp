/* Copyright (c) 2026 bhgv. [GC:] EN: Adapt event callbacks to the same AVM2 invocation used by bytecode calls.
 * RU: Вызывать обработчики событий через тот же вход AVM2, что и вызовы байткода.
 */
#include "bound_method.hpp"
#include "native_lease_call.hpp"
#include "with_scope.hpp"
#include "domain_resource.hpp"
#include "instance.hpp"
#include "loader_scope.hpp"
#include "loader_state.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/value_compare.hpp"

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
    MethodScope,    /* First captured scope of an unbound closure. */
    IntrinsicKey = MethodScope, /* Counted name when MethodIndex is absent. */
    IntrinsicEntry, /* Script entry retaining the builtin's movie domain. */
    IntrinsicArity, /* Number reported by Function.length. */
    IntrinsicPrototype /* Native dispatch owner or zero for ordinary bound methods. */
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
    return class_method_receiver(movie, index, receiver);
}


/* [GC:] EN: Allocate function storage for index in script's rooted domain.
 * RU: Выделить хранилище функции index в удерживаемом домене script. */
FVM_Result function_object(Script &script, size_t index, FVM_Object *&function)
{
    const FVM_Result result = fvm_object_create(script.context, &function);
    if (result == FVM_OK)
    {
        FVM_ObjectRootScope retained(script.context, function);
        function->resource_kind = FVM_RESOURCE_AVM2_FUNCTION;
        function->indexed[MethodDomain] = object(script.movie.resource);
        function->indexed[MethodIndex] = number(static_cast<double>(index));
    }
    return result;
}


/* [GC:] EN: Bind index to receiver after its call path has verified the receiver.
 * RU: Связать index с receiver после проверки получателя на пути вызова. */
FVM_Result store_bound(Script &script, size_t index, const FVM_Value &receiver, FVM_Value &out)
{
    FVM_Object *bound = 0;
    const FVM_Result result = function_object(script, index, bound);
    if (result == FVM_OK)
    {
        FVM_ObjectRootScope retained(script.context, bound);
        bound->indexed[MethodReceiver] = receiver;
        out = object(bound);
    }
    return result;
}


/* EN: Recognize the instance initializer capability returned by arguments.callee.
 * RU: Распознать ссылку на инициализатор экземпляра, полученную из arguments.callee. */
bool initializer_callee(const FVM_AVM2Movie &movie, size_t index, const FVM_Value &receiver)
{
    const Method &method = movie.methods[index];
    if (!method.arguments_object || method.klass == FVM_AVM2_NO_CLASS)
    {
        return false;
    }
    const Class &klass = movie.classes[method.klass];
    return index == klass.instance_init && !klass.scope.empty() &&
        is_subclass(movie, instance(movie, receiver).index, method.klass);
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
size_t sampled_method(const FVM_AVM2Movie &movie, const FVM_Value &value)
{
    if (value.type != FVM_VALUE_OBJECT || !value.object || value.object->owner != movie.owner ||
        value.object->resource_kind != FVM_RESOURCE_AVM2_FUNCTION || load_object(value.object, MethodDomain) != movie.resource)
    {
        return FVM_AVM2_NO_METHOD;
    }
    const FVM_Value method = load_slot(value.object, MethodIndex);
    return method.type == FVM_VALUE_NUMBER && method.number < movie.methods.size() ?
        static_cast<size_t>(method.number) : FVM_AVM2_NO_METHOD;
}


/* EN/RU: See bound_method.hpp. / См. bound_method.hpp. */
FVM_Result bind_method(Script &script, size_t index, const FVM_Value &receiver, FVM_Value &out)
{
    if (!callable(script.movie, index, receiver))
    {
        return FVM_ERROR;
    }
    return store_bound(script, index, receiver, out);
}


/* EN/RU: See bound_method.hpp. / См. bound_method.hpp. */
FVM_Result bind_core_method(Script &script, const FVM_Value &receiver, const FVM_Value &key, size_t arity,
                            FVM_Value &out, GlobalNative prototype)
{
    fvm_detail::vector<FVM_Value> values(1);
    values[0] = key;
    FVM_ValueVectorRootScope roots(script.context, values);
    FVM_Object *function = 0;
    const FVM_Result result = fvm_object_create(script.context, &function);
    if (result == FVM_OK)
    {
        FVM_ObjectRootScope retained(script.context, function);
        function->resource_kind = FVM_RESOURCE_AVM2_FUNCTION;
        function->indexed[MethodDomain] = object(script.movie.resource);
        function->indexed[MethodReceiver] = receiver;
        function->indexed[IntrinsicKey] = values[0];
        function->indexed[IntrinsicEntry] = number(static_cast<double>(script.index));
        function->indexed[IntrinsicArity] = number(static_cast<double>(arity));
        if (prototype != NoNative)
        {
            function->indexed[IntrinsicPrototype] = number(prototype);
        }
        out = object(function);
    }
    return result;
}


/* EN/RU: See bound_method.hpp. / См. bound_method.hpp. */
size_t core_function_arity(const FVM_Object *function)
{
    return function_index(function) == FVM_AVM2_NO_METHOD ?
        static_cast<size_t>(load_slot(function, IntrinsicArity).number) : FVM_AVM2_NO_METHOD;
}


/* EN/RU: See bound_method.hpp. / См. bound_method.hpp. */
bool is_core_prototype_method(const FVM_AVM2Movie &movie, const FVM_Value &value,
                              GlobalNative prototype, const FVM_Value &key)
{
    if (value.type != FVM_VALUE_OBJECT || !value.object || value.object->resource_kind != FVM_RESOURCE_AVM2_FUNCTION ||
        function_domain(value.object) != movie.resource || function_index(value.object) != FVM_AVM2_NO_METHOD ||
        function_is_bound(value.object))
    {
        return false;
    }
    const FVM_Value owner = load_slot(value.object, IntrinsicPrototype);
    return owner.type == FVM_VALUE_NUMBER && owner.number == prototype &&
        fvm_values_strict_equal(load_slot(value.object, IntrinsicKey), key);
}


/* EN/RU: See bound_method.hpp. / См. bound_method.hpp. */
bool function_is_bound(const FVM_Object *function)
{
    const Slots::const_iterator receiver = function->indexed.find(MethodReceiver);
    return receiver != function->indexed.end() && receiver->second.type != FVM_VALUE_UNDEFINED;
}


/* EN/RU: See bound_method.hpp. / См. bound_method.hpp. */
FVM_Object *bound_receiver(const FVM_Object *function)
{
    return load_object(function, MethodReceiver);
}


/* [GC:] EN/RU: See bound_method.hpp. / См. bound_method.hpp. */
size_t sample_bound_method(const FVM_AVM2Movie &movie, FVM_Object &function, FVM_Object *&receiver)
{
    const size_t index = sampled_method(movie, object(&function));
    receiver = bound_receiver(&function);
    if (index == FVM_AVM2_NO_METHOD || !receiver || movie.methods[index].klass == FVM_AVM2_NO_CLASS ||
        !callable(movie, index, object(receiver)) || function.indexed.size() != MethodScope ||
        !function.properties.empty() || !function.accessors.empty() ||
        !function.methods.empty() || !function.method_values.empty() ||
        !function.metamethods.empty() || !function.watchers.empty() ||
        !function.attributes.empty() || !function.implemented_interfaces.empty() ||
        function.prototype || function.metatable || function.resource_result_valid ||
        function.resource || function.release_resource || function.callable.callback ||
        function.invocable.callback || function.constructable.callback)
    {
        return FVM_AVM2_NO_METHOD;
    }
    return index;
}


/* [GC:] EN/RU: See bound_method.hpp. / См. bound_method.hpp. */
FVM_Result restore_bound_method(const FVM_AVM2Movie &movie, FVM_Object &node, size_t index, FVM_Object &receiver)
{
    const FVM_Value value = object(&receiver);
    if (node.owner != movie.owner || node.resource_kind != FVM_RESOURCE_PLAIN_OBJECT ||
        !node.indexed.empty() || !callable(movie, index, value) ||
        movie.methods[index].klass == FVM_AVM2_NO_CLASS)
    {
        return FVM_INVALID_ARGUMENT;
    }
    node.indexed[MethodDomain] = object(movie.resource);
    node.indexed[MethodReceiver] = value;
    node.indexed[MethodIndex] = number(static_cast<double>(index));
    node.resource_kind = FVM_RESOURCE_AVM2_FUNCTION;
    return FVM_OK;
}


/* EN/RU: See bound_method.hpp. / См. bound_method.hpp. */
bool same_method(const FVM_Object *first, const FVM_Object *second)
{
    FVM_Object *receiver = load_object(first, MethodReceiver);
    return first == second || (receiver && receiver == load_object(second, MethodReceiver) &&
        load_object(first, MethodDomain) == load_object(second, MethodDomain) &&
        function_index(first) != FVM_AVM2_NO_METHOD &&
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
    const FVM_Value index = load_slot(function, MethodIndex);
    return index.type == FVM_VALUE_NUMBER ? static_cast<size_t>(index.number) : FVM_AVM2_NO_METHOD;
}


/* EN/RU: See bound_method.hpp. / См. bound_method.hpp. */
FVM_Value function_scope(const FVM_Object *function, size_t slot)
{
    return load_slot(function, MethodScope + slot);
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::new_function(const Instruction &ins)
{
    FVM_Value value;
    const FVM_Result result = capture_function(ins.index, ins.arguments, value);
    if (result == FVM_OK)
    {
        stack_.push_back(value);
    }
    return result;
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
const FVM_Value &Activation::scope_at(size_t index) const
{
    return index < outer_count_ ? scope_receiver_value(outer_[index]) : scopes_[index - outer_count_];
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::capture_function(size_t index, size_t count, FVM_Value &out)
{
    const size_t total = outer_count_ + scopes_.size();
    size_t first = 0;
    size_t duplicate = total;
    if (count < total)
    {
        // EN: Flex can record the script global twice and push the lexical class again.
        // RU: Flex может дважды учесть глобальный объект и повторно поместить класс.
        if (total >= 2 && !with_scope_at(0) && !with_scope_at(1) &&
            script_.owns(scope_at(0)) && script_.owns(scope_at(1)))
        {
            first = 1;
        }
        // EN: A nested closure can inherit the repeated lexical class.
        // RU: Вложенное замыкание может унаследовать повтор лексического класса.
        if (count < total - first && method_.lexical_class != FVM_AVM2_NO_CLASS)
        {
            const size_t limit = outer_count_ + (scopes_.empty() ? 0U : 1U);
            for (size_t slot = first + 1; slot < limit; ++slot)
            {
                if (!with_scope_at(slot - 1) && !with_scope_at(slot) &&
                    class_index(script_.movie, scope_at(slot - 1)) == method_.lexical_class &&
                    fvm_values_strict_equal(scope_at(slot - 1), scope_at(slot)))
                {
                    duplicate = slot;
                    break;
                }
            }
        }
    }
    if (count != total - first - (duplicate < total ? 1 : 0))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *function = 0;
    const FVM_Result result = function_object(script_, index, function);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope retained(script_.context, function);
    for (size_t i = 0; i < count; ++i)
    {
        const FVM_Result cost = script_.work.step();
        if (cost != FVM_OK)
        {
            return cost;
        }
        FVM_Value scope;
        const size_t slot = first + i;
        const FVM_Result captured = capture_scope(slot >= duplicate ? slot + 1 : slot, scope);
        if (captured != FVM_OK)
        {
            return captured;
        }
        function->indexed[MethodScope + i] = scope;
    }
    if (!default_xml_uri_.empty())
    {
        function->resource_result = default_xml_uri();
        const FVM_Result saved = fvm_native_result(script_.context, FVM_OK, &function->resource_result);
        if (saved != FVM_OK)
        {
            return saved;
        }
        function->resource_result_valid = true;
    }
    out = object(function);
    return FVM_OK;
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::active_function(FVM_Object *active, FVM_Value &out)
{
    if (active)
    {
        out = object(active);
        return FVM_OK;
    }
    const size_t index = static_cast<size_t>(&method_ - script_.movie.methods.begin());
    if (method_.enclosing != FVM_AVM2_NO_METHOD)
    {
        return capture_function(index, outer_count_, out);
    }
    return store_bound(script_, index, locals_[0], out);
}


/* EN/RU: See bound_method.hpp. / См. bound_method.hpp. */
FVM_Result invoke_function(FVM_Context *context, FVM_Object *function, const FVM_Value &receiver,
                           size_t count, const FVM_Value *args, size_t available, unsigned int depth,
                           FVM_ExecutionWorkScope &work, FVM_Value &out)
{
    if (function && function->owner == context && fvm_native_lease_function(function))
    {
        return invoke_native_lease(context, function, receiver, count, args, available, depth, work, out);
    }
    if (!function || function->owner != context || function->resource_kind != FVM_RESOURCE_AVM2_FUNCTION)
    {
        return FVM_ERROR;
    }
    FVM_ObjectRootScope retained(context, function);
    FVM_AVM2Movie *movie = fvm_avm2_domain_plan(function_domain(function));
    FVM_Object *root = 0;
    const size_t index = function_index(function);
    if (!movie || movie->fault != FVM_OK ||
        private_object(movie->library, "root", root) != FVM_OK)
    {
        return FVM_ERROR;
    }
    const FVM_Value bound = load_slot(function, MethodReceiver);
    if (index == FVM_AVM2_NO_METHOD)
    {
        const FVM_Value key = load_slot(function, IntrinsicKey);
        const size_t entry = static_cast<size_t>(load_slot(function, IntrinsicEntry).number);
        if (key.type != FVM_VALUE_STRING || entry >= movie->visible)
        {
            return FVM_ERROR;
        }
        Script intrinsic(context, *movie, entry, root, work);
        const bool unbound = bound.type == FVM_VALUE_UNDEFINED;
        const FVM_Value owner = load_slot(function, IntrinsicPrototype);
        const GlobalNative prototype = owner.type == FVM_VALUE_NUMBER ? static_cast<GlobalNative>(owner.number) :
            unbound ? NativeArray : NoNative;
        const FVM_Value &target = unbound ? receiver : bound;
        return fvm_native_result(context, Activation::invoke_core(intrinsic, target, key, prototype,
            count, args, available, depth, out), &out);
    }
    if (index >= movie->methods.size())
    {
        return FVM_ERROR;
    }
    const Method &method = movie->methods[index];
    Script script(context, *movie, method.entry, root, work);
    if (method.enclosing == FVM_AVM2_NO_METHOD)
    {
        if (!callable(*movie, index, bound) && !initializer_callee(*movie, index, bound))
        {
            return FVM_ERROR;
        }
        return fvm_native_result(context, Activation::invoke(script, index, bound, count, args, available, depth, out, 0, function), &out);
    }
    FVM_Value outer[FVM_AVM2_CLASS_SCOPES];
    for (size_t i = 0; i < method.outer; ++i)
    {
        outer[i] = function_scope(function, i);
    }
    const FVM_Value &target = receiver.type == FVM_VALUE_NULL || receiver.type == FVM_VALUE_UNDEFINED ?
        script.global() : receiver;
    return fvm_native_result(context, Activation::invoke(script, index, target, count, args, available, depth, out, outer, function), &out);
}


/* EN/RU: See bound_method.hpp. / См. bound_method.hpp. */
FVM_Result deliver_method(FVM_Object *bound, const FVM_Value &event, FVM_ExecutionWorkScope &work)
{
    return deliver_function(bound, 1, &event, work);
}


/* EN/RU: See bound_method.hpp. / См. bound_method.hpp. */
FVM_Result deliver_function(FVM_Object *bound, size_t count, const FVM_Value *args, FVM_ExecutionWorkScope &work,
                           const FVM_Value *client, FVM_Value *out)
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
    return invoke_function(context, bound, client ? *client : receiver, count, args, limit, 0, work, out ? *out : ignored);
}
}
