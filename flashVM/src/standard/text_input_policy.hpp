/* Copyright (c) 2026 bhgv
 * EN: Character filtering and display-only masking for native TextFields.
 * RU: Фильтрация ввода и визуальная маскировка нативных TextField.
 */
#ifndef FVM_TEXT_INPUT_POLICY_HPP
#define FVM_TEXT_INPUT_POLICY_HPP /* Private text input policy contract. */
#include "../core/execution_work_scope.hpp"


/* EN: Own a parsed restrict pattern, with later rules taking precedence.
 * RU: Хранить разобранный шаблон restrict с приоритетом последних правил. */
class FVM_TextInputRestriction
{
    struct Range
    {
        unsigned long first; /* First Unicode scalar in the inclusive range. */
        unsigned long last;  /* Last Unicode scalar in the inclusive range. */
        bool include;        /* Whether this rule permits or rejects the range. */
    };

    fvm_detail::vector<Range> ranges_; /* Owned rules in source order. */
    bool fallback_;                  /* Result when no range matches. */

  public:


    /* EN: Compile value for a committed input event. Null and undefined allow all.
     * RU: Разобрать value для события ввода. Null и undefined разрешают любой символ. */
    FVM_Result read(const FVM_Value &value, FVM_ExecutionWorkScope &work);


    /* EN: Report whether the rules allow scalar, using the caller's work budget.
     * RU: Проверить scalar по правилам с лимитом work вызывающей стороны. */
    FVM_Result allows(unsigned long scalar, FVM_ExecutionWorkScope &work, bool &allowed) const;
};


/* EN: Write one asterisk per scalar into masked, preserving line breaks in text.
 * text contains size counted UTF-8 bytes. The original buffer remains borrowed.
 * RU: Записать в masked одну звёздочку на символ с сохранением переносов строк.
 * text содержит size байтов UTF-8 и остаётся у вызывающей стороны. */
FVM_Result fvm_textfield_mask(const char *text, size_t size, fvm_detail::vector<char> &masked);
#endif
