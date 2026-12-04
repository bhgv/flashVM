/* Copyright (c) 2026 bhgv
 * EN: Resolve an explicit superclass receiver for native methods borrowed by script.
 * RU: Разрешать явный объект super для нативных методов, заимствованных скриптом.
 */
#include "super.hpp"
#include "movieclip_storage.hpp"


/* [GC:] EN/RU: See super.hpp. / См. super.hpp. */
FVM_Object *fvm_super_receiver(FVM_Context *context, FVM_Object *self)
{
    if (!self || self->resource_kind != FVM_RESOURCE_SUPER)
    {
        return self;
    }

    if (self->owner != context || !self->resource_result_valid || self->resource_result.type != FVM_VALUE_OBJECT)
    {
        return 0;
    }

    FVM_Object *receiver = 0;
    FVM_Object *storage = self->resource_result.object;
    if (!storage || fvm_movieclip_storage::private_object(storage, "receiver", receiver) != FVM_OK ||
        !receiver || receiver->owner != context)
    {
        return 0;
    }
    return receiver;
}
