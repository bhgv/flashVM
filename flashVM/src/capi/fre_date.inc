/* Copyright (c) 2027 bhgv
 * EN: Share native Date values with the AMF codecs without guest coercion.
 * RU: Общие с кодеками AMF значения Date без гостевого приведения типов.
 */
#include "fre_date.hpp"
#include "../avm2/date_data.hpp"
#include "../standard/date_constants.h"
#include "../../ports/clock_port.h"

namespace fvm_fre
{


/* [GC:] EN/RU: See fre_frame.hpp / См. fre_frame.hpp. */
bool date_argument(FVM_Context *owner, const FVM_Value &value)
{
    FVM_Object *date = owner ? fvm_date_calendar::native(owner, value) : 0;
    return date && !value.metatable && date->prototype == owner->object_builtin_prototype &&
        !date->resource && !date->release_resource && !date->metatable && !date->callable.callback &&
        !date->callable.cfunction && !date->invocable.callback && !date->constructable.callback &&
        !date->script_body.callback && date->methods.empty() && date->metamethods.empty() &&
        date->properties.empty() && date->indexed.empty() && date->watchers.empty() && date->accessors.empty();
}


/* EN: Copy up to seven Numbers from frame tokens into caller storage.
 * RU: Скопировать из токенов frame до семи Number в буфер вызывающего. */
static FREResult date_arguments(Frame &frame, uint32_t argc, FREObject *argv, double *numbers)
{
    if (argc > FVM_DATE_ARGUMENT_LIMIT)
    {
        return FRE_INVALID_ARGUMENT;
    }
    for (uint32_t i = 0; i < argc; ++i)
    {
        const FVM_Value *entry = frame.find(argv[i]);
        if (!entry)
        {
            return FRE_INVALID_OBJECT;
        }
        if (entry->metatable || entry->type != FVM_VALUE_NUMBER)
        {
            return FRE_TYPE_MISMATCH;
        }
        numbers[i] = entry->number;
    }
    return FRE_OK;
}


/* [GC:] EN/RU: See fre_date.hpp / См. fre_date.hpp. */
FREResult construct_date(Frame &frame, FVM_ExecutionWorkScope &work, uint32_t argc,
    FREObject *argv, FREObject *out)
{
    double values[FVM_DATE_ARGUMENT_LIMIT] = {0};
    const FREResult args = date_arguments(frame, argc, argv, values);
    if (args != FRE_OK)
    {
        return args;
    }
    if (frame.available < 2U*sizeof(FVM_Value) + sizeof(FVM_Object))
    {
        return FRE_INSUFFICIENT_MEMORY;
    }
    double time = values[0];
    if (work.step() != FVM_OK || (!argc && !fvm_port_clock_ms(&time)) ||
        (argc > 1 && fvm_avm2::numeric_date_components(values,argc,false,time) != FVM_OK))
    {
        return FRE_ILLEGAL_STATE;
    }
    FVM_Value value;
    const FVM_Result status = fvm_date_calendar::timestamp(frame.owner,time,value);
    if (status != FVM_OK)
    {
        return fvm_fre_collections::result(status);
    }
    FVM_ObjectRootScope root(frame.owner, value.object);
    const FREResult result = frame.store(value,out,true);
    if (result == FRE_OK)
    {
        frame.available -= sizeof(FVM_Object);
    }
    return result;
}


/* [GC:] EN/RU: See fre_date.hpp / См. fre_date.hpp. */
FREResult date_member(Frame &frame, FVM_Object &date, const char *name, bool property,
    uint32_t argc, FREObject *argv, FREObject *out)
{
    double values[FVM_DATE_ARGUMENT_LIMIT] = {0};
    const FREResult args = date_arguments(frame, argc, argv, values);
    if (args != FRE_OK)
    {
        return args;
    }
    FVM_ExecutionWorkScope work(frame.owner);
    if (work.step() != FVM_OK)
    {
        return FRE_ILLEGAL_STATE;
    }
    bool write = false;
    FVM_Value key, result;
    fvm_value_string(&key,name);
    const FVM_Result status = fvm_avm2::numeric_date_member(date,key,property,argc,values,result,write);
    if (status != FVM_OK)
    {
        return status == FVM_NOT_FOUND ? FRE_NO_SUCH_NAME :
            status == FVM_INVALID_ARGUMENT ? FRE_INVALID_ARGUMENT : fvm_fre_collections::result(status);
    }
    const FREResult stored = out ? frame.store(result,out,true) : FRE_OK;
    if (stored == FRE_OK && write)
    {
        date.resource_result = result;
    }
    return stored;
}
}
