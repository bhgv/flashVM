/* Copyright (c) 2026 bhgv
 * [GC:] EN: Apply Player 9's typed local SharedObject properties and SOL format selection.
 * RU: Типизированные свойства локального SharedObject Player 9 и выбор формата SOL.
 */
#include "activation.hpp"
#include "amf3_ids.h"
#include "abc_ids.h"
#include "host_bindings.hpp"
#include "library_services.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/string_internal.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "../standard/shared/shared_object.hpp"
#include "../standard/xml/xml_internal.hpp"


namespace fvm_avm2
{


/* EN/RU: See library_services.hpp. / См. library_services.hpp. */
FVM_Result read_shared_encoding(FVM_Object &value, bool class_default, FVM_Value &out)
{
    if (class_default)
    {
        if (value.resource_result_valid)
        {
            out = value.resource_result;
        }
        else
        {
            fvm_value_number(&out, FVM_AMF_ENCODING_3);
        }
        return FVM_OK;
    }
    unsigned int mode = 0;
    const FVM_Result result = fvm_shared_object_encoding(value.owner, &value, &mode, false);
    if (result == FVM_OK)
    {
        fvm_value_number(&out, mode);
    }
    return result;
}


/* [GC:] EN/RU: See library_services.hpp. / См. library_services.hpp. */
FVM_Result write_shared_encoding(FVM_Object &value, bool class_default, const FVM_Value &input)
{
    FVM_Value typed = input;
    const FVM_Result result = coerce(value.owner, typed, UIntType);
    if (result != FVM_OK)
    {
        return result;
    }
    if (typed.number != FVM_AMF_ENCODING_0 && typed.number != FVM_AMF_ENCODING_3)
    {
        return raise_error(value.owner, NativeArgumentError, "Invalid AMF objectEncoding", FVM_AVM2_AMF_ENCODING_ERROR);
    }
    unsigned int mode = static_cast<unsigned int>(typed.number);
    if (class_default)
    {
        fvm_value_number(&value.resource_result, mode);
        value.resource_result_valid = true;
        return FVM_OK;
    }
    return fvm_shared_object_encoding(value.owner, &value, &mode, true);
}


/* [GC:] EN/RU: See library_services.hpp. / См. library_services.hpp. */
FVM_Result ServiceOperation::call_shared_local(FVM_Object &target, const FVM_Value &receiver, bool open, size_t count,
    const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = target.owner;
    if (open)
    {
        const Type types[] = {StringType, StringType, BooleanType};
        fvm_detail::vector<FVM_Value> values(count);
        FVM_ValueVectorRootScope roots(context, values);
        FVM_Result result = FVM_OK;
        for (size_t i = 0; result == FVM_OK && i < count; ++i)
        {
            values[i] = args[i];
            result = frame_.coerce_operand(values[i], types[i], FVM_AVM2_NO_CLASS);
        }
        if (result != FVM_OK)
        {
            return result;
        }
        if (values[0].type != FVM_VALUE_STRING ||
            (count > 1 && values[1].type == FVM_VALUE_STRING && !fvm_string_size(values[1])))
        {
            return raise_error(context, NativeError, "Cannot create SharedObject", 2134);
        }
        FVM_Value mode;
        result = read_shared_encoding(*receiver.object, true, mode);
        if (result == FVM_OK)
        {
            result = fvm_shared_object_local(context, &target, static_cast<unsigned int>(count), &values[0],
                                             static_cast<unsigned int>(mode.number), true, &out);
        }
        return result == FVM_OK && out.type == FVM_VALUE_NULL ?
            raise_error(context, NativeError, "Cannot create SharedObject", 2134) : result;
    }

    /* [GC:] Coercion can run script before data is borrowed.
     * RU: Преобразование может исполнить код до чтения data. */
    FVM_Value property = args[0];
    const FVM_Result result = frame_.coerce_operand(property, StringType, FVM_AVM2_NO_CLASS);
    if (result != FVM_OK)
    {
        return result;
    }
    if (property.type != FVM_VALUE_STRING)
    {
        return raise_error(context, NativeTypeError, "SharedObject property name is null", 2007);
    }
    FVM_Object *data = fvm_xml::edge(&target, "data");
    if (!data)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_ObjectRootScope data_root(context, data);
    FVM_Value ignored;
    fvm_value_undefined(&out);
    return count == 1 || args[1].type == FVM_VALUE_NULL || args[1].type == FVM_VALUE_UNDEFINED ?
        frame_.delete_late_property(fvm_xml::object(data), property, ignored) :
        frame_.access_late(fvm_xml::object(data), property, args + 1, ignored);
}
}
