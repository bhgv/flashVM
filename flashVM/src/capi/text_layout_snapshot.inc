/* Copyright (c) 2026 bhgv
 * EN: Immutable layout storage, geometry ownership and queries.
 * RU: Хранилище неизменяемой раскладки, владение геометрией и запросы.
 * Included by text_layout_c.cpp / Включается в text_layout_c.cpp.
 */
/* EN: Immutable outline shared by glyph instances in a layout.
 * RU: Неизменяемый контур, общий для экземпляров глифа в раскладке. */
struct TextLayoutOutline
{
    FVM_Path *path;     /* Owned once by the layout. */
    FVM_PathBounds ink; /* Exact local bounds of the outline. */
};


/* Define FVM_TextLayout struct and its representation. */
struct FVM_TextLayout
{
    fvm_detail::vector<FVM_TextLayoutLine> lines;
    fvm_detail::vector<FVM_TextLayoutLineBox> line_boxes; /* Vertical metrics in the same order as lines. */
    fvm_detail::vector<FVM_TextLayoutImage> images; /* Placed floats, indexed by source byte. */
    fvm_detail::vector<FVM_TextLayoutGlyph> glyphs;
    fvm_detail::vector<TextLayoutOutline> outlines; /* One owner per retained glyph geometry. */
    fvm_detail::vector<size_t> glyph_outlines;       /* Index into outlines for each glyph. */
    FVM_TextLayoutMetrics metrics;
    FVM_Path *path;
    double ink_above, ink_below; /* Signed extreme ink offsets from any line baseline. */
    bool baselines_ordered;     /* Whether the lines can be searched by baseline. */
    FVM_PortSync *sharing;     /* Created before the first worker reference is published. */
    unsigned references;       /* Owner and worker references, guarded once shared. */
    int underline_winding;   /* Immutable aggregate font-outline direction after construction. */
    bool underline_conflict; /* Reject bars when nondegenerate glyph directions disagree. */


    /* Initialize Text Layout and its owned state. */
    FVM_TextLayout() : path(0), ink_above(0), ink_below(0), baselines_ordered(true), sharing(0),
        references(1), underline_winding(FVM_TEXT_LAYOUT_WINDING_NONE), underline_conflict(false)
    {
        std::memset(&metrics, 0, sizeof(metrics));
    }


    /* Release the resources owned by this FVM_TextLayout instance. */
    ~FVM_TextLayout()
    {
        for (size_t i = 0; i < outlines.size(); ++i)
        {
            fvm_path_destroy(outlines[i].path);
        }
        fvm_path_destroy(path);
    }
};


/* Small ownership guards keep partial layout failures and allocation exceptions
 * from leaking a glyph, shaping buffer or unfinished result. */
/* Define PathOwner struct and its representation. */
struct PathOwner
{
    FVM_Path *value;


    /* Initialize Path Owner and its owned state. */
    PathOwner() : value(0)
    {
    }


    /* Release the resources owned by this PathOwner instance. */
    ~PathOwner()
    {
        fvm_path_destroy(value);
    }

  private:

    /* Initialize Path Owner and its owned state. */
    PathOwner(const PathOwner &);
    PathOwner &operator=(const PathOwner &);
};


/* Copy path. */
static FVM_Result copy_path(const FVM_Path *source, const FVM_Affine *matrix, FVM_Path **out)
{
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }

    /* Initialization / Инициализация локального состояния. */
    *out = 0;
    PathOwner copy;
    FVM_Result result = fvm_path_create(&copy.value);
    if (result == FVM_OK)
    {
        result = fvm_path_append(copy.value, source, matrix);
    }
    if (result == FVM_OK)
    {
        *out = copy.value;
        copy.value = 0;
    }
    return result;
}


