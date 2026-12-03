/* Copyright (c) 2026 bhgv
 * EN: Interpret Flash restrict syntax and mask a display buffer without changing its logical text.
 * RU: Разбор синтаксиса Flash restrict и маскировка отрисовки без изменения исходного текста.
 */
#include "text_input_policy.hpp"
#include "text_constants.h"
#include "flashvm/utf8.h"

namespace
{


/* EN: Read a pattern token. Only escaped dash, caret and backslash are quoted.
 * RU: Прочитать символ шаблона. Экранируются дефис, каретка и обратная косая черта. */
bool token(const char *pattern, size_t size, size_t &position, unsigned long &scalar, bool &quoted)
{
    quoted = false;
    if (fvm_utf8_read(pattern, size, &position, &scalar) != FVM_UTF8_OK)
    {
        return false;
    }
    if (scalar == '\\' && position < size &&
        (pattern[position] == '\\' || pattern[position] == '-' || pattern[position] == '^'))
    {
        quoted = true;
        scalar = (unsigned char)pattern[position++];
    }
    return true;
}
}


/* EN/RU: See text_input_policy.hpp. / См. text_input_policy.hpp. */
FVM_Result FVM_TextInputRestriction::read(const FVM_Value &value, FVM_ExecutionWorkScope &work)
{
    ranges_.clear();
    fallback_ = value.type == FVM_VALUE_NULL || value.type == FVM_VALUE_UNDEFINED;
    if (fallback_)
    {
        return FVM_OK;
    }
    if (value.type != FVM_VALUE_STRING || fvm_value_string_size(&value) > FVM_TEXT_FIELD_MAX_BYTES)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const size_t size = fvm_value_string_size(&value);
    fallback_ = size && value.string[0] == '^';
    bool include = true;
    for (size_t position = 0; position < size;)
    {
        const FVM_Result charged = work.step();
        if (charged != FVM_OK)
        {
            return charged;
        }
        bool quoted = false;
        unsigned long start = 0;
        if (!token(value.string, size, position, start, quoted))
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (!quoted && start == '^')
        {
            include = !include;
            continue;
        }
        unsigned long end = start;
        if (position + 1 < size && value.string[position] == '-' && value.string[position + 1] != '^')
        {
            ++position;
            if (!token(value.string, size, position, end, quoted))
            {
                return FVM_INVALID_ARGUMENT;
            }
        }
        if (start <= end)
        {
            const Range range = {start, end, include};
            ranges_.push_back(range);
        }
    }
    return FVM_OK;
}


/* EN/RU: See text_input_policy.hpp. / См. text_input_policy.hpp. */
FVM_Result FVM_TextInputRestriction::allows(unsigned long scalar, FVM_ExecutionWorkScope &work, bool &allowed) const
{
    allowed = fallback_;
    for (size_t i = ranges_.size(); i; --i)
    {
        const FVM_Result charged = work.step();
        if (charged != FVM_OK)
        {
            return charged;
        }
        const Range &range = ranges_[i - 1];
        if (scalar >= range.first && scalar <= range.last)
        {
            allowed = range.include;
            break;
        }
    }
    return FVM_OK;
}


/* EN/RU: See text_input_policy.hpp. / См. text_input_policy.hpp. */
FVM_Result fvm_textfield_mask(const char *text, size_t size, fvm_detail::vector<char> &masked)
{
    for (size_t position = 0; position < size;)
    {
        unsigned long scalar = 0;
        if (fvm_utf8_read(text, size, &position, &scalar) != FVM_UTF8_OK)
        {
            return FVM_INVALID_ARGUMENT;
        }
        masked.push_back(scalar == '\r' || scalar == '\n' ? (char)scalar : FVM_TEXT_FIELD_PASSWORD_GLYPH);
    }
    return FVM_OK;
}
