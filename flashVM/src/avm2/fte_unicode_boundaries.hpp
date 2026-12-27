/* Copyright (c) 2026 bhgv
 * EN: Shared paragraph Unicode classification for layout and navigation.
 * RU: Общая классификация Unicode абзаца для компоновки и навигации.
 */
#ifndef FVM_AVM2_FTE_UNICODE_BOUNDARIES_HPP
#define FVM_AVM2_FTE_UNICODE_BOUNDARIES_HPP
#include "flashvm/value.h"
#include "../details/vector.hpp"

#define FVM_FTE_NO_BOUNDARY ((size_t)-1) /* Interior UTF-8 byte / Байт внутри скаляра. */
#define FVM_FTE_BOUNDARY_MAX_BYTES 16384U /* Bounded leaf size / Ограниченный лист. */
#define FVM_FTE_BOUNDARY_MAX_SCALARS 4096U /* Native work bound / Лимит работы. */

class FVM_ExecutionWorkScope;


/* EN: Borrow counted UTF-8 text and locale for one classification. units maps
 * scalar-start bytes and the terminal byte to UTF-16 indices, others to
 * NO_BOUNDARY. words and graphemes receive one native class per source byte.
 * Temporary vectors belong to the caller; use only after success. No guest calls.
 * RU: Заимствовать UTF-8 с длиной и локаль для классификации. units сопоставляет
 * начала скаляров и конец строки с индексами UTF-16, остальные — NO_BOUNDARY.
 * words/graphemes получают классы по байтам. Векторы принадлежат вызывающему,
 * использовать их только при успехе. Без гостевых вызовов. */
FVM_Result fvm_fte_classify_boundaries(const FVM_Value &text, const char *language,
    FVM_ExecutionWorkScope &work, fvm_detail::vector<size_t> &units,
    fvm_detail::vector<char> &words, fvm_detail::vector<char> &graphemes);
#endif
