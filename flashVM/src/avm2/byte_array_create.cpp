/* Copyright (c) 2026 bhgv
 * [GC:] EN: Construct managed ByteArray resources and release their owned storage.
 * RU: Создавать управляемые ресурсы ByteArray и освобождать принадлежащую им память.
 */
#include "activation.hpp"
#include "abc_ids.h"
#include "amf3.hpp"
#include "byte_array.hpp"
#include "byte_array_ids.h"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "loader.hpp"
#include "../standard/movieclip_storage.hpp"
#include <memory>

namespace fvm_avm2
{
namespace
{


/* EN: Release the native allocation at object finalization.
 * RU: Освободить нативную память при финализации объекта. */
void release_bytes(void *resource)
{
    delete static_cast<ByteArray *>(resource);
}


}


/* [GC:] EN/RU: See byte_array.hpp. / См. byte_array.hpp. */
FVM_Result ByteArrayOperation::construct(bool cast, size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = frame_.script_.context;
    if (count != (cast ? 1U : 0U))
    {
        return raise_error(context, NativeArgumentError, "Wrong number of ByteArray arguments", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    if (cast)
    {
        out = args[0];
        const FVM_Result status = frame_.coerce_operand(out, ByteArrayType, FVM_AVM2_NO_CLASS);
        return status == FVM_ERROR ? raise_error(context, NativeTypeError, "Cannot cast to ByteArray",
            FVM_AVM2_COERCION_ERROR) : status;
    }
    return new_byte_array(frame_.script_, out);
}


/* [GC:] EN/RU: See byte_array.hpp. / См. byte_array.hpp. */
FVM_Result new_byte_array(Script &script, FVM_Value &out)
{
    FVM_Value klass;
    const FVM_Result status = builtin_class(script.movie, NativeByteArray, klass);
    return status == FVM_OK ? new_byte_array(script.context, byte_array_default_encoding(*klass.object), out) : status;
}


/* [GC:] EN/RU: See byte_array.hpp. / См. byte_array.hpp. */
FVM_Result new_byte_array(FVM_Context *context, unsigned int encoding, FVM_Value &out)
{
    std::auto_ptr<ByteArray> bytes(new ByteArray(encoding));
    FVM_Object *object = 0;
    const FVM_Result status = fvm_object_create(context, &object);
    if (status == FVM_OK)
    {
        object->resource_kind = FVM_RESOURCE_AVM2_BYTE_ARRAY;
        object->resource = bytes.release();
        object->release_resource = release_bytes;
        out = fvm_movieclip_storage::object(object);
    }
    return status;
}


}
