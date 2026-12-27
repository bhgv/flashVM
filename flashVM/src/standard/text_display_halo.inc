/* Copyright (c) 2026 bhgv
 * EN: Advance the native text lookahead window only when a viewport boundary moves.
 * RU: Сдвигать окно упреждающей отрисовки только при переходе границы экрана.
 */
#if defined(FVM_HAS_FONTS) && defined(FVM_HAS_AGG) && defined(RENDER_JOBS)
namespace
{
/* EN: Add one new halo page in layout coordinates, keeping the visible clip.
 * RU: Добавить новую страницу в координатах раскладки, сохранив рамку просмотра. */
void append_text_halo(FVM_TextHalo &request, const FVM_TextFieldScrollInfo &visible,
    double x, double y, const TextHaloPosition *previous)
{
    if (x < 0 || y < 0)
    {
        return;
    }
    x = x < visible.maxhscroll ? x : visible.maxhscroll;
    y = y < visible.maxscroll ? y : visible.maxscroll - 1;
    const double current_x = visible.hscroll;
    const double current_y = visible.scroll - 1;
    if (x == current_x && y == current_y)
    {
        return;
    }
    if (previous && ((x == previous->x && y == previous->y) ||
        (x == previous->x && std::fabs(y - previous->y) <= FVM_TEXT_HALO_SCREENS * previous->rows) ||
        (y == previous->y && std::fabs(x - previous->x) <= FVM_TEXT_HALO_SCREENS * previous->columns)))
    {
        return;
    }
    for (unsigned i = 0; i < request.count; ++i)
    {
        const FVM_TextFieldScrollInfo &scheduled = request.pages[i];
        if (scheduled.offset_x == -x && scheduled.offset_y == -y * visible.line_height)
        {
            return;
        }
    }
    FVM_TextFieldScrollInfo view = visible;
    view.offset_x = -x;
    view.offset_y = -y * visible.line_height;
    request.pages[request.count++] = view;
}


/* EN: Freeze foreground ink ranges without retaining markup or script objects.
 * RU: Скопировать диапазоны цветов без удержания разметки или объектов VM. */
bool text_halo_inks(FVM_Object &object, const Field &field, double rgb, FVM_TextHalo &request)
{
    if (!field_markup(field))
    {
        return true;
    }
    try
    {
        fvm_detail::vector<FVM_TextHTMLRun> runs;
        if (fvm_text_html_runs(&object, field.text_size, runs) != FVM_OK)
        {
            return false;
        }
        for (size_t i = 0; i < runs.size(); ++i)
        {
            const FVM_TextHTMLRun &run = runs[i];
            if (fvm_text_range_underlined(run.underline, field.current.underline))
            {
                return false;
            }
            const unsigned long color = run.rgb == FVM_TEXT_HTML_DEFAULT_RGB ? (unsigned long)rgb : run.rgb;
            const unsigned long key = color + (unsigned long)run.underline * (FVM_TEXT_HTML_DEFAULT_RGB + 1UL);
            size_t ink = 0;
            while (ink < request.inks.size() && request.inks[ink].key != key)
            {
                ++ink;
            }
            if (ink == request.inks.size())
            {
                if (ink == FVM_TEXT_HALO_MAX_INKS)
                {
                    return false;
                }
                FVM_TextHaloInk entry;
                entry.key = key;
                request.inks.push_back(entry);
            }
            const FVM_TextPathRange range = {run.first, run.last};
            request.inks[ink].runs.push_back(range);
        }
        return true;
    }
    catch (const std::bad_alloc &)
    {
        return false;
    }
}


/* EN: Compare the projection and viewport stride before retaining an older lookahead grid.
 * RU: Сравнить преобразование и шаг экрана перед сохранением старого окна подготовки. */
bool matching_text_halo(const TextHaloPosition &old, const TextHaloPosition &next)
{
    return old.valid && old.rows == next.rows && old.columns == next.columns &&
        old.line_height == next.line_height && old.antialias == next.antialias &&
        old.world.xx == next.world.xx && old.world.yy == next.world.yy &&
        old.world.x0 == next.world.x0 && old.world.y0 == next.world.y0 &&
        old.world.xy == next.world.xy && old.world.yx == next.world.yx;
}
}


/* EN: Prepare three screens along each axis using the context's separate native worker.
 * RU: Готовить три экрана по каждой оси в отдельном нативном потоке контекста. */
void fvm_textfield_prepare_halo(FVM_Context &context, FVM_Object &object, const FVM_Affine &world,
    const FVM_TextFieldScrollInfo &viewport, const FVM_MovieRaster &recording, double rgb)
{
    Field &field = *static_cast<Field *>(object.resource);
    if (!field.layout || !field.multiline || field.current.underline ||
        object.properties.find("colorRuns") != object.properties.end() ||
        (!field.wrap && (field.current.alignment == FVM_TEXT_ALIGN_CENTER ||
                         field.current.alignment == FVM_TEXT_ALIGN_RIGHT)) ||
        world.xy || world.yx || !(world.xx > 0) || !(world.yy > 0) ||
        viewport.clip_width < 1 || viewport.clip_height < 1 ||
        (viewport.maxscroll <= 1 && !viewport.maxhscroll))
    {
        return;
    }
    const double left = viewport.clip_x * world.xx + world.x0;
    const double top = viewport.clip_y * world.yy + world.y0;
    const double right = (viewport.clip_x + viewport.clip_width) * world.xx + world.x0;
    const double bottom = (viewport.clip_y + viewport.clip_height) * world.yy + world.y0;
    if (left != std::floor(left) || top != std::floor(top) || right != std::floor(right) ||
        bottom != std::floor(bottom))
    {
        return;
    }
    const double rows = viewport.bottom_scroll - viewport.scroll + 1;
    const double columns = std::floor(viewport.clip_width);
    const double x = std::floor(viewport.hscroll / columns) * columns;
    const double y = std::floor((viewport.scroll - 1) / rows) * rows;
    const bool antialias = context.stage_quality != FVM_STAGE_QUALITY_LOW;
    const TextHaloPosition position = {world, x, y, rows, columns, viewport.line_height, antialias, true};
    const TextHaloPosition *previous = matching_text_halo(field.halo, position) ? &field.halo : 0;
    if (previous && previous->x == x && previous->y == y)
    {
        return;
    }
    FVM_TextHalo request = {};
    if (!fvm_movie_raster_extent(&recording, request.width, request.height))
    {
        return;
    }
    for (unsigned distance = 1; distance <= FVM_TEXT_HALO_SCREENS; ++distance)
    {
        if (!previous || previous->y != y)
        {
            append_text_halo(request, viewport, x, y - distance * rows, previous);
            append_text_halo(request, viewport, x, y + distance * rows, previous);
        }
        if (!previous || previous->x != x)
        {
            append_text_halo(request, viewport, x - distance * columns, y, previous);
            append_text_halo(request, viewport, x + distance * columns, y, previous);
        }
    }
    if (!request.count)
    {
        field.halo = position;
        return;
    }
    if (!text_halo_inks(object, field, rgb, request))
    {
        return;
    }
    if (!context.text_halo_cache)
    {
        context.text_halo_cache = fvm_raster_cache_create(context.runtime->config.memory_limit_bytes, true);
    }
    if (context.text_halo_cache)
    {
        request.cache = context.text_halo_cache;
        request.layout = field.layout;
        request.world = world;
        request.line_shift = field.current.left_margin + field.current.block_indent;
        request.antialias = antialias;
        if (fvm_text_halo_submit(&context.text_halo_queue, request) == FVM_OK)
        {
            field.halo = position;
        }
    }
}
#endif
