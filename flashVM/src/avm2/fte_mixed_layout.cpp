/* Copyright (c) 2026 bhgv
 * [GC:] EN: Real group font spans, using the existing variable-height layout.
 * RU: Настоящие шрифтовые диапазоны через раскладку переменной высоты.
 */
#include "fte_layout_runs.hpp"
#include "fte_unicode_boundaries.hpp"
#include "font_lookup.h"
#include "../core/execution_work_scope.hpp"
#ifdef FVM_HAS_FONTS
#include "graphemebreak.h"
#endif

namespace
{
#ifdef FVM_HAS_FONTS


/* EN: Own opened native fonts until the independent layout is complete.
 * RU: Владеть открытыми нативными шрифтами до завершения независимой раскладки. */
struct Faces
{
    fvm_detail::vector<FVM_TextLayoutFaceSpan> spans; /* Owned opened faces / Свои шрифты. */


    /* EN: Prepare empty font storage. RU: Подготовить свободное хранилище. */
    Faces()
    {
    }


    /* EN: Destroy fonts on any return including partial failure.
     * RU: Освободить шрифты при любом выходе, включая частичный отказ. */
    ~Faces()
    {
        for (size_t i = 0; i < spans.size(); ++i)
        {
            fvm_font_destroy(spans[i].font);
        }
    }

private:
    Faces(const Faces &);            /* Unique owner / Единственный владелец. */
    Faces &operator=(const Faces &); /* No copying / Без копирования. */
};


/* [GC:] EN: Open a real exact face and retain its metrics for the span.
 * RU: Открыть настоящий точный шрифт и сохранить метрики диапазона. */
FVM_Result add_face(FVM_Context *context, const FVM_AVM2Movie *movie,
    const FVM_FTEFaceRequest &request, size_t last, Faces &faces)
{
    const FVM_TextLayoutFaceSpan empty = {last, 0, FVM_FontMetrics()};
    faces.spans.push_back(empty);
    FVM_TextLayoutFaceSpan &face = faces.spans.back();
    FVM_Result status = fvm_avm2_open_fte_font(context, movie, &request.family,
        request.variant, request.embedded, request.pixels, &face.font);
    if (status == FVM_OK)
    {
        status = fvm_font_metrics(face.font, &face.metrics);
    }
    return status;
}
#endif
}


/* [GC:] EN/RU: Contract in fte_layout_runs.hpp. / Контракт в fte_layout_runs.hpp. */
FVM_Result fvm_fte_layout_mixed_faces(FVM_Context *context, const FVM_AVM2Movie *movie,
    const FVM_Value &text, size_t offset, const fvm_detail::vector<FVM_FTELayoutRun> &runs,
    const FVM_TextLayoutOptions &options, const double *stops, size_t count,
    double tab_period, const FVM_TextTabAlignment *alignments, bool justify_block,
    FVM_ExecutionWorkScope &work,
    FVM_TextLayout **out, fvm_detail::vector<size_t> &ends)
{
#ifdef FVM_HAS_FONTS
    if (!out || runs.empty() || runs.size() > FVM_FTE_MAX_FACE_RUNS)
    {
        return FVM_INVALID_ARGUMENT;
    }
    fvm_detail::vector<size_t> units;
    fvm_detail::vector<char> words;
    fvm_detail::vector<char> graphemes;
    FVM_Result status = fvm_fte_classify_boundaries(text, options.language, work, units, words, graphemes);
    if (status != FVM_OK)
    {
        return status;
    }
    const size_t bytes = units.size() - 1;
    if (offset >= bytes || runs.back().last != units[bytes])
    {
        return FVM_INVALID_ARGUMENT;
    }
    fvm_detail::vector<size_t> boundaries;
    Faces faces;
    double leading = 0, last_gap = 0;
    size_t at = 0, suffix_faces = 0;
    for (size_t i = 0; i < runs.size(); ++i)
    {
        const size_t begin = at;
        while (at < units.size() && units[at] != runs[i].last)
        {
            status = work.step();
            if (status != FVM_OK)
            {
                return status;
            }
            ++at;
        }
        if (at >= units.size() || at == begin ||
            (at != bytes && graphemes[at - 1] != GRAPHEMEBREAK_BREAK))
        {
            return FVM_UNSUPPORTED;
        }
        boundaries.push_back(at);
        // EN: Full-source font spans preserve earlier paragraph context.
        // RU: Шрифты полного текста сохраняют контекст предыдущей части абзаца.
        status = add_face(context, movie, runs[i].style.face, at, faces);
        if (status != FVM_OK)
        {
            return status;
        }
        if (at > offset)
        {
            ++suffix_faces;
            const FVM_FontMetrics &metrics = faces.spans.back().metrics;
            last_gap = metrics.line_height - metrics.ascent - metrics.descent;
            if (last_gap > leading)
            {
                leading = last_gap;
            }
        }
    }
    if (!suffix_faces)
    {
        return FVM_INVALID_ARGUMENT;
    }
    // EN: Preserve the previous suffix-leading policy, including one-face gap.
    // RU: Сохранить прежнюю политику leading остатка, включая gap одного шрифта.
    if (suffix_faces == 1)
    {
        leading = last_gap;
    }
    status = fvm_text_layout_create_spans_line(faces.spans.begin(), faces.spans.size(),
        text.string, bytes, offset, &options, runs[0].style.flags, leading,
        stops, count, tab_period, out, alignments, justify_block);
    if (status == FVM_OK)
    {
        ends.swap(boundaries);
    }
    return status;
#else
    (void)context;
    (void)movie;
    (void)text;
    (void)offset;
    (void)runs;
    (void)options;
    (void)stops;
    (void)count;
    (void)tab_period;
    (void)alignments;
    (void)justify_block;
    (void)work;
    (void)out;
    (void)ends;
    return FVM_UNSUPPORTED;
#endif
}
