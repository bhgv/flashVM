/* Copyright (c) 2026 bhgv
 * [GC:] EN: Use a weak function edge for closures and weak receiver/domain edges for bound methods.
 * RU: Хранить слабую ссылку на замыкание либо слабые ссылки на получателя и домен метода.
 */
#include "weak_listener.hpp"
#include "bound_method.hpp"
#include "domain_resource.hpp"
#include "library_values.hpp"
#include "../gc/common/weak_object.hpp"
#include "../core/object_root_scope.hpp"
#include "../standard/movieclip_storage.hpp"

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;


/* EN: Observe a callback with a verified method index, or the function itself.
 * RU: Наблюдать получателя метода с проверенным индексом либо саму функцию. */
struct WeakListener
{
    FVM_WeakObjectRef callback; /* Original wrapper, if it is still live. */
    FVM_WeakObjectRef receiver; /* Receiver for ABC methods, otherwise original function. */
    FVM_WeakObjectRef domain; /* ABC domain for methods, otherwise original function. */
    size_t index; /* Verified method index, or FVM_AVM2_NO_METHOD. */


    /* EN: Store three non-owning edges. / RU: Сохранить три невладеющие ссылки. */
    WeakListener(FVM_Object &value, FVM_Object &bound, FVM_Object &owner, size_t method)
        : callback(value), receiver(bound), domain(owner), index(method) {}
};


/* EN: Release weak edges without accessing their targets.
 * RU: Освободить слабые ссылки без обращения к их целям. */
void release_listener(void *closure)
{
    delete static_cast<WeakListener *>(closure);
}


/* EN: Borrow the state of a verified listener record.
 * RU: Заимствовать состояние проверенной записи подписки. */
const WeakListener &weak(const FVM_Object &closure)
{
    return *static_cast<const WeakListener *>(closure.resource);
}
}


/* [GC:] EN/RU: See weak_listener.hpp. / См. weak_listener.hpp. */
FVM_Result make_weak_listener(FVM_Object &callback, FVM_Value &out)
{
    /* EN: Native lease Functions have no verified ABC slots.
     * RU: У нативных функций lease нет проверенных слотов ABC. */
    const size_t index = callback.resource_kind == FVM_RESOURCE_AVM2_FUNCTION ?
        function_index(&callback) : FVM_AVM2_NO_METHOD;
    FVM_Object *receiver = index == FVM_AVM2_NO_METHOD ? 0 : bound_receiver(&callback);
    FVM_Object *domain = receiver ? function_domain(&callback) : 0;
    const bool method = domain != 0;
    const FVM_Result result = new_library_value(callback.owner, method ? NativeWeakMethodClosure : NativeWeakFunctionClosure, out);
    if (result != FVM_OK)
    {
        return result;
    }
    out.object->resource = new (std::nothrow) WeakListener(callback, method ? *receiver : callback,
        method ? *domain : callback, method ? index : FVM_AVM2_NO_METHOD);
    if (!out.object->resource)
    {
        return FVM_OUT_OF_MEMORY;
    }
    out.object->release_resource = release_listener;
    return FVM_OK;
}


/* EN/RU: See weak_listener.hpp. / См. weak_listener.hpp. */
bool live_weak_listener(const FVM_Object &closure)
{
    const WeakListener &state = weak(closure);
    return state.callback.get() || (state.index != FVM_AVM2_NO_METHOD && state.receiver.get() && state.domain.get());
}


/* EN/RU: See weak_listener.hpp. / См. weak_listener.hpp. */
bool same_weak_listener(const FVM_Object &closure, const FVM_Object &callback)
{
    const WeakListener &state = weak(closure);
    return state.callback.get() == &callback || (state.index != FVM_AVM2_NO_METHOD &&
        callback.resource_kind == FVM_RESOURCE_AVM2_FUNCTION &&
        state.index == function_index(&callback) && state.receiver.get() == bound_receiver(&callback) &&
        state.domain.get() == function_domain(&callback));
}


/* [GC:] EN/RU: See weak_listener.hpp. / См. weak_listener.hpp. */
FVM_Result weak_listener_function(FVM_Object &closure, FVM_ExecutionWorkScope &work, FVM_Value &out)
{
    const WeakListener &state = weak(closure);
    if (FVM_Object *original = state.callback.get())
    {
        out = object(original);
        return FVM_OK;
    }
    FVM_Object *domain = state.domain.get();
    FVM_Object *receiver = state.receiver.get();
    FVM_AVM2Movie *movie = domain ? fvm_avm2_domain_plan(domain) : 0;
    FVM_Object *root = 0;
    if (!receiver || !movie || state.index >= movie->methods.size() || private_object(movie->library, "root", root) != FVM_OK)
    {
        out = object(0);
        return FVM_OK;
    }
    FVM_ObjectRootScope domain_root(closure.owner, domain);
    FVM_ObjectRootScope receiver_root(closure.owner, receiver);
    Script script(closure.owner, *movie, movie->methods[state.index].entry, root, work);
    return bind_method(script, state.index, object(receiver), out);
}
}