/* Destroy text layout. */
extern "C" void fvm_text_layout_destroy(FVM_TextLayout *layout)
{
    if (layout && layout->sharing)
    {
        FVM_PortSync *lock = layout->sharing;
        fvm_port_sync_lock(lock);
        const bool last = --layout->references == 0;
        fvm_port_sync_unlock(lock);
        if (!last)
        {
            return;
        }
        fvm_port_sync_destroy(lock);
    }
    delete layout;
}


/* EN/RU: See text_layout_internal.hpp. / См. text_layout_internal.hpp. */
bool fvm_text_layout_retain_for_render(FVM_TextLayout &layout)
{
    if (!layout.sharing)
    {
        layout.sharing = fvm_port_sync_create();
        if (!layout.sharing)
        {
            return false;
        }
    }
    fvm_port_sync_lock(layout.sharing);
    ++layout.references;
    fvm_port_sync_unlock(layout.sharing);
    return true;
}


/* Compute and return text layout metrics. */
extern "C" FVM_Result fvm_text_layout_metrics(const FVM_TextLayout *layout, FVM_TextLayoutMetrics *out)
{
    if (!layout || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = layout->metrics;
    return FVM_OK;
}


/* Compute and return text layout line. */
extern "C" FVM_Result fvm_text_layout_line(const FVM_TextLayout *layout, size_t index, FVM_TextLayoutLine *out)
{
    if (!layout || !out || index >= layout->lines.size())
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = layout->lines[index];
    return FVM_OK;
}


/* EN/RU: Contract in flashvm/text_layout.h. / Контракт в flashvm/text_layout.h. */
extern "C" FVM_Result fvm_text_layout_line_unjustified_advance(const FVM_TextLayout *layout,
    size_t index, double *out)
{
    if (!layout || !out || index >= layout->line_boxes.size())
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = layout->line_boxes[index].unjustified_advance;
    return FVM_OK;
}


/* EN/RU: See text_layout_internal.hpp. / См. text_layout_internal.hpp. */
FVM_Result fvm_text_layout_line_box(const FVM_TextLayout *layout, size_t index, FVM_TextLayoutLineBox &out)
{
    if (!layout || index >= layout->line_boxes.size())
    {
        return FVM_INVALID_ARGUMENT;
    }
    out = layout->line_boxes[index];
    return FVM_OK;
}


/* Compute and return text layout glyph. */
extern "C" FVM_Result fvm_text_layout_glyph(const FVM_TextLayout *layout, size_t index, FVM_TextLayoutGlyph *out)
{
    if (!layout || !out || index >= layout->glyphs.size())
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = layout->glyphs[index];
    return FVM_OK;
}


/* Compute and return text layout path. */
extern "C" FVM_Result fvm_text_layout_path(const FVM_TextLayout *layout, FVM_Path **out)
{
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = 0;
    return layout ? copy_path(layout->path, 0, out) : FVM_INVALID_ARGUMENT;
}


/* Compute and return text layout glyph path. */
extern "C" FVM_Result fvm_text_layout_glyph_path(const FVM_TextLayout *layout, size_t index, FVM_Path **out)
{
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = 0;
    if (!layout || index >= layout->glyphs.size())
    {
        return FVM_INVALID_ARGUMENT;
    }

    /* Initialization / Инициализация локального состояния. */
    const FVM_TextLayoutGlyph &g = layout->glyphs[index];
    FVM_Affine matrix = {1, 0, 0, 1, g.x, g.y};
    return copy_path(layout->outlines[layout->glyph_outlines[index]].path, &matrix, out);
}


/* EN/RU: See text_layout_internal.hpp. / См. text_layout_internal.hpp. */
FVM_Result fvm_text_layout_append_glyph(const FVM_TextLayout *layout, size_t index, double x, double y,
    const FVM_PathBounds *clip, FVM_Path *path)
{
    if (!layout || index >= layout->glyphs.size() || !path)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const TextLayoutOutline &outline = layout->outlines[layout->glyph_outlines[index]];
    if (!fvm_path_count(outline.path))
    {
        return FVM_OK;
    }
    const FVM_TextLayoutGlyph &glyph = layout->glyphs[index];
    const FVM_Affine place = {1, 0, 0, 1, glyph.x + x, glyph.y + y};
    if (clip)
    {
        const FVM_PathBounds &ink = outline.ink;
        if (ink.x_max + place.x0 <= clip->x_min || ink.y_max + place.y0 <= clip->y_min ||
            ink.x_min + place.x0 >= clip->x_max || ink.y_min + place.y0 >= clip->y_max)
        {
            return FVM_OK;
        }
    }
    return fvm_path_append(path, outline.path, &place);
}


/* EN: Lower or upper bound in monotonically ordered baselines.
 * RU: Нижняя или верхняя граница в упорядоченном списке базовых линий. */
static size_t baseline_bound(const FVM_TextLayout &layout, double limit, bool after_equal)
{
    size_t first = 0, end = layout.lines.size();
    while (first < end)
    {
        const size_t middle = first + (end - first) / 2;
        const double baseline = layout.lines[middle].baseline;
        if (baseline < limit || (after_equal && baseline == limit))
        {
            first = middle + 1;
        }
        else
        {
            end = middle;
        }
    }
    return first;
}


/* EN/RU: See text_layout_internal.hpp. / См. text_layout_internal.hpp. */
FVM_TextLayoutVisibleRange fvm_text_layout_visible_range(const FVM_TextLayout &layout, double top,
    double bottom, double decoration_top, double decoration_bottom)
{
    FVM_TextLayoutVisibleRange range = {0, layout.lines.size(), 0, layout.glyphs.size()};
    if (layout.baselines_ordered)
    {
        const double above = layout.ink_above < decoration_top ? layout.ink_above : decoration_top;
        const double below = layout.ink_below > decoration_bottom ? layout.ink_below : decoration_bottom;
        /* EN: Retain a row at a clip edge despite different rounding of the translation.
         * RU: Сохранить строку на краю рамки при различном округлении сдвига. */
        const double edge_guard = 1;
        range.first_line = baseline_bound(layout, top - below - edge_guard, false);
        range.end_line = baseline_bound(layout, bottom - above + edge_guard, true);
        if (range.first_line < layout.lines.size())
        {
            range.first_glyph = layout.lines[range.first_line].glyph_start;
        }
        else
        {
            range.first_glyph = layout.glyphs.size();
        }
        if (range.end_line < layout.lines.size())
        {
            range.end_glyph = layout.lines[range.end_line].glyph_start;
        }
    }
    return range;
}


/* Reject ambiguous tables before shaping; all borrowed storage is consumed synchronously. */
static bool valid_tab_stops(const double *stops, size_t count)
{
    if (count > FVM_TEXT_LAYOUT_MAX_TAB_STOPS || (!stops && count))
    {
        return false;
    }
    for (size_t i = 0; i < count; ++i)
    {
        if (!(stops[i] >= 0 && stops[i] <= FVM_TEXT_LAYOUT_MAX_EXTENT) || (i && stops[i] <= stops[i - 1]))
        {
            return false;
        }
    }
    return true;
}

#ifdef FVM_HAS_FONTS


/* Capture control-polygon winding once while building owned glyph outlines.
 * The immutable layout then shares one direction across ink and whitespace lines,
 * avoiding repeated full-glyph scans for every exported underline bar. */
static FVM_Result outline_underline_direction(const FVM_Path *outline, int &direction)
{
    direction = FVM_TEXT_LAYOUT_WINDING_NONE;
    double area = 0, first_x = 0, first_y = 0, previous_x = 0, previous_y = 0;
    bool open = false;
    for (size_t i = 0; i < fvm_path_count(outline); ++i)
    {
        FVM_PathCommand command;
        FVM_Result result = fvm_path_get(outline, i, &command);
        if (result != FVM_OK)
        {
            return result;
        }
        if (command.verb == FVM_PATH_MOVE)
        {
            if (open)
            {
                area += previous_x * first_y - first_x * previous_y;
            }
            first_x = previous_x = command.x[0];
            first_y = previous_y = command.y[0];
            open = true;
        }
        else if (command.verb == FVM_PATH_CLOSE)
        {
            if (open)
            {
                area += previous_x * first_y - first_x * previous_y;
            }
            open = false;
        }
        else
        {
            unsigned points = command.verb == FVM_PATH_CUBIC       ? FVM_TEXT_LAYOUT_CUBIC_POINTS
                              : command.verb == FVM_PATH_QUADRATIC ? FVM_TEXT_LAYOUT_QUADRATIC_POINTS
                                                                   : FVM_TEXT_LAYOUT_LINE_POINTS;
            for (unsigned point = 0; point < points; ++point)
            {
                area += previous_x * command.y[point] - command.x[point] * previous_y;
                previous_x = command.x[point];
                previous_y = command.y[point];
            }
        }
    }
    if (open)
    {
        area += previous_x * first_y - first_x * previous_y;
    }
    if (area != 0)
    {
        direction = area < 0 ? FVM_TEXT_LAYOUT_WINDING_NEGATIVE : FVM_TEXT_LAYOUT_WINDING_POSITIVE;
    }
    return FVM_OK;
}
#endif


/* Copy a full logical-line underline into an owned path. The caller supplies
 * font-derived metrics so the immutable layout never retains a mutable font. */
extern "C" FVM_Result fvm_text_layout_line_underline_path(
    const FVM_TextLayout *layout, size_t index, double center, double thickness, FVM_Path **out)
{
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = 0;
    if (!layout || index >= layout->lines.size() ||
        !(center >= -FVM_TEXT_LAYOUT_MAX_EXTENT && center <= FVM_TEXT_LAYOUT_MAX_EXTENT) ||
        !(thickness > 0 && thickness <= FVM_TEXT_LAYOUT_MAX_EXTENT))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const FVM_TextLayoutLine &line = layout->lines[index];
    PathOwner result;
    FVM_Result status = fvm_path_create(&result.value);
    if (status != FVM_OK)
    {
        return status;
    }
    if (line.advance > 0)
    {
        double left = line.x, right = line.x + line.advance;
        double top = line.baseline + center - thickness / 2;
        double bottom = top + thickness;
        if (!(left >= -FVM_TEXT_LAYOUT_MAX_EXTENT && right <= FVM_TEXT_LAYOUT_MAX_EXTENT &&
              top >= -FVM_TEXT_LAYOUT_MAX_EXTENT && bottom <= FVM_TEXT_LAYOUT_MAX_EXTENT))
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (layout->underline_conflict)
        {
            return FVM_UNSUPPORTED;
        }
        bool reverse = layout->underline_winding == FVM_TEXT_LAYOUT_WINDING_NEGATIVE;
        FVM_PathCommand commands[FVM_TEXT_LAYOUT_RECT_COMMANDS];
        std::memset(commands, 0, sizeof(commands));
        commands[0].verb = FVM_PATH_MOVE;
        commands[0].x[0] = left;
        commands[0].y[0] = top;
        commands[1].verb = FVM_PATH_LINE;
        commands[1].x[0] = reverse ? left : right;
        commands[1].y[0] = reverse ? bottom : top;
        commands[2].verb = FVM_PATH_LINE;
        commands[2].x[0] = right;
        commands[2].y[0] = bottom;
        commands[3].verb = FVM_PATH_LINE;
        commands[3].x[0] = reverse ? right : left;
        commands[3].y[0] = reverse ? top : bottom;
        commands[4].verb = FVM_PATH_CLOSE;
        for (size_t i = 0; i < FVM_TEXT_LAYOUT_RECT_COMMANDS; ++i)
        {
            status = fvm_path_add(result.value, commands + i);
            if (status != FVM_OK)
            {
                return status;
            }
        }
    }
    *out = result.value;
    result.value = 0;
    return FVM_OK;
}
