/* Copyright (c) 2026 bhgv
 * EN: Budgeted UTF-16 mapping and shared Unicode word/grapheme classification.
 * RU: Сопоставление UTF-16 с учётом бюджета и общие границы слов/графем.
 */
#include "fte_unicode_boundaries.hpp"
#include "flashvm/font.h"
#include "../core/execution_work_scope.hpp"
#include "../core/string_internal.hpp"


/* EN/RU: Contract in fte_unicode_boundaries.hpp. / Контракт в fte_unicode_boundaries.hpp. */
FVM_Result fvm_fte_classify_boundaries(const FVM_Value &text, const char *language,
    FVM_ExecutionWorkScope &work, fvm_detail::vector<size_t> &units,
    fvm_detail::vector<char> &words, fvm_detail::vector<char> &graphemes)
{
    const size_t size = fvm_value_string_size(&text);
    if (text.type != FVM_VALUE_STRING || !text.string || !size ||
        size > FVM_FTE_BOUNDARY_MAX_BYTES)
    {
        return FVM_UNSUPPORTED;
    }
    units.resize(size + 1);
    for (size_t i = 0; i <= size; ++i)
    {
        units[i] = FVM_FTE_NO_BOUNDARY;
    }
    words.resize(size);
    graphemes.resize(size);
    size_t at = 0;
    size_t index = 0;
    size_t scalars = 0;
    while (at < size)
    {
        FVM_Result status = work.step();
        if (status != FVM_OK)
        {
            return status;
        }
        if (++scalars > FVM_FTE_BOUNDARY_MAX_SCALARS)
        {
            return FVM_UNSUPPORTED;
        }
        units[at] = index;
        unsigned long cp = 0;
        status = fvm_string_read(text.string, size, at, cp);
        if (status != FVM_OK)
        {
            return status;
        }
        if (cp >= 0xD800UL && cp <= 0xDFFFUL)
        {
            return FVM_UNSUPPORTED;
        }
        index += cp >= 0x10000UL ? 2 : 1;
    }
    units[size] = index;
    return fvm_text_breaks(text.string, size, language, 0, words.begin(), graphemes.begin());
}
