/* Copyright (c) 2026 bhgv
 * EN: Paint HTML color ranges and field decorations through the native text painter.
 * RU: Отрисовка цветов HTML и оформления поля нативным растеризатором текста.
 */


/* [GC:] EN: Group authored ranges by ink and underline using one shaped layout.
 * RU: Собрать диапазоны по цвету и подчёркиванию, используя общую раскладку. */
FVM_Result paint_html_colors(FVM_Context *context, FVM_Object *field, const FVM_Affine &world,
    const FVM_TextFieldScrollInfo &viewport, const ColorAffine &transform, double rgb, double opacity,
    FVM_RasterSurface *surface, FVM_RasterSurface *coverage, FVM_MovieRaster *recording, bool &painted)
{
    painted = false;
    if (field->properties.find(FVM_TEXT_HTML_STATE) == field->properties.end())
    {
        return FVM_OK;
    }
    FVM_Value text;
    FVM_Result result = fvm_object_get(context, field, "text", &text);
    if (result != FVM_OK)
    {
        return result;
    }
    fvm_detail::vector<FVM_TextHTMLRun> runs;
    result = fvm_text_html_runs(field, fvm_value_string_size(&text), runs);
    if (result != FVM_OK || runs.empty())
    {
        return result;
    }
    typedef fvm_detail::map<unsigned long, fvm_detail::vector<FVM_TextPathRange> > Palette;
    Palette palette[FVM_TEXT_UNDERLINE_OFF + 1];
    for (size_t i = 0; i < runs.size(); ++i)
    {
        const FVM_TextPathRange span = {runs[i].first, runs[i].last};
        const unsigned long ink = runs[i].rgb == FVM_TEXT_HTML_DEFAULT_RGB ? (unsigned long)rgb : runs[i].rgb;
        palette[runs[i].underline][ink].push_back(span);
    }
    painted = true;
    for (unsigned underlined = 0; underlined < sizeof(palette) / sizeof(palette[0]); ++underlined)
    {
        const Palette &spans = palette[underlined];
        for (Palette::const_iterator ink = spans.begin(); ink != spans.end(); ++ink)
        {
            FVM_Path *path = 0;
            fvm_detail::vector<size_t> row_ends;
            result = fvm_textfield_html_visible_path(context, field, ink->second.begin(),
                ink->second.size(), static_cast<FVM_TextRangeUnderline>(underlined), &path, recording ? &row_ends : 0);
            OwnedPath owner(path);
            if (result == FVM_OK && fvm_path_count(path))
            {
                result = paint_text_layer(context, path, world, viewport, color(ink->first, opacity, transform),
                    surface, recording, &row_ends);
                if (result == FVM_OK && coverage)
                {
                    const FVM_RasterColor opaque = {255, 255, 255, 255};
                    result = paint_text_layer(context, path, world, viewport, opaque, coverage);
                }
            }
            if (result != FVM_OK)
            {
                return result;
            }
        }
    }
    return FVM_OK;
}


/* EN: Add a nonempty axis-aligned rectangle to a field-local path.
 * RU: Добавить непустой прямоугольник в локальный контур поля. */
FVM_Result text_box(FVM_Path *path, double x, double y, double width, double height)
{
    if (width <= 0 || height <= 0)
    {
        return FVM_OK;
    }
    const double xs[] = {x, x + width, x + width, x, x};
    const double ys[] = {y, y, y + height, y + height, y};
    for (unsigned i = 0; i < sizeof(xs) / sizeof(xs[0]); ++i)
    {
        FVM_PathCommand vertex = {};
        vertex.verb = !i ? FVM_PATH_MOVE : i == 4 ? FVM_PATH_CLOSE : FVM_PATH_LINE;
        vertex.x[0] = xs[i];
        vertex.y[0] = ys[i];
        const FVM_Result result = fvm_path_add(path, &vertex);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return FVM_OK;
}


/* [GC:] EN: Paint a field's frame or background before text and cursor layers.
 * RU: Нарисовать рамку или фон поля перед текстом и курсором. */
FVM_Result paint_text_box(FVM_Context *context, FVM_Object *field, const FVM_Affine &world,
    const ColorAffine &transform, FVM_RasterSurface *surface, FVM_MovieRaster *recording)
{
    const char *names[] = {"background", "border"};
    const char *colors[] = {"backgroundColor", "borderColor"};
    double width = 0;
    double height = 0;
    for (unsigned i = 0; i < sizeof(names) / sizeof(names[0]); ++i)
    {
        const Properties::const_iterator flag = field->properties.find(names[i]);
        if (flag == field->properties.end() || flag->second.type != FVM_VALUE_BOOLEAN || !flag->second.boolean)
        {
            continue;
        }
        double rgb = 0;
        FVM_Result result = numeric(context, field, colors[i], rgb);
        if (result == FVM_OK)
        {
            result = numeric(context, field, "_width", width);
        }
        if (result == FVM_OK)
        {
            result = numeric(context, field, "_height", height);
        }
        if (result != FVM_OK)
        {
            return result;
        }
        if (!(rgb >= 0 && rgb <= 0xffffff) || width <= 0 || height <= 0)
        {
            continue;
        }
        FVM_Path *path = 0;
        result = fvm_path_create(&path);
        OwnedPath owner(path);
        if (result == FVM_OK && !i)
        {
            result = text_box(path, 0, 0, width, height);
        }
        else if (result == FVM_OK)
        {
            const double a = width < 1 ? width : 1;
            const double b = height < 1 ? height : 1;
            const double edges[][4] = {{0, 0, width, b}, {0, height - b, width, b},
                {0, b, a, height - 2 * b}, {width - a, b, a, height - 2 * b}};
            for (unsigned edge = 0; result == FVM_OK && edge < sizeof(edges) / sizeof(edges[0]); ++edge)
            {
                result = text_box(path, edges[edge][0], edges[edge][1], edges[edge][2], edges[edge][3]);
            }
        }
        if (result == FVM_OK)
        {
            FVM_TextFieldScrollInfo view = {};
            view.clip_width = width;
            view.clip_height = height;
            result = paint_text_layer(context, path, world, view, color(rgb, 100, transform), surface, recording);
        }
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return FVM_OK;
}
