/* Copyright (c) 2026 bhgv
 * EN: Bind the local SharedObject store and its SOL format to an owner context.
 * RU: Настройка хранилища SharedObject и формата SOL в контексте-владельце.
 */
#include "../../core/runtime.hpp"


/* EN/RU: See flashvm/avm1_shared_object.h. / См. flashvm/avm1_shared_object.h. */
extern "C" FVM_Result fvm_avm1_set_shared_object_storage(FVM_Context *context, FVM_AVM1SharedObjectStorage callback,
    void *userdata)
{
    return fvm_avm1_set_shared_object_storage_ex(context, callback, userdata, FVM_AVM1_SHARED_SOL_FLASHVM);
}


/* EN/RU: See flashvm/avm1_shared_object.h. / См. flashvm/avm1_shared_object.h. */
extern "C" FVM_Result fvm_avm1_set_shared_object_storage_ex(FVM_Context *context, FVM_AVM1SharedObjectStorage callback,
    void *userdata, unsigned int format)
{
    if (!context || context->destroying || context->gc_collecting || context->gc_releasing ||
        !context->avm1_shared.records.empty() || (!callback && userdata) ||
        (format != FVM_AVM1_SHARED_SOL_FLASHVM && format != FVM_AVM1_SHARED_SOL_ADOBE))
    {
        return FVM_INVALID_ARGUMENT;
    }
    context->avm1_shared.storage = callback;
    context->avm1_shared.userdata = userdata;
    context->avm1_shared.sol_format = format;
    return FVM_OK;
}
