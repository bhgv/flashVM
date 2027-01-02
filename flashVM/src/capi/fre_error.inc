/* Copyright (c) 2027 bhgv
 * [GC:] EN: Read diagnostic fields from a native AVM2 exception.
 * RU: Прочитать диагностические поля нативного исключения AVM2.
 */
#include "../avm2/types.hpp"
#include <cmath>

namespace fvm_fre
{


/* EN/RU: Contract in fre_frame.hpp / Договор в fre_frame.hpp. */
bool error_argument(FVM_Context *owner, const FVM_Value &value)
{
    if (!owner || value.type != FVM_VALUE_OBJECT || value.metatable || !value.object ||
        value.object->owner != owner || value.object->metatable ||
        value.object->resource_kind != FVM_RESOURCE_ERROR)
    {
        return false;
    }
    const FVM_Value *tag = value.object->indexed.get(0);
    return tag && tag->type == FVM_VALUE_NUMBER && tag->number >= fvm_avm2::ErrorType &&
        tag->number <= fvm_avm2::StackOverflowErrorType && tag->number == std::floor(tag->number);
}


/* [GC:] EN: Borrow an own primitive field only. Do not execute accessors,
 * expose extra data or mutate the exception via a write.
 * RU: Заимствовать только собственное примитивное поле. Не вызывать
 * аксессоры, не раскрывать другие данные и не менять исключение. */
static FREResult error_property(const FVM_Object &object, const fvm_detail::string &key,
    bool write, const FVM_Value *&value)
{
    const bool number = key == "errorID";
    if (!number && key != "name" && key != "message")
    {
        return FRE_NO_SUCH_NAME;
    }
    if (object.accessors.get_entry(key) || object.watchers.get_entry(key) ||
        object.methods.find(key) != object.methods.end())
    {
        return FRE_ILLEGAL_STATE;
    }
    const FVM_Value *field = object.properties.get(key);
    if (!field || field->metatable || field->type != (number ? FVM_VALUE_NUMBER : FVM_VALUE_STRING))
    {
        return FRE_TYPE_MISMATCH;
    }
    if (write)
    {
        return FRE_READ_ONLY;
    }
    value = field;
    return FRE_OK;
}
}
