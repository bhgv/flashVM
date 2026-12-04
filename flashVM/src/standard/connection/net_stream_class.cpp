/* Copyright (c) 2026 bhgv
 * EN: Install NetConnection and NetStream with stable callback identities.
 * RU: Установка NetConnection и NetStream с устойчивыми идентификаторами обработчиков.
 */
#include "net_stream.hpp"
#include "../movieclip_storage.hpp"

namespace
{
using namespace fvm_movieclip_storage;


/* [GC:] EN: Install methods and convert the measured properties into read-only accessors.
 * RU: Установить методы и превратить измеряемые свойства в доступные только для чтения. */
FVM_Result stage_class(FVM_Context *context, Properties &globals, const char *name,
    const fvm_connections::Binding *bindings, size_t methods, size_t properties)
{
    FVM_Object *klass = 0;
    FVM_Result result = fvm_connections::stage(context, globals, name, bindings, methods, false, &klass);
    FVM_Object *prototype = 0;
    if (result == FVM_OK)
    {
        result = private_object(klass, "prototype", prototype);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    for (size_t i = methods; i < methods + properties; ++i)
    {
        const fvm_connections::Binding &binding = bindings[i];
        prototype->accessors[binding.name].getter = binding.callback;
        prototype->attributes[binding.name] = FVM_PROPERTY_BUILTIN_FLAGS | FVM_PROPERTY_READ_ONLY;
    }
    return FVM_OK;
}
}

namespace fvm_net
{

/* [GC:] EN/RU: See net_stream.hpp. / См. net_stream.hpp. */
FVM_Result stage(FVM_Context *context, fvm_connections::Properties &globals)
{
    const FVM_Result result = stage_class(context, globals, "NetConnection", connection_bindings, 5, 3);
    if (result == FVM_OK)
    {
        FVM_Object *klass = globals["NetConnection"].object;
        klass->properties["$solDate"] = globals["Date"];
        klass->properties["$solXML"] = globals["XML"];
        klass->attributes["$solDate"] = FVM_PROPERTY_BUILTIN_FLAGS | FVM_PROPERTY_READ_ONLY;
        klass->attributes["$solXML"] = FVM_PROPERTY_BUILTIN_FLAGS | FVM_PROPERTY_READ_ONLY;
    }
    return result == FVM_OK ? stage_class(context, globals, "NetStream", stream_bindings, 10, 5) : result;
}


/* EN/RU: See net_stream.hpp. / См. net_stream.hpp. */
unsigned long callback_id(FVM_NativeFunction callback)
{
    const fvm_connections::Binding *const tables[] = {connection_bindings, stream_bindings};
    for (size_t i = 0; i < sizeof(tables) / sizeof(tables[0]); ++i)
    {
        for (const fvm_connections::Binding *binding = tables[i]; binding->id; ++binding)
        {
            if (binding->callback == callback)
            {
                return binding->id;
            }
        }
    }
    return 0;
}


/* EN/RU: See net_stream.hpp. / См. net_stream.hpp. */
FVM_NativeFunction callback_from_id(unsigned long id)
{
    const fvm_connections::Binding *const tables[] = {connection_bindings, stream_bindings};
    for (size_t i = 0; i < sizeof(tables) / sizeof(tables[0]); ++i)
    {
        for (const fvm_connections::Binding *binding = tables[i]; binding->id; ++binding)
        {
            if (binding->id == id)
            {
                return binding->callback;
            }
        }
    }
    return 0;
}
}
