/* Copyright (c) 2026 bhgv
 * EN: Paint script-supplied colors over a single shaped TextField.
 * RU: Рисование цветов из скрипта по единой раскладке TextField.
 */

/* [GC:] EN: Read copied scalar palette indices and build byte-aligned runs
 * without borrowing owner values across raster submission. Invalid data
 * selects the ordinary uniform ink. Byte geometry uses one shared layout.
 * RU: Прочитать индексы палитры для скаляров и собрать байтовые диапазоны.
 * Растровая задача получает копии. При ошибке используется обычный цвет.
 * Все контуры используют одну раскладку. */
bool text_color_runs(FVM_Context *c, FVM_Object *field, double *palette,
                     fvm_detail::vector<FVM_TextPathRange> *runs)
{
    FVM_Value colors, mask, text;
    if (fvm_object_get(c, field, "colorRuns", &colors) != FVM_OK || colors.type != FVM_VALUE_OBJECT ||
        fvm_object_get(c, colors.object, "0", &mask) != FVM_OK || mask.type != FVM_VALUE_STRING ||
        fvm_object_get(c, field, "text", &text) != FVM_OK || text.type != FVM_VALUE_STRING)
    {
        return false;
    }

    static const char *names[] = {"1", "2", "3", "4", "5"};
    for (unsigned int ink = 0; ink < sizeof(names) / sizeof(names[0]); ++ink)
    {
        FVM_Value value;
        if (fvm_object_get(c, colors.object, names[ink], &value) != FVM_OK ||
            value.type != FVM_VALUE_NUMBER || !(value.number >= 0 && value.number <= 0xffffff) ||
            std::floor(value.number) != value.number)
        {
            return false;
        }
        palette[ink] = value.number;
    }

    const size_t count = fvm_value_string_size(&mask);
    const size_t size = fvm_value_string_size(&text);
    if (!count || count > 8192 || size < count || size > 4 * count)
    {
        return false;
    }
    size_t byte = 0;
    for (size_t scalar = 0; scalar < count; ++scalar)
    {
        const unsigned int ink = (unsigned char)mask.string[scalar] - '0';
        if (ink >= sizeof(names) / sizeof(names[0]) || byte == size)
        {
            return false;
        }
        const size_t first = byte++;
        while (byte < size && ((unsigned char)text.string[byte] & 0xc0U) == 0x80U)
        {
            ++byte;
        }
        if (!runs[ink].empty() && runs[ink].back().last == first)
        {
            runs[ink].back().last = byte;
        }
        else
        {
            const FVM_TextPathRange range = {first, byte};
            runs[ink].push_back(range);
        }
    }
    return byte == size;
}


/* EN: Paint the validated palette with the field's one layout and normal clip.
 * RU: Нарисовать проверенную палитру с единой раскладкой и обычным отсечением. */
FVM_Result paint_text_colors(FVM_Context *c, FVM_Object *field, const FVM_Affine &world,
    const FVM_TextFieldScrollInfo &viewport, const ColorAffine &transform,
    FVM_RasterSurface *surface, FVM_RasterSurface *coverage, FVM_MovieRaster *recording, bool &painted)
{
    double palette[5];
    fvm_detail::vector<FVM_TextPathRange> runs[5];
    painted = text_color_runs(c, field, palette, runs);
    FVM_Result result = FVM_OK;
    for (unsigned int ink = 0; painted && result == FVM_OK && ink < sizeof(runs) / sizeof(runs[0]); ++ink)
    {
        if (runs[ink].empty())
        {
            continue;
        }
        FVM_Path *path = 0;
        fvm_detail::vector<size_t> row_ends;
        result = fvm_textfield_visible_path(c, field, &runs[ink][0], runs[ink].size(), &path,
            recording ? &row_ends : 0);
        OwnedPath owner(path);
        if (result == FVM_OK && fvm_path_count(path))
        {
            result = paint_text_layer(c, path, world, viewport, color(palette[ink], 100, transform),
                surface, recording, &row_ends);
            if (result == FVM_OK && coverage)
            {
                const FVM_RasterColor opaque = {255, 255, 255, 255};
                result = paint_text_layer(c, path, world, viewport, opaque, coverage);
            }
        }
    }
    return result;
}
