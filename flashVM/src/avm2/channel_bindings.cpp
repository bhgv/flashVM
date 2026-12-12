/* Copyright (c) 2026 bhgv
 * EN: Resolve bound AS3 methods on local and session-backed native channels.
 * RU: Разрешать связанные методы AS3 у локальных и сеансовых нативных каналов.
 */
#include "channel_bindings.hpp"
#include "core_members.hpp"
#include "abc_ids.h"
#include "../core/runtime.hpp"

#ifdef FVM_STYXRPC_CHANNEL_IDENTITY
#include "../styxrpc/channel_identity.hpp"
#endif

namespace fvm_avm2
{
/* EN: Recognize native and StyxRPC channel wrappers through their own identity checks.
 * RU: Распознать нативные и StyxRPC каналы через их штатные проверки идентичности. */
bool is_channel(FVM_Context *context, FVM_Object *object)
{
    if (!object || object->owner != context)
    {
        return false;
    }
    if (object->resource_kind == FVM_RESOURCE_CHANNEL && object->resource)
    {
        return true;
    }
#ifdef FVM_STYXRPC_CHANNEL_IDENTITY
    return fvm_styxrpc_channel_instance(context, object);
#else
    (void)context;
    return false;
#endif
}


/* EN/RU: See channel_bindings.hpp. / См. channel_bindings.hpp. */
size_t channel_method_arity(const FVM_Value &name)
{
    const char *const names[] = {"send", "recv", "capacity", "close", "delete", "ready", "pending",
        "waitingSenders", "waitingRecvs", "waitDirections"};
    const size_t declared[] = {2, 1, 1, 0, 0, 0, 0, 0, 0, 0}; /* Optional channel flags are part of the signature. */
    for (size_t i = 0; i < sizeof(names) / sizeof(*names); ++i)
    {
        if (core_name(name, names[i]))
        {
            return declared[i];
        }
    }
    return FVM_AVM2_NO_METHOD;
}
}
