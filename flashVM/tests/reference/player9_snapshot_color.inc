/* Copyright (c) 2026 bhgv
 * EN: Check the real paint of authored text and its selection by sampling a raster surface.
 * RU: Проверить цвет авторского текста и выделения по пикселям растровой поверхности.
 */


/* EN: Admit the two external operations required to mutate the active selection.
 * RU: Разрешить два внешних вызова, меняющих активное выделение. */
FVM_Result selection_container(FVM_Context *, unsigned int op, const char *, const char *name,
                               unsigned int, const FVM_Value *, FVM_Value *, void *)
{
    return op == FVM_AVM1_EXTERNAL_REGISTER && (!std::strcmp(name, "recolor") || !std::strcmp(name, "clearSelection")) ?
        FVM_OK : FVM_NOT_FOUND;
}


/* EN: Sample the selected glyph's right margin and the unselected margin to its left.
 * RU: Сравнить правую область выделенного глифа с невыделенной областью слева. */
bool selection_pixels(Movie &movie, unsigned long rgb)
{
    const size_t width = 64, height = 100;
    unsigned char rgba[width * height * 4] = {0};
    FVM_RasterSurface target = {rgba, width, height, width * 4};
    const FVM_Affine view = {1, 0, 0, 1, 0, 0};
    if (fvm_movieclip_render_view(movie.context, movie.output.root, &target, &view) != FVM_OK)
    {
        return false;
    }
    const unsigned char *selected = rgba + (75 * width + 54) * 4;
    const unsigned char *unselected = rgba + (75 * width + 36) * 4;
    return !unselected[3] && (rgb ? selected[0] == ((rgb >> 16) & 255U) && selected[1] == ((rgb >> 8) & 255U) &&
        selected[2] == (rgb & 255U) && selected[3] == 255 : !selected[3]);
}


/* EN: Verify selected color, repaint after collection, and removal on the normal render route.
 * RU: Проверить цвет, перекраску после сборки и снятие выделения штатным выводом. */
bool snapshot_color(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &image)
{
    Movie movie;
    FVM_Result result = movie.load(runtime, mode, image, "selection.swf");
    if (result == FVM_OK)
    {
        result = fvm_avm1_set_external_host(movie.context, selection_container, 0);
    }
    if (result == FVM_OK)
    {
        result = movie.advance();
    }
    FVM_Value ignored;
    const bool painted = result == FVM_OK && selection_pixels(movie, 0x28a75b) &&
        fvm_avm1_external_invoke(movie.context, "recolor", 0, 0, &ignored) == FVM_OK &&
        fvm_gc_collect(movie.context, 0) == FVM_OK && selection_pixels(movie, 0x8062ed) &&
        fvm_avm1_external_invoke(movie.context, "clearSelection", 0, 0, &ignored) == FVM_OK &&
        selection_pixels(movie, 0);
    const char *const traces[] = {"selection b"};
    return movie.match(mode, traces, 1, painted ? FVM_OK : FVM_ERROR);
}
