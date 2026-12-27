/* Copyright (c) 2026 bhgv
 * [GC:] EN: Rooted style spans for actual multi-face FTE shaping.
 * RU: Удерживаемые диапазоны стиля для настоящего многошрифтового шейпинга FTE.
 */
#ifndef FVM_AVM2_FTE_LAYOUT_RUNS_HPP
#define FVM_AVM2_FTE_LAYOUT_RUNS_HPP
#include "fte_line_style.hpp"
#include "../capi/text_layout_internal.hpp"

#define FVM_FTE_MAX_FACE_RUNS 64U /* Bound native font instances / Лимит шрифтов. */

class FVM_ExecutionWorkScope;
struct FVM_AVM2Movie;


/* EN: Native style and exclusive UTF-16 end in the full group.
 * RU: Нативный стиль и исключительный конец UTF-16 во всей группе. */
struct FVM_FTELayoutRun
{
    size_t last;          /* Exclusive logical end / Исключительный конец. */
    fvm_avm2::FTELineStyle style; /* Borrowed style / Заимствованный стиль. */
};


/* [GC:] EN: Validate a rooted GroupElement, flatten its logical string, collect
 * ordered effective font runs. Common locale and shaping flags are
 * required; adjacent identical font and paint requests merge. The caller roots raw
 * immediately and keeps content rooted for all borrowed font family strings.
 * Publish both values and run vector only after success, no graph mutation.
 * RU: Проверить удерживаемый GroupElement, объединить логическую строку,
 * собрать упорядоченные шрифтовые участки. Нужны общие локаль и флаги;
 * соседние одинаковые запросы шрифта и краски сливаются. Сразу удерживать raw, а
 * content — на время заимствования имён шрифтов. Публиковать только при успехе. */
FVM_Result fvm_fte_group_layout_runs(FVM_Context *context, FVM_Object *content,
    FVM_Value &raw, FVM_Object *&leaf, fvm_detail::vector<FVM_FTELayoutRun> &runs);


/* [GC:] EN: Shape one original-source line of the rooted group using exact face
 * handles and shared full-source text-layout spans. offset is a validated UTF-8 start.
 * Reject any run boundary inside a full-source grapheme. On success ends contains
 * the exclusive full-source UTF-8 endpoints of every run. Destroy all fonts
 * before returning a detached layout. No fallback or callbacks.
 * RU: Сформировать одну строку удерживаемого текста точными шрифтами и общими
 * диапазонами text layout всего источника. offset — проверенное начало UTF-8. Отклонить
 * смену участка внутри графемы полного текста. При успехе ends содержит
 * исключительные границы UTF-8 полного текста всех участков. Освободить шрифты до возврата
 * независимой раскладки. Без подстановки и гостевых вызовов. */
FVM_Result fvm_fte_layout_mixed_faces(FVM_Context *context, const FVM_AVM2Movie *movie,
    const FVM_Value &text, size_t offset, const fvm_detail::vector<FVM_FTELayoutRun> &runs,
    const FVM_TextLayoutOptions &options, const double *stops, size_t count,
    double tab_period, const FVM_TextTabAlignment *alignments, bool justify_block,
    FVM_ExecutionWorkScope &work,
    FVM_TextLayout **out, fvm_detail::vector<size_t> &ends);
#endif
