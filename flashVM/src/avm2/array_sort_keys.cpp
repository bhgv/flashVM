/* Copyright (c) 2026 bhgv
 * [GC:] EN: Resolve AVM2 sort options and compare rooted values and public fields.
 * RU: Разрешать параметры сортировки AVM2 и сравнивать удерживаемые значения и поля.
 */
#include "array_sort.hpp"
#include "abc_ids.h"
#include "array_sort_flags.h"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "native_lease_call.hpp"
#include "../core/numeric_words.hpp"
#include "../standard/string_order.hpp"
#include "../standard/string_state.hpp"

namespace fvm_avm2
{


/* EN/RU: See array_sort.hpp. / См. array_sort.hpp. */
FVM_Result ArrayOrder::option_mask(FVM_Value value, unsigned long &out)
{
    const FVM_Result status = frame_.coerce_operand(value, IntType, FVM_AVM2_NO_CLASS);
    if (status == FVM_OK)
    {
        out = fvm_numeric_word(value.number);
    }
    return status;
}


/* EN/RU: See array_sort.hpp. / См. array_sort.hpp. */
FVM_Result ArrayOrder::read_options(size_t count, const FVM_Value *args)
{
    FVM_Context *context = frame_.script_.context;
    if (by_fields_)
    {
        if (!count)
        {
            return raise_error(context, NativeArgumentError, "Array.sortOn requires field names",
                FVM_AVM2_ARGUMENT_COUNT_ERROR);
        }
        FVM_Value options;
        fvm_value_number(&options, 0);
        return read_fields(args[0], count > 1 ? args[1] : options);
    }
    if (!count)
    {
        return FVM_OK;
    }
    if (args[0].type == FVM_VALUE_NUMBER)
    {
        return option_mask(args[0], flags_);
    }
    if (args[0].type != FVM_VALUE_OBJECT || !args[0].object ||
        args[0].object->owner != context || (args[0].object->resource_kind != FVM_RESOURCE_AVM2_FUNCTION &&
        !fvm_native_lease_function(args[0].object)))
    {
        return raise_error(context, NativeTypeError, "Array.sort expects a Function or Number",
            FVM_AVM2_COERCION_ERROR);
    }
    callback_ = args[0];
    if (count < 2)
    {
        return FVM_OK;
    }
    if (args[1].type != FVM_VALUE_NUMBER)
    {
        return raise_error(context, NativeTypeError, "Array.sort comparator flags must be a Number",
            FVM_AVM2_COERCION_ERROR);
    }
    return option_mask(args[1], flags_);
}


/* EN/RU: See array_sort.hpp. / См. array_sort.hpp. */
FVM_Result ArrayOrder::read_fields(const FVM_Value &names, const FVM_Value &options)
{
    FVM_Context *context = frame_.script_.context;
    const bool multiple = array_receiver(context, names);
    if (!multiple && names.type != FVM_VALUE_STRING)
    {
        return FVM_OK;
    }
    unsigned long count = 1;
    if (multiple)
    {
        const FVM_Result status = frame_.array_scan_length(names, count);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    if (!count)
    {
        return FVM_OK;
    }
    const size_t name_bytes = sizeof(FVM_Value) + sizeof(unsigned long);
    if (count > frame_.available_ / name_bytes)
    {
        return FVM_OUT_OF_MEMORY;
    }
    frame_.available_ -= count * name_bytes;
    names_.resize(count);
    options_.resize(count);
    for (unsigned long i = 0; i < count; ++i)
    {
        FVM_Result status = frame_.script_.work.step();
        if (status == FVM_OK && multiple)
        {
            status = frame_.array_scan_element(names, i, names_[i]);
        }
        if (status != FVM_OK)
        {
            return status;
        }
        if (multiple)
        {
            status = frame_.coerce_operand(names_[i], StringType, FVM_AVM2_NO_CLASS, true);
            if (status != FVM_OK)
            {
                return status;
            }
        }
        else
        {
            names_[i] = names;
        }
    }

    if (!multiple || !array_receiver(context, options))
    {
        const FVM_Result status = option_mask(options, flags_);
        if (status != FVM_OK)
        {
            return status;
        }
        for (size_t i = 0; i < count; ++i)
        {
            options_[i] = flags_;
        }
        return FVM_OK;
    }
    unsigned long count_options;
    FVM_Result status = frame_.array_scan_length(options, count_options);
    if (status != FVM_OK || count_options != count)
    {
        return status;
    }
    for (unsigned long i = 0; i < count; ++i)
    {
        status = frame_.script_.work.step();
        if (status == FVM_OK)
        {
            status = frame_.array_scan_element(options, i, pair_[0]);
        }
        if (status == FVM_OK)
        {
            status = option_mask(pair_[0], options_[i]);
        }
        if (status != FVM_OK)
        {
            return status;
        }
    }
    flags_ = options_[0];
    return FVM_OK;
}


/* EN/RU: See array_sort.hpp. / См. array_sort.hpp. */
FVM_Result ArrayOrder::read_field(const FVM_Value &item, const FVM_Value &key, FVM_Value &out)
{
    const FVM_Result status = frame_.access_late(item, key, 0, out);
    if (status == FVM_NOT_FOUND)
    {
        fvm_value_undefined(&out);
        return FVM_OK;
    }
    return status;
}


/* EN/RU: See array_sort.hpp. / См. array_sort.hpp. */
FVM_Result ArrayOrder::compare_pair(unsigned long options, int &sign)
{
    const bool numeric = (options & FVM_AVM2_ARRAY_NUMERIC) != 0;
    const bool fold = !numeric && (options & FVM_AVM2_ARRAY_CASE_INSENSITIVE) != 0;
    for (size_t i = 0; i < pair_.size(); ++i)
    {
        FVM_Result status = frame_.coerce_operand(pair_[i], numeric ? NumberType : StringType,
                                                 FVM_AVM2_NO_CLASS, !numeric);
        if (status == FVM_OK && fold)
        {
            status = fvm_string_case(frame_.script_.context, pair_[i], &pair_[i], false);
        }
        if (status != FVM_OK)
        {
            return status;
        }
    }
    if (!numeric)
    {
        const FVM_Result status = fvm_string_order(pair_[0], pair_[1], sign);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    else
    {
        const double left = pair_[0].number;
        const double right = pair_[1].number;
        const bool left_nan = left != left;
        const bool right_nan = right != right;
        sign = left_nan != right_nan ? (left_nan ? 1 : -1) : left < right ? -1 : left > right ? 1 : 0;
    }
    if (options & FVM_AVM2_ARRAY_DESCENDING)
    {
        sign = -sign;
    }
    return FVM_OK;
}


/* EN/RU: See array_sort.hpp. / См. array_sort.hpp. */
FVM_Result ArrayOrder::compare_field(const FVM_Value &left, const FVM_Value &right, size_t index, int &sign)
{
    FVM_Result status = frame_.script_.work.step();
    if (status == FVM_OK)
    {
        status = read_field(left, names_[index], pair_[0]);
    }
    if (status == FVM_OK)
    {
        status = read_field(right, names_[index], pair_[1]);
    }
    if (status != FVM_OK)
    {
        return status;
    }
    const bool left_defined = pair_[0].type != FVM_VALUE_UNDEFINED;
    const bool right_defined = pair_[1].type != FVM_VALUE_UNDEFINED;
    if (left_defined && right_defined)
    {
        return compare_pair(options_[index], sign);
    }
    if (left_defined != right_defined)
    {
        sign = left_defined ? -1 : 1;
    }
    else
    {
        int left_present, right_present;
        status = frame_.has_public_member(left, names_[index], left_present);
        if (status == FVM_OK)
        {
            status = frame_.has_public_member(right, names_[index], right_present);
        }
        if (status != FVM_OK)
        {
            return status;
        }
        sign = right_present - left_present;
    }
    if (options_[index] & FVM_AVM2_ARRAY_DESCENDING)
    {
        sign = -sign;
    }
    return FVM_OK;
}


/* EN/RU: See array_sort.hpp. / См. array_sort.hpp. */
FVM_Result ArrayOrder::compare(size_t left, size_t right, int &sign)
{
    sign = 0;
    if (kinds_[left] != kinds_[right])
    {
        sign = kinds_[left] < kinds_[right] ? -1 : 1;
        return FVM_OK;
    }
    if (kinds_[left] != DefinedItem)
    {
        return FVM_OK;
    }
    if (callback_.type != FVM_VALUE_UNDEFINED)
    {
        const FVM_Value arguments[] = {values_[left], values_[right]};
        FVM_Result status = frame_.call_value(callback_, receiver_, 2, arguments, pair_[0]);
        if (status == FVM_OK)
        {
            status = frame_.coerce_operand(pair_[0], NumberType, FVM_AVM2_NO_CLASS);
        }
        if (status == FVM_OK)
        {
            // EN: SWF 9 takes the sign after truncation toward zero.
            // RU: SWF 9 определяет знак после усечения к нулю.
            const double value = pair_[0].number;
            sign = value >= 1 ? 1 : value <= -1 ? -1 : 0;
            if (flags_ & FVM_AVM2_ARRAY_DESCENDING)
            {
                sign = -sign;
            }
        }
        return status;
    }
    if (!by_fields_ || !keys_.empty())
    {
        pair_[0] = by_fields_ ? keys_[left] : values_[left];
        pair_[1] = by_fields_ ? keys_[right] : values_[right];
        return compare_pair(by_fields_ ? options_[0] : flags_, sign);
    }
    for (size_t i = 0; i < names_.size(); ++i)
    {
        const FVM_Result status = compare_field(values_[left], values_[right], i, sign);
        if (status != FVM_OK || sign)
        {
            return status;
        }
    }
    return FVM_OK;
}
}
