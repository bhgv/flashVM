/* Copyright (c) 2026 bhgv
 * EN: Counted numeric selectors for ActionCall and detached embedding calls.
 * RU: Числовые аргументы известной длины для ActionCall и автономных вызовов хоста.
 */
#ifndef FVM_MOVIECLIP_CALL_FRAME_SELECTOR_HPP
#define FVM_MOVIECLIP_CALL_FRAME_SELECTOR_HPP /* Guard the frame selector helper. */
#include "../core/execution_work_scope.hpp"
#include "../core/string_internal.hpp"
#include "../avm1/coercion_constants.h"
#include "../avm1/handlers/reference_path_constants.h"
#include "flashvm/standard.h"


/* EN: Read a counted numeric request, charging the caller's work budget. A nonnumber
 * leaves numeric unchanged for subsequent label lookup.
 * RU: Прочитать числовой аргумент с учётом бюджета. Строка без числа сохраняет
 * numeric для последующего поиска метки. */
inline FVM_Result
fvm_movieclip_call_text_number(FVM_Context *context, FVM_ExecutionWorkScope &work, const FVM_Value &argument, double &numeric)
{
    const size_t size = fvm_string_size(argument);
    const char *text = argument.string;
    size_t digits = 0;
    if (context->swf_loaded)
    {
        while (digits < size &&
               (text[digits] == FVM_COERCION_SPACE_ASCII || text[digits] == FVM_COERCION_SPACE_TAB ||
                text[digits] == FVM_COERCION_SPACE_LF || text[digits] == FVM_COERCION_SPACE_CR))
        {
            const FVM_Result status = work.step();
            if (status != FVM_OK)
            {
                return status;
            }
            ++digits;
        }
        if (digits < size && (text[digits] == '+' || text[digits] == '-'))
        {
            const FVM_Result status = work.step();
            if (status != FVM_OK)
            {
                return status;
            }
            ++digits;
        }
    }

    bool decimal = digits < size;
    for (size_t i = digits; i < size; ++i)
    {
        const FVM_Result status = work.step();
        if (status != FVM_OK)
        {
            return status;
        }
        const char ch = text[i];
        if (!context->swf_loaded)
        {
            if (ch == FVM_REFERENCE_PATH_COLON || ch == FVM_REFERENCE_PATH_SLASH)
            {
                return FVM_UNSUPPORTED;
            }
            if (ch == '+' || ch == '-' || ch == '.' || ch == 'e' || ch == 'E')
            {
                continue;
            }
        }
        if (ch < '0' || ch > '9')
        {
            decimal = false;
        }
    }
    return decimal ? fvm_value_to_number(context, &argument, &numeric) : FVM_OK;
}
#endif
