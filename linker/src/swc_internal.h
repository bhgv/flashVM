/* Copyright (c) 2026 bhgv
 * EN: Private ABC declaration index for the SWC reader.
 * RU: Внутренний индекс объявлений ABC для чтения SWC.
 */
#ifndef SWL_SWC_INTERNAL_H
#define SWL_SWC_INTERNAL_H
#include "internal.h"
#include "swl_swc.h"

/* EN: Index declarations and identify a stand-alone excluded packaging root.
 * RU: Индексировать объявления и опознать отдельный служебный корневой класс. */
int swl_swc_index(SwlSwc *library, size_t *capacity, const SwlAbcBlock *block,
    size_t block_index, const char *root, int *wrapper);

/* EN: Mark reachable borrowed blocks in original order. Return zero for whole-archive fallback.
 * RU: Отметить достижимые блоки в исходном порядке. Ноль означает связывание всего архива. */
int swl_swc_select(const SwlAbcProject *project, size_t block_count, unsigned char *selected);
#endif
