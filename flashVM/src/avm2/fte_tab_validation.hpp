/* Copyright (c) 2026 bhgv
 * EN: Validate borrowed tab anchor descriptors before native composition.
 * RU: Проверить заимствованные описания привязки до нативной компоновки.
 */
#ifndef FVM_AVM2_FTE_TAB_VALIDATION_HPP
#define FVM_AVM2_FTE_TAB_VALIDATION_HPP
#include "../capi/text_layout_internal.hpp"
#include "flashvm/utf8.h"


/* EN: Verify count descriptors from a bounded table. Only DECIMAL may
 * have a counted token; reject malformed UTF-8, tab and hard separators.
 * No allocations, callbacks or modifications. Return true for a valid table.
 * RU: Проверить count записей ограниченной таблицы. Только DECIMAL может
 * иметь токен с длиной; отклонить ошибочный UTF-8, табуляцию и разделители.
 * Без выделений, вызовов и изменений; true для допустимой таблицы. */
inline bool valid_fte_tab_alignments(const FVM_TextTabAlignment *alignments, size_t count)
{
    for (size_t i = 0; i < count; ++i)
    {
        const FVM_TextTabAlignment &a = alignments[i];
        if (a.anchor < FVM_TEXT_TAB_START || a.anchor > FVM_TEXT_TAB_DECIMAL ||
            a.token_size > FVM_TEXT_TAB_MAX_TOKEN_BYTES || (!a.token && a.token_size) ||
            (a.anchor != FVM_TEXT_TAB_DECIMAL && (a.token_size || a.token)))
        {
            return false;
        }
        size_t byte = 0;
        while (byte < a.token_size)
        {
            unsigned long cp = 0;
            if (fvm_utf8_read(a.token, a.token_size, &byte, &cp) != FVM_UTF8_OK ||
                cp == 9 || !cp || fvm_text_layout_separator(cp))
            {
                return false;
            }
        }
    }
    return true;
}
#endif
