/* Copyright (c) 2026 bhgv
 * [GC:] EN: Keep dense VM value storage and its reference versions in sync.
 * RU: Поддерживать согласованность плотных значений VM и версий его ссылок.
 */
#include "value_buffer.hpp"

/* [GC:] EN/RU: See value_buffer.hpp. / См. value_buffer.hpp. */
void FVM_GCValueBuffer::set_number(size_t index, double number)
{
    FVM_Value value;
    fvm_value_number(&value, number);
    set(index, value);
}


/* [GC:] EN/RU: See value_buffer.hpp. / См. value_buffer.hpp. */
FVM_Result FVM_GCValueBuffer::set_string(size_t index, const char *text)
{
    FVM_Value value;
    const FVM_Result status = fvm_value_string(&value, text);
    if (status == FVM_OK)
    {
        set(index, value);
    }
    return status;
}


/* [GC:] EN/RU: See value_buffer.hpp. / См. value_buffer.hpp. */
void FVM_GCValueBuffer::resize(size_t count)
{
    if (losses_ && object_slots_ && count < values_.size())
    {
        if (!count)
        {
            fvm_gc_add_loss(*losses_, object_slots_);
            object_slots_ = 0;
        }
        else
        {
            for (size_t i = count; i < values_.size(); ++i)
            {
                if (fvm_gc_object_slot(values_[i]))
                {
                    fvm_gc_note_loss(*losses_, values_[i], 0);
                    --object_slots_;
                }
            }
        }
    }
    if (references_.has_references() && count < values_.size())
    {
        if (!count)
        {
            references_.clear();
        }
        else
        {
            const FVM_GCReferences empty = {0, 0, 0};
            for (size_t i = count; i < values_.size(); ++i)
            {
                if (fvm_gc_has_reference(values_[i]))
                {
                    references_.store(i, empty);
                }
            }
        }
    }
    values_.resize(count);
}


/* [GC:] EN/RU: See value_buffer.hpp. / См. value_buffer.hpp. */
void FVM_GCValueBuffer::move(size_t source, size_t count, size_t target)
{
    if (!count || source == target)
    {
        return;
    }
    if (source < target)
    {
        for (size_t i = count; i; --i)
        {
            set(target + i - 1, values_[source + i - 1]);
        }
    }
    else
    {
        for (size_t i = 0; i < count; ++i)
        {
            set(target + i, values_[source + i]);
        }
    }
}


/* [GC:] EN/RU: See value_buffer.hpp. / См. value_buffer.hpp. */
void FVM_GCValueBuffer::reverse()
{
    const size_t count = values_.size();
    for (size_t i = 0; i < count / 2; ++i)
    {
        const size_t other = count - i - 1;
        const FVM_Value value = values_[i];
        fvm_gc_store_ref(references_, i, values_[i], values_[other]);
        fvm_gc_store_ref(references_, other, values_[other], value);
    }
}


/* [GC:] EN/RU: See value_buffer.hpp. / См. value_buffer.hpp. */
void FVM_GCValueBuffer::replace_numbers(fvm_detail::vector<FVM_Value> &values)
{
    if (losses_)
    {
        fvm_gc_add_loss(*losses_, object_slots_);
        object_slots_ = 0;
    }
    references_.clear();
    values_.swap(values);
}


/* [GC:] EN/RU: See value_buffer.hpp. / См. value_buffer.hpp. */
double *FVM_GCValueBuffer::number_at(size_t index)
{
    if (index >= values_.size())
    {
        return 0;
    }
    FVM_Value &value = values_[index];
    return value.type == FVM_VALUE_NUMBER && !value.metatable ? &value.number : 0;
}
