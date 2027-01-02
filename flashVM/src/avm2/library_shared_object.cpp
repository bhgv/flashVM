/* Copyright (c) 2026 bhgv
 * [GC:] EN: Apply Player 9's typed local SharedObject properties and SOL format selection.
 * RU: Типизированные свойства локального SharedObject Player 9 и выбор формата SOL.
 */
#include "../gc/common/bulk_property_loss.hpp"
#include "activation.hpp"
#include "amf3_ids.h"
#include "abc_ids.h"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "library_services.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/string_internal.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "../standard/shared/shared_object.hpp"
#include "../standard/shared/remote_shared.hpp"
#include "../standard/xml/xml_internal.hpp"
#include <limits>


namespace fvm_avm2
{
namespace
{
const unsigned int AdminUnavailable = 2014; /* Profile-wide query or deletion unavailable to a movie. */
const unsigned int OpenError = 2134;    /* SharedObject could not be opened. */
const unsigned int ConnectError = 2139; /* Remote SharedObject could not use the supplied application. */
const unsigned int FlushError = 2130;   /* SharedObject changes could not be queued. */
}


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
    if (fvm_remote_shared::State *remote = fvm_remote_shared::state(value))
    {
        fvm_value_number(&out, remote->encoding);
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
    if (fvm_remote_shared::State *remote = fvm_remote_shared::state(value))
    {
        remote->encoding = mode;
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
    const FVM_Result written = count == 1 || args[1].type == FVM_VALUE_NULL || args[1].type == FVM_VALUE_UNDEFINED ?
        frame_.delete_late_property(fvm_xml::object(data), property, ignored) :
        frame_.access_late(fvm_xml::object(data), property, args + 1, ignored);
    fvm_remote_shared::State *remote = fvm_remote_shared::state(target);
    return written == FVM_OK && remote ? fvm_remote_shared::mark(*remote, property) : written;
}


/* EN: Set the maximum automatic upload rate after Number coercion.
 * RU: Установить максимальную частоту автоотправки после приведения к Number. */
FVM_Result write_shared_fps(FVM_Object &value, const FVM_Value &input)
{
    FVM_Value typed = input;
    const FVM_Result result = coerce(value.owner, typed, NumberType);
    if (result != FVM_OK)
    {
        return result;
    }
    fvm_remote_shared::State *remote = fvm_remote_shared::state(value);
    if (remote)
    {
        const double fps = typed.number;
        if (!(fps >= 0.0 && fps <= std::numeric_limits<double>::max()))
        {
            return raise_error(value.owner, NativeArgumentError, "Invalid SharedObject fps", 2004);
        }
        remote->manual = fps == 0;
        remote->period = fps ? 1000.0 / fps : 0;
        remote->due = 0;
    }
    return FVM_OK;
}


/* [GC:] EN: Measure remote data with its current format or use the existing SOL size callback.
 * RU: Измерить удалённые данные в текущем формате либо вызвать штатный расчёт размера SOL. */
FVM_Result read_shared_size(FVM_Object &value, FVM_Value &out)
{
    fvm_remote_shared::State *remote = fvm_remote_shared::state(value);
    if (!remote)
    {
        return fvm_object_call(value.owner, &value, "getSize", 0, 0, &out);
    }
    fvm_sol::Bytes bytes;
    const FVM_Result result = fvm_sol::write(value.owner, fvm_remote_shared::data(*remote), 0,
        remote->name, FVM_SWF_VERSION_9, bytes, remote->encoding);
    if (result == FVM_OK)
    {
        fvm_value_number(&out, static_cast<double>(bytes.size()));
    }
    return result;
}


/* [GC:] EN/RU: See library_services.hpp. / См. library_services.hpp. */
FVM_Result ServiceOperation::call_shared_admin(const FVM_Value &url)
{
    FVM_Context *context = frame_.script_.context;
    FVM_Value typed = url;
    const FVM_Result result = frame_.coerce_operand(typed, StringType, FVM_AVM2_NO_CLASS);
    if (result != FVM_OK)
    {
        return result;
    }
    if (typed.type == FVM_VALUE_NULL)
    {
        return raise_error(context, NativeTypeError, "SharedObject URL is null", FVM_AVM2_DISPLAY_NULL_ARGUMENT);
    }
    return raise_error(context, NativeError, "Feature is not available at this time.", AdminUnavailable);
}


/* [GC:] EN: Convert Player 9 remote SharedObject arguments before mutating native state.
 * RU: Привести аргументы удалённого SharedObject Player 9 перед изменением нативного состояния. */
FVM_Result ServiceOperation::call_shared_remote(FVM_Object &target, const FVM_Value &receiver,
    const FVM_Value &name, size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = target.owner;
    using namespace fvm_remote_shared;
    if (core_name(name, "getRemote"))
    {
        const Type types[] = {StringType, StringType, BooleanType, BooleanType};
        fvm_detail::vector<FVM_Value> values(4);
        FVM_ValueVectorRootScope roots(context, values);
        FVM_Result result = FVM_OK;
        values[1] = fvm_xml::object(0);
        fvm_value_boolean(&values[2], false);
        fvm_value_boolean(&values[3], false);
        if (count > 2 && args[2].type == FVM_VALUE_STRING)
        {
            return raise_error(context, NativeError, "Local persistence for a remote SharedObject is unavailable", OpenError);
        }
        for (size_t i = 0; result == FVM_OK && i < count; ++i)
        {
            values[i] = args[i];
            result = frame_.coerce_operand(values[i], types[i], FVM_AVM2_NO_CLASS);
        }
        FVM_Value mode;
        if (result == FVM_OK)
        {
            result = read_shared_encoding(*receiver.object, true, mode);
        }
        if (result == FVM_OK)
        {
            result = create(target, values.begin(), static_cast<unsigned int>(mode.number), out);
        }
        return result == FVM_UNSUPPORTED ? raise_error(context, NativeError, "Cannot create SharedObject", OpenError) : result;
    }
    State *remote = state(target);
    if (core_name(name, "connect"))
    {
        FVM_Value connection = args[0], parameters = count > 1 ? args[1] : fvm_xml::object(0);
        FVM_Result result = frame_.coerce_operand(connection, NetConnectionType, FVM_AVM2_NO_CLASS);
        if (result == FVM_OK)
        {
            result = frame_.coerce_operand(parameters, StringType, FVM_AVM2_NO_CLASS);
        }
        if (result != FVM_OK)
        {
            return result;
        }
        fvm_value_undefined(&out);
        result = remote && parameters.type == FVM_VALUE_NULL ? connect(*remote, connection.object) : FVM_NOT_FOUND;
        return result == FVM_NOT_FOUND || result == FVM_UNSUPPORTED ?
            raise_error(context, NativeError, "SharedObject could not connect", ConnectError) : result;
    }
    if (core_name(name, "close"))
    {
        fvm_value_undefined(&out);
        return remote ? close(*remote) : FVM_OK;
    }
    if (core_name(name, "setDirty") || core_name(name, "send"))
    {
        FVM_Value key = args[0];
        const FVM_Result result = frame_.coerce_operand(key, StringType, FVM_AVM2_NO_CLASS);
        if (result != FVM_OK)
        {
            return result;
        }
        if (key.type != FVM_VALUE_STRING)
        {
            return raise_error(context, NativeTypeError, "SharedObject name is null", 2007);
        }
        fvm_value_undefined(&out);
        if (!remote)
        {
            return FVM_OK;
        }
        return core_name(name, "send") ? broadcast(*remote, key, args + 1, count - 1) : mark(*remote, key);
    }
    if (remote && core_name(name, "clear"))
    {
        const FVM_Result result = close(*remote);
        if (result == FVM_OK)
        {
            fvm_gc_clear_owned_table(context, data(*remote)->properties);
            fvm_gc_clear_owned_table(context, data(*remote)->indexed);
            fvm_value_undefined(&out);
        }
        return result;
    }
    if (remote && core_name(name, "flush"))
    {
        const FVM_Result result = flush(*remote);
        return result == FVM_OK ? fvm_value_string(&out, remote->dirty.empty() ? "flushed" : "pending") :
            result == FVM_UNSUPPORTED ? raise_error(context, NativeError, "SharedObject could not flush", FlushError) : result;
    }
    return FVM_NOT_FOUND;
}
}
