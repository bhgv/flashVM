/* Copyright (c) 2026 bhgv
 * [GC:] EN: Validate values before publishing them in authored and captured slots.
 * RU: Проверять значения перед записью в авторские и захваченные слоты.
 */
#include "abc_ids.h"
#include "domain_resource.hpp"
#include "foreign_interfaces.hpp"
#include "host_bindings.hpp"
#include "instance.hpp"
#include "library_values.hpp"
#include "script.hpp"
#include "../capi/variable_refs.hpp"

namespace fvm_avm2
{


namespace
{


/* [GC:] EN: Apply the same primitive coercion as an assignment to an AS3 slot.
 * RU: Применить то же преобразование примитива, что при присваивании слоту AS3. */
template <Type T>
FVM_Result convert_slot_ref(FVM_Context *context, FVM_Value &value)
{
    return coerce(context, value, T);
}


/* EN: Coerce a rooted slot value using the declaration's application domain and owner's work budget.
 * RU: Привести удерживаемое значение слота в домене объявления и бюджете владельца. */
FVM_Result coerce_field_value(const FVM_AVM2Movie &movie, FVM_ExecutionWorkScope &work,
                              const Slot &slot, FVM_Value &value)
{
    if (slot.type != ApplicationClassType || value.type == FVM_VALUE_NULL || value.type == FVM_VALUE_UNDEFINED)
    {
        return fvm_native_result(movie.owner, coerce_linked(movie, value, slot.type, slot.value_class), &value);
    }
    bool matched;
    const FVM_Result result = match_application_class(movie, work, slot.value_class, value, matched);
    if (result == FVM_OK && !matched)
    {
        return raise_error(movie.owner, NativeTypeError, "Incompatible value for linked slot", FVM_AVM2_COERCION_ERROR);
    }
    return result;
}


/* [GC:] EN: Apply a reference's declared type and report incompatible writes as TypeError.
 * RU: Применить объявленный тип ссылки и сообщить о несовместимой записи через TypeError. */
FVM_Result coerce_ref_value(const FVM_AVM2Movie &movie, const Slot &slot, FVM_Value &value)
{
    FVM_ExecutionWorkScope work(movie.owner);
    const FVM_Result result = coerce_field_value(movie, work, slot, value);
    return slot.type == ClassInstanceType && result == FVM_ERROR ?
        raise_error(movie.owner, NativeTypeError, "Incompatible value for referenced slot", FVM_AVM2_COERCION_ERROR) :
        result;
}


/* [GC:] EN: Validate a rooted write to ordinal in the domain held by a local reference.
 * RU: Проверить удерживаемую запись в ordinal домена, который хранит локальная ссылка. */
FVM_Result check_class_ref(FVM_Object &domain, unsigned long ordinal, FVM_Value &value)
{
    const FVM_AVM2Movie *movie = fvm_avm2_domain_plan(&domain);
    if (!movie || ordinal >= movie->fields.size())
    {
        return FVM_INVALID_ARGUMENT;
    }
    return coerce_ref_value(*movie, movie->fields[ordinal].slot, value);
}


/* [GC:] EN: Check a lexical write against the type in its retained activation layout.
 * RU: Проверить запись в лексический слот по типу из удерживаемой раскладки активации. */
FVM_Result check_activation_ref(FVM_Object &domain, unsigned long ordinal, FVM_Value &value)
{
    const FVM_AVM2Movie *movie = fvm_avm2_domain_plan(&domain);
    if (!movie || ordinal >= movie->activation_slots.size())
    {
        return FVM_INVALID_ARGUMENT;
    }
    return coerce_ref_value(*movie, movie->activation_slots[ordinal].slot, value);
}


/* [GC:] EN: Wrap a verified index with primitive coercion or its declaring domain constraint.
 * RU: Обернуть проверенный индекс с приведением примитива или ограничением домена объявления. */
FVM_Result capture_typed_index(FVM_Object &storage, unsigned long index, Type type,
                               const FVM_RefConstraint &constraint, FVM_Value &out)
{
    if (type == AnyType)
    {
        return fvm_capture_index_ref(storage.owner, &storage, index, &out);
    }
    if (type == ClassInstanceType || type == ApplicationClassType)
    {
        return fvm_capture_index_ref(storage.owner, &storage, index, &out, 0, FVM_REF_ANY, &constraint);
    }
    if (type < BooleanType || type > StringType)
    {
        return FVM_INVALID_ARGUMENT;
    }
    static const FVM_RefConvert Conversions[] = {
        convert_slot_ref<BooleanType>, convert_slot_ref<NumberType>, convert_slot_ref<IntType>,
        convert_slot_ref<UIntType>, convert_slot_ref<StringType>
    }; /* Indexed by the primitive type offset from BooleanType. */
    static const FVM_RefKind Kinds[] = {
        FVM_REF_BOOLEAN, FVM_REF_NUMBER, FVM_REF_INT32, FVM_REF_UINT32, FVM_REF_STRING
    }; /* Indexed by the same primitive type offset. */
    return fvm_capture_index_ref(storage.owner, &storage, index, &out,
        Conversions[type - BooleanType], Kinds[type - BooleanType]);
}
}


/* [GC:] EN/RU: See instance.hpp. / См. instance.hpp. */
FVM_Result capture_slot_ref(const FVM_AVM2Movie &movie, FVM_Object &storage,
                            unsigned long index, size_t field, FVM_Value &out)
{
    const FVM_RefConstraint constraint = {check_class_ref, movie.resource, static_cast<unsigned long>(field)};
    return capture_typed_index(storage, index, movie.fields[field].slot.type, constraint, out);
}


/* [GC:] EN/RU: See activation_slots.hpp. / См. activation_slots.hpp. */
FVM_Result capture_activation_index(const FVM_AVM2Movie &movie, FVM_Object &storage,
                                   unsigned long index, size_t slot, FVM_Value &out)
{
    const FVM_RefConstraint constraint = {check_activation_ref, movie.resource, static_cast<unsigned long>(slot)};
    return capture_typed_index(storage, index, movie.activation_slots[slot].slot.type, constraint, out);
}


/* EN/RU: See instance.hpp. / См. instance.hpp. */
FVM_Result coerce_linked(const FVM_AVM2Movie &movie, FVM_Value &value, Type type, size_t klass)
{
    if (type != ClassInstanceType && type != ApplicationClassType)
    {
        return coerce(movie.owner, value, type);
    }
    if (value.type == FVM_VALUE_NULL || value.type == FVM_VALUE_UNDEFINED)
    {
        default_value(type, value);
        return FVM_OK;
    }
    return type == ClassInstanceType && matches_authored_type(movie, value, klass) ?
        FVM_OK : FVM_ERROR;
}


/* [GC:] EN/RU: See instance.hpp. / См. instance.hpp. */
FVM_Result coerce_slot(Script &script, const Slot &slot, FVM_Value &value)
{
    const FVM_Result result = coerce_field_value(script.movie, script.work, slot, value);
    return result == FVM_ERROR ?
        raise_error(script.context, NativeTypeError, "Incompatible value for typed slot", FVM_AVM2_COERCION_ERROR) :
        result;
}
}
