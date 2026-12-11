/* Copyright (c) 2026 bhgv
 * [GC:] EN: Capture array values, merge indices, and publish an AVM2 sort result.
 * RU: Снимать значения массива, сливать индексы и публиковать результат сортировки AVM2.
 */
#include "array_sort.hpp"
#include "abc_ids.h"
#include "array_sort_flags.h"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "../core/object_root_scope.hpp"
#include "../standard/base_state.hpp"
#include "../standard/movieclip_storage.hpp"
#include "flashvm/table.h"

namespace fvm_avm2
{


/* EN/RU: See array_sort.hpp. / См. array_sort.hpp. */
ArrayOrder::ArrayOrder(Activation &frame, const FVM_Value &receiver, bool fields)
    : frame_(frame), receiver_(receiver), by_fields_(fields), available_at_entry_(frame.available_), flags_(0), pair_(2)
{
    fvm_value_undefined(&callback_);
    fvm_value_undefined(&pair_[0]);
    fvm_value_undefined(&pair_[1]);
}


/* EN/RU: See array_sort.hpp. / См. array_sort.hpp. */
ArrayOrder::~ArrayOrder()
{
    frame_.available_ = available_at_entry_;
}


/* EN/RU: See array_sort.hpp. / См. array_sort.hpp. */
FVM_Result ArrayOrder::capture(unsigned long length)
{
    const bool cached_field = names_.size() == 1;
    const size_t entry_bytes = sizeof(FVM_Value) + (cached_field ? sizeof(FVM_Value) : 0) +
        sizeof(ItemKind) + 2 * sizeof(size_t);
    if (length > frame_.available_ / entry_bytes)
    {
        return FVM_OUT_OF_MEMORY;
    }
    frame_.available_ -= length * entry_bytes;

    values_.resize(length);
    kinds_.resize(length);
    order_.resize(length);
    if (cached_field)
    {
        keys_.resize(length);
    }
    for (unsigned long end = length; end > 0; --end)
    {
        const unsigned long i = end - 1;
        FVM_Result status = frame_.script_.work.step();
        if (status != FVM_OK)
        {
            return status;
        }
        order_[i] = i;
        status = frame_.array_scan_element(receiver_, i, values_[i]);
        if (status != FVM_OK)
        {
            return status;
        }
        const FVM_Value &element = values_[i];
        if (cached_field && element.type == FVM_VALUE_OBJECT)
        {
            status = read_field(element, names_[0], keys_[i]);
        }
        if (!by_fields_ && (flags_ & FVM_AVM2_ARRAY_NUMERIC) &&
            callback_.type == FVM_VALUE_UNDEFINED && element.type != FVM_VALUE_NUMBER)
        {
            FVM_Value number = element;
            status = frame_.coerce_operand(number, NumberType, FVM_AVM2_NO_CLASS);
            if (status == FVM_OK && number.number != number.number)
            {
                status = raise_error(frame_.script_.context, NativeTypeError,
                    "Array.NUMERIC requires values convertible to Number", FVM_AVM2_COERCION_ERROR);
            }
        }
        if (status != FVM_OK)
        {
            return status;
        }
        kinds_[i] = DefinedItem;
        if (element.type == FVM_VALUE_UNDEFINED)
        {
            FVM_Value name;
            fvm_value_number(&name, i);
            status = frame_.coerce_operand(name, StringType, FVM_AVM2_NO_CLASS, true);
            int present = 0;
            if (status == FVM_OK)
            {
                status = frame_.has_public_member(receiver_, name, present);
            }
            if (status != FVM_OK)
            {
                return status;
            }
            kinds_[i] = present ? UnorderedItem : MissingItem;
        }
        else if (by_fields_ && element.type != FVM_VALUE_OBJECT)
        {
            kinds_[i] = UnorderedItem;
        }
    }
    return FVM_OK;
}


/* EN/RU: See array_sort.hpp. / См. array_sort.hpp. */
FVM_Result ArrayOrder::merge()
{
    const size_t length = order_.size();
    fvm_detail::vector<size_t> buffer(length);
    for (size_t width = 1; width < length; width = width > length / 2 ? length : width * 2)
    {
        for (size_t first = 0; first < length;)
        {
            const size_t middle = length - first < width ? length : first + width;
            const size_t end = length - middle < width ? length : middle + width;
            size_t left = first;
            size_t right = middle;
            for (size_t write = first; write < end; ++write)
            {
                FVM_Result status = frame_.script_.work.step();
                int sign = 0;
                if (status == FVM_OK && left < middle && right < end)
                {
                    status = compare(order_[left], order_[right], sign);
                }
                if (status != FVM_OK)
                {
                    return status;
                }
                if (right == end || (left < middle && sign <= 0))
                {
                    buffer[write] = order_[left++];
                }
                else
                {
                    buffer[write] = order_[right++];
                }
            }
            first = end;
        }
        order_.swap(buffer);
    }
    return FVM_OK;
}


/* EN/RU: See array_sort.hpp. / См. array_sort.hpp. */
FVM_Result ArrayOrder::check_unique(bool &duplicate)
{
    duplicate = false;
    for (size_t i = 1; i < order_.size(); ++i)
    {
        int sign = 0;
        FVM_Result status = frame_.script_.work.step();
        if (status == FVM_OK)
        {
            status = compare(order_[i - 1], order_[i], sign);
        }
        if (status != FVM_OK)
        {
            return status;
        }
        if (!sign)
        {
            duplicate = true;
            return FVM_OK;
        }
    }
    return FVM_OK;
}


/* EN/RU: See array_sort.hpp. / См. array_sort.hpp. */
FVM_Result ArrayOrder::publish(FVM_Value &out)
{
    FVM_Context *context = frame_.script_.context;
    const bool indices = (flags_ & FVM_AVM2_ARRAY_RETURN_INDICES) != 0;
    const bool native = array_receiver(context, receiver_);
    FVM_Object *result = 0;
    if (indices)
    {
        const FVM_Result status = fvm_array_create_like(context, 0, static_cast<unsigned long>(order_.size()), &result, true);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    FVM_ObjectRootScope retained(context, result);
    // EN: Charge the full write range before the first change to the receiver.
    // RU: Учесть все записи до первого изменения получателя.
    for (size_t i = 0; i < order_.size(); ++i)
    {
        const FVM_Result status = frame_.script_.work.step();
        if (status != FVM_OK)
        {
            return status;
        }
    }
    for (size_t i = 0; i < order_.size(); ++i)
    {
        const size_t source = order_[i];
        FVM_Result status;
        FVM_Value key;
        fvm_value_number(&key, i);
        if (indices)
        {
            fvm_value_number(&key, source);
            status = fvm_array_store_own(context, result, static_cast<unsigned long>(i), key);
        }
        else if (kinds_[source] == MissingItem)
        {
            status = frame_.coerce_operand(key, StringType, FVM_AVM2_NO_CLASS, true);
            if (status == FVM_OK)
            {
                FVM_Value deleted;
                status = frame_.remove_property(receiver_, key, 0, deleted);
            }
        }
        else if (native)
        {
            status = fvm_table_set_index(context, receiver_.object, static_cast<unsigned long>(i), &values_[source]);
        }
        else
        {
            FVM_Value unused;
            status = frame_.access_late(receiver_, key, &values_[source], unused);
        }
        if (status != FVM_OK)
        {
            return status;
        }
    }
    out = indices ? fvm_movieclip_storage::object(result) : receiver_;
    return FVM_OK;
}


/* EN/RU: See array_sort.hpp. / См. array_sort.hpp. */
FVM_Result ArrayOrder::run(size_t count, const FVM_Value *args, FVM_Value &out)
{
    if (receiver_.type != FVM_VALUE_OBJECT)
    {
        fvm_value_undefined(&out);
        return FVM_OK;
    }
    const size_t pair_bytes = pair_.size() * sizeof(FVM_Value);
    if (pair_bytes > frame_.available_)
    {
        return FVM_OUT_OF_MEMORY;
    }
    frame_.available_ -= pair_bytes;
    FVM_Context *context = frame_.script_.context;
    FVM_ValueVectorRootScope names(context, names_);
    FVM_ValueVectorRootScope values(context, values_);
    FVM_ValueVectorRootScope keys(context, keys_);
    FVM_ValueVectorRootScope pair(context, pair_);
    FVM_Result status = read_options(count, args);
    unsigned long length = 0;
    if (status == FVM_OK)
    {
        status = frame_.array_scan_length(receiver_, length);
    }
    if (status != FVM_OK || !length)
    {
        out = receiver_;
        return status;
    }
    status = capture(length);
    if (status == FVM_OK)
    {
        status = merge();
    }
    bool duplicate = false;
    if (status == FVM_OK && (flags_ & FVM_AVM2_ARRAY_UNIQUE_SORT))
    {
        status = check_unique(duplicate);
    }
    if (status != FVM_OK)
    {
        return status;
    }
    if (duplicate)
    {
        fvm_value_number(&out, 0);
        return FVM_OK;
    }
    return publish(out);
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::sort_array(const FVM_Value &receiver, bool fields, size_t count,
                                   const FVM_Value *args, FVM_Value &out)
{
    ArrayOrder ordering(*this, receiver, fields);
    return ordering.run(count, args, out);
}
}
