/* Copyright (c) 2026 bhgv
 * [GC:] EN: Connect owner-local AS3 RegExp objects and String methods to PCRE2-16.
 * RU: Связать объекты RegExp AS3 и методы String с локальным PCRE2-16.
 */
#ifndef FVM_AVM2_REGEXP_HPP
#define FVM_AVM2_REGEXP_HPP
#include "string_ranges.hpp"

#define PCRE2_CODE_UNIT_WIDTH 16 /* The AVM2 matcher uses counted UTF-16 code units. */
#define PCRE2_STATIC /* Link to the bundled static interpreter. */
#include "../../external/pcre2/upstream/pcre2.h.generic"

class FVM_ExecutionWorkScope; /* Shared budget of the current FlashVM execution. */

namespace fvm_avm2
{
class Activation; /* Rooted call frame for AVM2 methods. */


/* EN: Own compiled code and its standard option flags.
 * RU: Владеть скомпилированным выражением и его флагами. */
struct RegexPattern
{
    pcre2_code *code; /* Owner-local compiled pattern with no JIT mapping. */
    uint32_t options; /* PCRE2 compile flags corresponding to AS3 i, m, s and x. */
    bool global;      /* Whether AS3 g applies to exec, match and replace. */
    fvm_detail::vector<PCRE2_UCHAR> source; /* Copy used for the invalid-subject fallback compiler. */

    RegexPattern();
    ~RegexPattern();

    /* EN: Compile source. The optional fallback treats lone subject surrogates as boundaries.
     * RU: Скомпилировать source. Запасной режим считает одиночные суррогаты границами текста. */
    pcre2_code *compile(bool invalid_subject, int &error) const;

  private:
    RegexPattern(const RegexPattern &);
    RegexPattern &operator=(const RegexPattern &);
};


/* EN: Query the exact native resource, or return null.
 * RU: Найти точный нативный ресурс либо вернуть ноль. */
RegexPattern *regex_pattern(FVM_Context *context, const FVM_Value &value);


/* EN: Read a RegExp property or report NOT_FOUND. The source remains rooted by receiver.
 * RU: Прочитать свойство RegExp либо вернуть NOT_FOUND. Источник удерживает receiver. */
FVM_Result read_regexp(FVM_Context *context, const FVM_Value &receiver, const FVM_Value &key, FVM_Value &out);
size_t regexp_arity(const FVM_Value &key);
FVM_Result format_regexp(Script &script, const FVM_Value &receiver, FVM_Value &out);
size_t regexp_advance(const Units &units, size_t position);


/* EN: One original subject and its reusable match scratch. No state is shared.
 * RU: Один исходный текст и переиспользуемые данные поиска. Состояние локально. */
class RegexMatcher
{
    const RegexPattern &pattern_;        /* Borrowed from a rooted or stack-owned pattern. */
    FVM_ExecutionWorkScope &work_;       /* AVM2 budget charged from each PCRE2 callout. */
    fvm_detail::vector<PCRE2_UCHAR> text_; /* Counted subject in PCRE2's native unit width. */
    pcre2_match_data *data_;               /* Capacity for every capture in this pattern. */
    pcre2_match_context *context_;         /* Heap, depth, time and host work limits. */
    pcre2_code *fallback_;                /* Optional matching code for an ill-formed subject. */
    size_t captures_;                    /* Total capture slots, including the whole match. */
    size_t written_;                     /* PCRE2 initialized this many slots on the last match. */
    RegexMatcher(const RegexMatcher &);
    RegexMatcher &operator=(const RegexMatcher &);

  public:
    RegexMatcher(const RegexPattern &pattern, FVM_ExecutionWorkScope &work);
    ~RegexMatcher();

    /* EN: Prepare subject and scratch within the caller's remaining byte limit.
     * RU: Подготовить subject и буферы в пределах оставшегося бюджета памяти. */
    FVM_Result prepare(const Units &subject, size_t available);

    /* EN: Search from offset, setting found on success. Spans last until the next search.
     * RU: Искать с offset, при успехе установить found. Диапазоны живут до нового поиска. */
    FVM_Result next(size_t offset, bool &found);

    /* EN: Return match slot count and bounds of one participating capture.
     * RU: Вернуть число слотов и границы участвовавшего захвата. */
    size_t count() const;
    bool span(size_t capture, size_t &begin, size_t &end) const;
};


/* [GC:] EN: Resolve AS3 RegExp and regex-based String operations in the current frame.
 * RU: Выполнить операции RegExp и String с регулярными выражениями в текущей активации. */
class RegexOperation
{
    Activation &frame_; /* Shared budget, roots, coercion and callback invocation. */

  public:
    explicit RegexOperation(Activation &frame);

    /* [GC:] EN: Compile a new object, or return the original on a RegExp() cast.
     * RU: Скомпилировать объект либо вернуть исходный при приведении RegExp(). */
    FVM_Result construct(bool convert, size_t count, const FVM_Value *args, FVM_Value &out);

    /* EN: Set lastIndex using AS3 Int32 coercion, or raise on a read-only property.
     * RU: Установить lastIndex с приведением AS3 Int32 либо вернуть ошибку чтения. */
    FVM_Result write(const FVM_Value &receiver, const FVM_Value &key, const FVM_Value &assigned);

    /* [GC:] EN: Invoke exec, test or toString in this frame.
     * RU: Вызвать exec, test или toString в текущей активации. */
    FVM_Result method(const FVM_Value &receiver, const FVM_Value &key, size_t count, const FVM_Value *args, FVM_Value &out);

    /* [GC:] EN: Perform match, search, replace or regex split on borrowed text.
     * RU: Выполнить match, search, replace либо split с RegExp над заимствованным текстом. */
    FVM_Result string(const FVM_Value &text, const FVM_Value &key, size_t count, const FVM_Value *args, FVM_Value &out);

  private:
    FVM_Result compile(RegexPattern &pattern, const FVM_Value &source, const FVM_Value &flags);
    FVM_Result exec_result(const RegexMatcher &match, const Units &units, const FVM_Value &input,
                           const RegexPattern &pattern, FVM_Value &out);
    FVM_Result replace(const Units &units, const FVM_Value &input, const Units *literal, RegexMatcher *match,
                       bool global, const FVM_Value &replacement, FVM_Value &out);
};
}
#endif
