/* Copyright (c) 2026 bhgv
 * EN: Detach baseline-local aggregate and per-paint glyph paths.
 * RU: Отделить общие и цветовые контуры глифов относительно базовой линии.
 */
#ifndef FVM_AVM2_FTE_LINE_PAINTS_HPP
#define FVM_AVM2_FTE_LINE_PAINTS_HPP
#include "fte_line_layout.h"
#include "fte_layout_runs.hpp"

class FVM_ExecutionWorkScope;


/* EN: Append first's glyphs from layout into caller-owned empty aggregate.
 * For a styled group, ends maps runs to exclusive absolute UTF-8 endpoints;
 * offset is the suffix's full-source byte index. Use work for every glyph.
 * On success line receives paint metadata and optional owned paint table;
 * aggregate remains caller-owned. No managed references escape.
 * RU: Добавить глифы first из layout в пустой общий контур вызывающего.
 * Для группы ends сопоставляет runs с абсолютными исключительными концами
 * UTF-8; offset — позиция остатка в полном тексте. Учитывать работу каждого
 * глифа в work. При успехе line получает краску и возможную собственную
 * таблицу участков; aggregate остаётся у вызывающего. Без управляемых ссылок. */
FVM_Result fvm_fte_snapshot_ink(const FVM_TextLayout *layout, const FVM_TextLayoutLine &first,
    const fvm_detail::vector<FVM_FTELayoutRun> &runs, const fvm_detail::vector<size_t> &ends,
    size_t offset, FVM_ExecutionWorkScope &work, FVM_Path *aggregate, FVM_FTELineLayout &line);
#endif
