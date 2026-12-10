/* Copyright (c) 2026 bhgv
 * EN: Coerce AVM2 primitives using the shared value layer and 32-bit rules.
 * RU: Преобразовать скаляры AVM2 через общий слой значений и 32-битные правила.
 */
#include "types.hpp"
#include "host_bindings.hpp"
#include "loader.hpp"
#include "../core/numeric_words.hpp"
#include "flashvm/execution.h"
#include "flashvm/standard.h"
#include <limits>

namespace fvm_avm2
{


/* EN/RU: See types.hpp. / См. types.hpp. */
void default_value(Type type, FVM_Value &out)
{
    fvm_value_undefined(&out);
    switch (type)
    {
    case IntType:
    case UIntType:
        fvm_value_number(&out, 0);
        break;
    case NumberType:
        fvm_value_number(&out, std::numeric_limits<double>::quiet_NaN());
        break;
    case BooleanType:
        fvm_value_boolean(&out, 0);
        break;
    case ObjectType:
    case ArrayType:
    case StringType:
    case ChannelType:
    case MutexType:
    case TableType:
    case TaskType:
    case TaskResultType:
    case RefType:
    case FunctionType:
    case DisplayObjectType:
    case LoaderType:
    case LoaderInfoType:
    case URLRequestType:
    case EventType:
    case IOErrorEventType:
    case ProgressEventType:
    case ClassInstanceType:
        out.type = FVM_VALUE_NULL;
        break;
    default:
        break;
    }
}


/* EN/RU: See types.hpp. / См. types.hpp. */
FVM_Result coerce(FVM_Context *context, FVM_Value &value, Type type, bool convert_string)
{
    switch (type)
    {
    case AnyType:
        return FVM_OK;
    case ObjectType:
        if (value.type == FVM_VALUE_UNDEFINED)
        {
            value.type = FVM_VALUE_NULL;
        }
        return FVM_OK;
    case ArrayType:
    case ChannelType:
    case MutexType:
    case TableType:
    case TaskType:
    case TaskResultType:
    case RefType:
        if (value.type == FVM_VALUE_UNDEFINED || value.type == FVM_VALUE_NULL)
        {
            default_value(type, value);
            return FVM_OK;
        }
        return native_instance(context, type, value) ? FVM_OK : FVM_ERROR;
    case FunctionType:
    case DisplayObjectType:
    case LoaderType:
    case LoaderInfoType:
    case URLRequestType:
    case EventType:
    case IOErrorEventType:
    case ProgressEventType:
        if (value.type == FVM_VALUE_UNDEFINED || value.type == FVM_VALUE_NULL)
        {
            default_value(type, value);
            return FVM_OK;
        }
        return loader_instance(context, type, value) ? FVM_OK : FVM_ERROR;
    case VoidType:
        fvm_value_undefined(&value);
        return FVM_OK;
    case BooleanType:
        return fvm_exec_to_boolean(context, &value, &value);
    case StringType:
        if (!convert_string && (value.type == FVM_VALUE_NULL || value.type == FVM_VALUE_UNDEFINED))
        {
            default_value(StringType, value);
            return FVM_OK;
        }
        if (value.type == FVM_VALUE_STRING)
        {
            return FVM_OK;
        }
        if (value.type == FVM_VALUE_OBJECT)
        {
            return FVM_UNSUPPORTED;
        }
        return fvm_value_to_string(context, &value, &value);
    default:
        if (value.type == FVM_VALUE_OBJECT)
        {
            return FVM_UNSUPPORTED;
        }
        double number;
        const FVM_Result result = fvm_value_to_number(context, &value, &number);
        if (result != FVM_OK)
        {
            return result;
        }
        if (type != NumberType)
        {
            const unsigned long word = fvm_numeric_word(number);
            number = type == IntType ? fvm_numeric_signed_word(word) : (double)word;
        }
        fvm_value_number(&value, number);
        return FVM_OK;
    }
}

}
