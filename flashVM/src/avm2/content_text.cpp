/* Copyright (c) 2026 bhgv
 * [GC:] EN: Native text edits preserve counted UTF-16, including NULs and
 * unpaired surrogates, while staging allocation before publication.
 * RU: Нативное редактирование сохраняет UTF-16 с длиной, включая NUL и
 * непарные суррогаты; выделение памяти предшествует публикации.
 */
#include "content_text.h"
#include "../core/execution_work_scope.hpp"


namespace
{
/* EN: Query the number of input units; null represents zero units.
 * RU: Запросить число входных единиц; null означает ноль единиц. */
FVM_Result units(const FVM_Value *value, size_t &count)
{
    if (!value)
    {
        return FVM_INVALID_ARGUMENT;
    }
    count = 0;
    return value->type == FVM_VALUE_NULL ? FVM_OK : fvm_value_get_utf16(value, 0, 0, &count);
}


/* EN: Copy exactly the already validated input. An empty value needs no buffer.
 * RU: Скопировать уже проверенный ввод. Пустое значение не требует буфера. */
FVM_Result copy(const FVM_Value *value, unsigned short *dest, size_t count)
{
    if (!count)
    {
        return FVM_OK;
    }
    size_t written = 0;
    const FVM_Result result = fvm_value_get_utf16(value, dest, count, &written);
    return result == FVM_OK && written != count ? FVM_ERROR : result;
}


/* EN: Charge native work before allocating or walking a new text buffer.
 * RU: Учесть нативную работу до выделения памяти или обхода нового буфера. */
FVM_Result charge(FVM_Context *context, size_t count)
{
    FVM_ExecutionWorkScope work(context);
    for (size_t i = 0; i < count; ++i)
    {
        const FVM_Result result = work.step();
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return FVM_OK;
}
}


/* [GC:] EN/RU: See content_text.h. / См. content_text.h. */
extern "C" FVM_Result fvm_fte_replace_text(FVM_Context *context, const FVM_Value *source,
    long begin, long end, const FVM_Value *replacement, FVM_Value *out)
{
    if (!context || !out || begin < 0 || end < begin)
    {
        return FVM_INVALID_ARGUMENT;
    }
    size_t length = 0;
    size_t inserted = 0;
    FVM_Result result = units(source, length);
    if (result == FVM_OK)
    {
        result = units(replacement, inserted);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    if (static_cast<size_t>(end) > length)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const size_t first = static_cast<size_t>(begin);
    const size_t last = static_cast<size_t>(end);
    const size_t retained = length - (last - first);
    if (inserted > static_cast<size_t>(-1) - retained ||
        inserted > static_cast<size_t>(-1) - length)
    {
        return FVM_OUT_OF_MEMORY;
    }
    result = charge(context, length + inserted);
    if (result != FVM_OK)
    {
        return result;
    }
    try
    {
        fvm_detail::vector<unsigned short> before(length);
        fvm_detail::vector<unsigned short> after(retained + inserted);
        result = copy(source, length ? before.begin() : 0, length);
        if (result != FVM_OK)
        {
            return result;
        }
        for (size_t i = 0; i < first; ++i)
        {
            after[i] = before[i];
        }
        result = copy(replacement, inserted ? after.begin() + first : 0, inserted);
        if (result != FVM_OK)
        {
            return result;
        }
        for (size_t i = last; i < length; ++i)
        {
            after[first + inserted + i - last] = before[i];
        }
        FVM_Value value;
        result = fvm_value_string_utf16(context, after.size() ? after.begin() : 0, after.size(), &value);
        if (result == FVM_OK)
        {
            *out = value;
        }
        return result;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
    catch (...)
    {
        return FVM_ERROR;
    }
}


/* [GC:] EN/RU: See content_text.h. / См. content_text.h. */
extern "C" FVM_Result fvm_fte_visible_text(FVM_Context *context, const FVM_Value *raw, FVM_Value *out)
{
    if (!context || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    size_t length = 0;
    FVM_Result result = units(raw, length);
    if (result != FVM_OK)
    {
        return result;
    }
    result = charge(context, length);
    if (result != FVM_OK)
    {
        return result;
    }
    try
    {
        fvm_detail::vector<unsigned short> text(length);
        result = copy(raw, length ? text.begin() : 0, length);
        if (result != FVM_OK)
        {
            return result;
        }
        size_t visible = 0;
        for (size_t i = 0; i < length; ++i)
        {
            if (text[i] != FVM_FTE_GRAPHIC_ELEMENT)
            {
                text[visible++] = text[i];
            }
        }
        if (visible == length)
        {
            *out = *raw;
            return FVM_OK;
        }
        FVM_Value value;
        result = fvm_value_string_utf16(context, visible ? text.begin() : 0, visible, &value);
        if (result == FVM_OK)
        {
            *out = value;
        }
        return result;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
    catch (...)
    {
        return FVM_ERROR;
    }
}
