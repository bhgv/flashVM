/* Copyright (c) 2026 bhgv
 * EN: Owned paint paths and C90 access to detached FTE ink.
 * RU: Собственные цветовые контуры и доступ C90 к независимой геометрии FTE.
 */
#include "fte_line_paints.hpp"
#include "../core/execution_work_scope.hpp"
#include <memory>


/* EN: One owned drawable path for a contiguous paint interval.
 * RU: Собственный отображаемый контур непрерывного участка краски. */
struct FVM_FTEOwnedPaint
{
    FVM_Path *path;       /* Owned path / Свой контур. */
    unsigned long color; /* RGB / Цвет RGB. */
    double alpha;        /* Opacity / Непрозрачность. */
};


/* EN: All per-paint paths have one owner and are detached from managed text.
 * RU: У всех цветовых контуров один владелец, без ссылок на управляемый текст. */
struct FVM_FTEPaintTable
{
    fvm_detail::vector<FVM_FTEOwnedPaint> entries; /* Draw order / Порядок рисования. */


    /* EN: Prepare empty storage. RU: Подготовить пустое хранилище. */
    FVM_FTEPaintTable()
    {
    }


    /* EN: Release every path including partially built paths.
     * RU: Освободить все контуры, включая частично построенные. */
    ~FVM_FTEPaintTable()
    {
        for (size_t i = 0; i < entries.size(); ++i)
        {
            fvm_path_destroy(entries[i].path);
        }
    }

private:
    FVM_FTEPaintTable(const FVM_FTEPaintTable &);            /* No copying / Без копирования. */
    FVM_FTEPaintTable &operator=(const FVM_FTEPaintTable &); /* No copying / Без копирования. */
};

namespace
{


/* EN: Locate the span containing byte in the complete source, or size on miss.
 * RU: Найти участок с байтом byte полного текста или size при промахе. */
size_t span_at(const fvm_detail::vector<size_t> &ends, size_t byte)
{
    size_t begin = 0;
    size_t end = ends.size();
    while (begin < end)
    {
        const size_t middle = begin + (end - begin) / 2;
        if (ends[middle] <= byte)
        {
            begin = middle + 1;
        }
        else
        {
            end = middle;
        }
    }
    return begin;
}


/* EN: Choose/create the last owned path for style, preserving draw order.
 * RU: Выбрать/создать последний контур стиля style, сохраняя порядок рисования. */
FVM_Result paint_path(FVM_FTEPaintTable &table, const fvm_avm2::FTELineStyle &style, FVM_Path **out)
{
    if (table.entries.empty() || table.entries.back().color != style.color ||
        table.entries.back().alpha != style.alpha)
    {
        const FVM_FTEOwnedPaint entry = {0, style.color, style.alpha};
        table.entries.push_back(entry);
        const FVM_Result status = fvm_path_create(&table.entries.back().path);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    *out = table.entries.back().path;
    return FVM_OK;
}
}


/* EN/RU: Contract in fte_line_paints.hpp. / Контракт в fte_line_paints.hpp. */
FVM_Result fvm_fte_snapshot_ink(const FVM_TextLayout *layout, const FVM_TextLayoutLine &first,
    const fvm_detail::vector<FVM_FTELayoutRun> &runs, const fvm_detail::vector<size_t> &ends,
    FVM_ExecutionWorkScope &work, FVM_Path *aggregate, FVM_FTELineLayout &line)
{
    bool mixed = false;
    if (runs.size() > 1)
    {
        if (ends.size() != runs.size())
        {
            return FVM_INVALID_ARGUMENT;
        }
        const size_t start = span_at(ends, first.byte_start);
        if (start == runs.size())
        {
            return FVM_INVALID_ARGUMENT;
        }
        line.color = runs[start].style.color;
        line.alpha = runs[start].style.alpha;
        for (size_t i = start + 1; i < runs.size() && ends[i - 1] < first.byte_end; ++i)
        {
            if (runs[i].style.color != line.color || runs[i].style.alpha != line.alpha)
            {
                mixed = true;
                break;
            }
        }
    }
    std::auto_ptr<FVM_FTEPaintTable> table(mixed ? new FVM_FTEPaintTable : 0);
    for (size_t i = 0; i < first.glyph_count; ++i)
    {
        const size_t index = first.glyph_start + i;
        FVM_Result status = work.step();
        if (status == FVM_OK)
        {
            status = fvm_text_layout_append_glyph(layout, index, -first.x, -first.baseline, 0, aggregate);
        }
        if (status == FVM_OK && mixed)
        {
            FVM_TextLayoutGlyph glyph;
            status = fvm_text_layout_glyph(layout, index, &glyph);
            if (status == FVM_OK)
            {
                if (glyph.shaped.cluster < first.byte_start || glyph.shaped.cluster >= first.byte_end)
                {
                    return FVM_ERROR;
                }
                const size_t span = span_at(ends, glyph.shaped.cluster);
                if (span == runs.size())
                {
                    return FVM_ERROR;
                }
                FVM_Path *path = 0;
                status = paint_path(*table, runs[span].style, &path);
                if (status == FVM_OK)
                {
                    status = fvm_text_layout_append_glyph(layout, index, -first.x, -first.baseline, 0, path);
                }
            }
        }
        if (status != FVM_OK)
        {
            return status;
        }
    }
    line.paints = table.release();
    return FVM_OK;
}


/* EN/RU: Contract in fte_line_layout.h. / Контракт в fte_line_layout.h. */
extern "C" size_t fvm_fte_line_paint_count(const FVM_FTELineLayout *line)
{
    if (!line || !line->path)
    {
        return 0;
    }
    return line->paints ? line->paints->entries.size() : 1;
}


/* EN/RU: Contract in fte_line_layout.h. / Контракт в fte_line_layout.h. */
extern "C" FVM_Result fvm_fte_line_paint(const FVM_FTELineLayout *line, size_t index, FVM_FTEPaint *out)
{
    if (!out || index >= fvm_fte_line_paint_count(line))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (line->paints)
    {
        const FVM_FTEOwnedPaint &entry = line->paints->entries[index];
        out->path = entry.path;
        out->color = entry.color;
        out->alpha = entry.alpha;
    }
    else
    {
        out->path = line->path;
        out->color = line->color;
        out->alpha = line->alpha;
    }
    return FVM_OK;
}


/* EN/RU: Contract in fte_line_layout.h. / Контракт в fte_line_layout.h. */
extern "C" void fvm_fte_line_layout_dispose(FVM_FTELineLayout *line)
{
    if (line)
    {
        fvm_path_destroy(line->path);
        delete line->paints;
        line->path = 0;
        line->paints = 0;
    }
}
