/* Copyright (c) 2026 bhgv
 * EN: Stage AVM1 connection classes and deliver events at owner safe points.
 * RU: Устанавливать классы соединений AVM1 и доставлять события в безопасных точках владельца.
 */
#include "../../avm2/standard_workers.hpp"
#include "../../avm2/game_input_events.hpp"
#include "connections.hpp"
#include "../host_services.hpp"
#include "net_stream.hpp"
#include "net_remoting.hpp"
#include "../shared/remote_shared.hpp"
#include "../../core/native_call_guard.hpp"
#include "../xml/xml_internal.hpp"

namespace fvm_connections
{


/* [GC:] EN/RU: See connections.hpp. / См. connections.hpp. */
FVM_Result construct(FVM_Context *context, FVM_Object *self, unsigned int, const FVM_Value *, FVM_Value *out,
    void *userdata, bool reuse_super_receiver)
{
    FVM_Object *klass = static_cast<FVM_Object *>(userdata);
    if (reuse_super_receiver && self && self != context->global && context->swf_loaded &&
        context->calling_constructor == klass && context->calling_function == klass)
    {
        *out = fvm_xml::object(self);
        return FVM_OK;
    }

    FVM_Object *object = 0;
    const FVM_Result result = fvm_object_create(context, &object);
    if (result == FVM_OK)
    {
        object->prototype = fvm_xml::edge(klass, "prototype");
        *out = fvm_xml::object(object);
    }
    return result;
}


/* [GC:] EN/RU: See connections.hpp. / См. connections.hpp. */
FVM_Result stage(FVM_Context *context, Properties &globals, const char *name, const Binding *bindings, size_t count,
    bool capture_class, FVM_Object **out)
{
    FVM_Object *klass = 0, *prototype = 0;
    FVM_Result result = fvm_object_create(context, &klass);
    if (result == FVM_OK)
    {
        result = fvm_object_create(context, &prototype);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    klass->prototype = fvm_xml::edge(globals["Function"].object, "prototype");
    prototype->prototype = fvm_xml::edge(globals["Object"].object, "prototype");
    klass->properties["prototype"] = fvm_xml::object(prototype);
    klass->attributes["prototype"] = FVM_PROPERTY_BUILTIN_FLAGS;
    prototype->properties["constructor"] = fvm_xml::object(klass);
    prototype->attributes["constructor"] = FVM_PROPERTY_BUILTIN_FLAGS;
    FVM_NativeEntry entry;
    entry.callback = bindings[0].callback;
    entry.root = klass;
    entry.userdata = klass;
    klass->constructable = klass->invocable = entry;
    for (size_t i = 1; i < count; ++i)
    {
        entry.callback = bindings[i].callback;
        entry.root = capture_class ? klass : 0;
        entry.userdata = entry.root;
        prototype->methods[bindings[i].name] = entry;
        prototype->attributes[bindings[i].name] = FVM_PROPERTY_BUILTIN_FLAGS;
    }
    globals[name] = fvm_xml::object(klass);
    *out = klass;
    return FVM_OK;
}
}

namespace
{


/* EN: Keep the dispatch guard active through owner callbacks and exceptional exits.
 * RU: Удерживать защиту на время вызовов владельца и при выходе через исключение. */
class Dispatch
{
    bool &active_; /* Owner-local dispatch state, borrowed through the poll. */

  public:


    /* EN: Mark the borrowed dispatch flag. / RU: Выставить заимствованный флаг доставки. */
    explicit Dispatch(bool &active) : active_(active)
    {
        active_ = true;
    }


    /* EN: Restore idle dispatch state. / RU: Восстановить состояние простоя доставки. */
    ~Dispatch()
    {
        active_ = false;
    }
};

const fvm_connections::Binding *const tables[] = { /* Tables have disjoint stable ID ranges. */
    fvm_connections::xml_socket_bindings, fvm_connections::local_connection_bindings,
    fvm_connections::socket_security_bindings, fvm_external_bindings, fvm_file_bindings, fvm_file_list_bindings};
}


/* [GC:] EN/RU: See flashvm/avm1_connections.h. / См. flashvm/avm1_connections.h. */
extern "C" FVM_Result fvm_avm1_poll_connections(FVM_Context *context, int *pending)
{
    if (pending)
    {
        *pending = 0;
    }
    if (!context || context->destroying || context->gc_collecting || context->gc_releasing)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (context->avm1_connections_dispatching || context->avm1_target_active || context->script_depth ||
        (!context->xml_sockets && !context->local_connections && !context->net_streams && !context->remoting_head &&
         !context->avm1_data.connections && !context->standard_workers && !context->game_input_observers))
    {
        return FVM_OK;
    }
    try
    {
        FVM_NativeCallGuard guard(context);
        FVM_ExecutionWorkScope work(context);
        Dispatch dispatch(context->avm1_connections_dispatching);
        int active = 0;
        FVM_Result result = fvm_connections::poll_xml_socket(context, active);
        if (result == FVM_OK && !context->player9_system_paused)
        {
            result = fvm_connections::poll_local_connection(context, active);
        }
        if (result == FVM_OK && !context->player9_system_paused && context->net_streams)
        {
            result = fvm_net::poll(context, active);
        }
        if (result == FVM_OK && !context->player9_system_paused && context->remoting_head)
        {
            result = fvm_net::poll_remoting(context, active);
        }
        if (result == FVM_OK && !context->player9_system_paused && context->avm1_data.connections)
        {
            result = fvm_remote_shared::poll(context, active);
        }
        if (result == FVM_OK && context->standard_workers)
        {
            result = fvm_avm2::poll_standard_workers(context, active);
        }
        if (result == FVM_OK && !context->player9_system_paused)
        {
            result = fvm_avm2::poll_game_input(context, work);
        }
        if (pending)
        {
            *pending = active;
        }
        return result;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* EN/RU: See flashvm/avm1_connections.h. / См. flashvm/avm1_connections.h. */
extern "C" FVM_Result fvm_avm1_set_xml_socket_policy(FVM_Context *context, FVM_AVM1XMLSocketPolicy policy, void *userdata)
{
    if (!context || context->destroying || context->gc_collecting || context->gc_releasing || (!policy && userdata))
    {
        return FVM_INVALID_ARGUMENT;
    }
    context->xml_socket_policy = policy;
    context->xml_socket_policy_data = userdata;
    return FVM_OK;
}


/* EN/RU: See connections.hpp. / См. connections.hpp. */
unsigned long fvm_connection_callback_id(FVM_NativeFunction callback)
{
    for (size_t i = 0; i < sizeof(tables) / sizeof(tables[0]); ++i)
    {
        for (const fvm_connections::Binding *entry = tables[i]; entry->id; ++entry)
        {
            if (entry->callback == callback)
            {
                return entry->id;
            }
        }
    }
    return 0;
}


/* EN/RU: See connections.hpp. / См. connections.hpp. */
FVM_NativeFunction fvm_connection_callback_from_id(unsigned long id)
{
    for (size_t i = 0; i < sizeof(tables) / sizeof(tables[0]); ++i)
    {
        for (const fvm_connections::Binding *entry = tables[i]; entry->id; ++entry)
        {
            if (entry->id == id)
            {
                return entry->callback;
            }
        }
    }
    return 0;
}
