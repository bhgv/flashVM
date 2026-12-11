/* Copyright (c) 2026 bhgv
 * EN: Execute PCRE2 without its own JIT and charge FlashVM's work budget.
 * RU: Исполнять PCRE2 без её JIT и учитывать работу в бюджете FlashVM.
 */
#include "regexp.hpp"
#include "../core/execution_work_scope.hpp"
#include "../core/unicode_constants.h"

#define FVM_REGEXP_MAX_DEPTH 256U /* Bound the interpreter's match frame nesting. */
#define FVM_REGEXP_MAX_HEAP_KIB 4096U /* Bound internal backtracking heap per match. */
#define FVM_REGEXP_MATCH_LIMIT 1000000U /* Upper bound even when the host sets unlimited work. */

namespace fvm_avm2
{
namespace
{


/* EN: Abort matching immediately on a consumed quota or cancellation.
 * RU: Прервать поиск при исчерпании бюджета либо отмене выполнения. */
int charge(pcre2_callout_block *, void *data)
{
    FVM_ExecutionWorkScope &work = *static_cast<FVM_ExecutionWorkScope *>(data);
    return work.step() == FVM_OK ? 0 : PCRE2_ERROR_CALLOUT;
}


/* EN: Classify surrogate units for validation and empty-match progress.
 * RU: Распознать суррогаты для проверки текста и продвижения пустых совпадений. */
bool high(unsigned int value)
{
    return value >= FVM_UTF16_HIGH_SURROGATE_BASE && value <= FVM_UTF16_HIGH_SURROGATE_MAX;
}


/* EN: Test whether value is in the low surrogate range.
 * RU: Проверить принадлежность value диапазону младших суррогатов. */
bool low(unsigned int value)
{
    return value >= FVM_UTF16_LOW_SURROGATE_BASE && value <= FVM_UTF16_LOW_SURROGATE_MAX;
}
}


/* EN: Start without compiled code. / RU: Начать без скомпилированного кода. */
RegexPattern::RegexPattern() : code(0), options(0), global(false)
{
}


/* EN: Free the compiled expression. / RU: Освободить скомпилированное выражение. */
RegexPattern::~RegexPattern()
{
    pcre2_code_free(code);
}


/* EN/RU: See regexp.hpp. / См. regexp.hpp. */
pcre2_code *RegexPattern::compile(bool invalid_subject, int &error) const
{
    PCRE2_SIZE offset;
    const uint32_t semantics = PCRE2_AUTO_CALLOUT | PCRE2_ALT_BSUX | PCRE2_MATCH_UNSET_BACKREF |
        PCRE2_ALLOW_EMPTY_CLASS | PCRE2_UTF | PCRE2_NEVER_UCP;
    return pcre2_compile(source.begin(), source.size() - 1,
        options | semantics | (invalid_subject ? PCRE2_MATCH_INVALID_UTF : 0), &error, &offset, 0);
}


/* EN: Advance by one Unicode character while retaining the UTF-16 position.
 * RU: Продвинуться на один символ Unicode, сохраняя позицию в UTF-16. */
size_t regexp_advance(const Units &units, size_t position)
{
    return position + 1 + (position + 1 < units.size() && high(units[position]) && low(units[position + 1]) ? 1 : 0);
}


/* EN: Borrow pattern and work; allocate matching storage on prepare.
 * RU: Заимствовать pattern и work, выделить память в prepare. */
RegexMatcher::RegexMatcher(const RegexPattern &pattern, FVM_ExecutionWorkScope &work)
    : pattern_(pattern), work_(work), data_(0), context_(0), fallback_(0), captures_(0), written_(0)
{
}


/* EN: Release per-invocation PCRE2 storage. / RU: Освободить память вызова PCRE2. */
RegexMatcher::~RegexMatcher()
{
    pcre2_match_data_free(data_);
    pcre2_match_context_free(context_);
    pcre2_code_free(fallback_);
}


/* EN/RU: See regexp.hpp. / См. regexp.hpp. */
FVM_Result RegexMatcher::prepare(const Units &subject, size_t available)
{
    if (subject.size() > available / sizeof(PCRE2_UCHAR))
    {
        return FVM_OUT_OF_MEMORY;
    }
    text_.reserve(subject.size());
    bool valid = true;
    for (size_t i = 0; i < subject.size(); ++i)
    {
        const FVM_Result status = work_.step();
        if (status != FVM_OK)
        {
            return status;
        }
        text_.push_back(static_cast<PCRE2_UCHAR>(subject[i]));
        if ((high(subject[i]) && (i + 1 == subject.size() || !low(subject[i + 1]))) ||
            (low(subject[i]) && (!i || !high(subject[i - 1]))))
        {
            valid = false;
        }
    }
    if (!valid)
    {
        int error;
        fallback_ = pattern_.compile(true, error);
        if (!fallback_)
        {
            return error == PCRE2_ERROR_HEAP_FAILED ? FVM_OUT_OF_MEMORY : FVM_ERROR;
        }
    }
    data_ = pcre2_match_data_create_from_pattern(fallback_ ? fallback_ : pattern_.code, 0);
    context_ = pcre2_match_context_create(0);
    if (!data_ || !context_)
    {
        return FVM_OUT_OF_MEMORY;
    }
    captures_ = pcre2_get_ovector_count(data_);
    pcre2_set_callout(context_, charge, &work_);
    pcre2_set_depth_limit(context_, FVM_REGEXP_MAX_DEPTH);
    pcre2_set_match_limit(context_, FVM_REGEXP_MATCH_LIMIT);
    pcre2_set_heap_limit(context_, FVM_REGEXP_MAX_HEAP_KIB);
    return FVM_OK;
}


/* EN/RU: See regexp.hpp. / См. regexp.hpp. */
FVM_Result RegexMatcher::next(size_t offset, bool &found)
{
    written_ = 0;
    found = false;
    if (offset > text_.size())
    {
        return FVM_OK;
    }
    const FVM_Result status = work_.step();
    if (status != FVM_OK)
    {
        return status;
    }
    if (offset > 0 && offset < text_.size() && low(text_[offset]) && high(text_[offset - 1]))
    {
        ++offset;
    }
    const PCRE2_UCHAR empty = 0;
    const uint32_t flags = PCRE2_NO_JIT | (fallback_ ? 0 : PCRE2_NO_UTF_CHECK);
    const int result = pcre2_match(fallback_ ? fallback_ : pattern_.code, text_.empty() ? &empty : text_.begin(),
        text_.size(), offset, flags, data_, context_);
    found = result > 0;
    if (found)
    {
        written_ = static_cast<size_t>(result);
    }
    if (found || result == PCRE2_ERROR_NOMATCH)
    {
        return FVM_OK;
    }
    return result == PCRE2_ERROR_NOMEMORY || result == PCRE2_ERROR_HEAPLIMIT ? FVM_OUT_OF_MEMORY : FVM_ERROR;
}


/* EN/RU: See regexp.hpp. / См. regexp.hpp. */
size_t RegexMatcher::count() const
{
    return captures_;
}


/* EN/RU: See regexp.hpp. / См. regexp.hpp. */
bool RegexMatcher::span(size_t capture, size_t &begin, size_t &end) const
{
    if (capture >= written_)
    {
        return false;
    }
    const PCRE2_SIZE *positions = pcre2_get_ovector_pointer(data_);
    begin = positions[capture * 2];
    end = positions[capture * 2 + 1];
    return begin <= end && end <= text_.size();
}
}
