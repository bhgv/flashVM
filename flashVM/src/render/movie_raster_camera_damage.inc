/* Copyright (c) 2026 bhgv
 * EN: Limit scroll output to moved cached contents and the viewport outline.
 * RU: Ограничить вывод прокрутки сдвинутым кэшем и рамкой миникарты.
 */

/* EN: Bound the simple minimap indicator, or keep the full-frame path for effects.
 * RU: Ограничить простой контур миникарты. Для эффектов сохранить полный кадр. */
static bool camera_indicator_bounds(const FVM_MovieRaster &indicator, int rect[4])
{
    for (size_t i = 0; i < indicator.paints.size(); ++i)
    {
        if (indicator.paints[i]->kind != Solid)
        {
            return false;
        }
    }
    std::memset(rect, 0, sizeof(int) * 4);
    if (indicator.paints.empty())
    {
        return true;
    }
    const FVM_PathBounds box = measure_paints(indicator).coverage;
    const double edges[] = {std::floor(box.x_min) - 2, std::floor(box.y_min) - 2,
        std::ceil(box.x_max) + 2, std::ceil(box.y_max) + 2};
    for (unsigned i = 0; i < 4; ++i)
    {
        const double limit = i % 2 ? indicator.height : indicator.width;
        rect[i] = (int)(std::max)(0.0, (std::min)(limit, edges[i]));
    }
    return true;
}


/* EN: Accumulate a clipped half-open rectangle in stage pixels.
 * RU: Добавить к области прямоугольник, обрезанный по границам сцены. */
static void camera_add_damage(const FVM_MovieRaster &base, int damage[4], int l, int t, int r, int b)
{
    l = (std::max)(0, l);
    t = (std::max)(0, t);
    r = (std::min)((int)base.width, r);
    b = (std::min)((int)base.height, b);
    if (l >= r || t >= b)
    {
        return;
    }
    if (damage[0] == damage[2])
    {
        damage[0] = l;
        damage[1] = t;
        damage[2] = r;
        damage[3] = b;
        return;
    }
    damage[0] = (std::min)(damage[0], l);
    damage[1] = (std::min)(damage[1], t);
    damage[2] = (std::max)(damage[2], r);
    damage[3] = (std::max)(damage[3], b);
}


/* EN: Identify pixels a moved cached tile can uncover or cover in this viewport.
 * RU: Найти участки, которые сдвинутая плитка может открыть или перекрыть. */
static void camera_moved_tiles(const FVM_MovieCamera &camera, int dx, int dy, int damage[4])
{
    const FVM_MovieRaster &base = *camera.base;
    for (size_t i = 0; i < base.panes.size(); ++i)
    {
        const PaneTile &tile = *base.panes[i];
        if (!tile.hidden)
        {
            const int w = (int)tile.plane.surface.width, h = (int)tile.plane.surface.height;
            const int l = tile.mark.x + camera.shown_x, t = tile.mark.y + camera.shown_y;
            const int x = tile.mark.x + dx, y = tile.mark.y + dy;
            camera_add_damage(base, damage, l, t, l + w, t + h);
            camera_add_damage(base, damage, x, y, x + w, y + h);
        }
    }
}


/* EN: Patch only the union of moved panes and outline, using the shifted cached
 * pixels and fixed backdrop. The caller retains the rest of the final frame.
 * RU: Обновить область сдвинутых окон и рамки из готовых пикселей и
 * неподвижного фона. Остальные пиксели готового кадра остаются у вызывающего. */
static FVM_Result camera_patch_frame(const FVM_MovieCamera &camera, const FVM_MovieRaster &indicator,
    FVM_RasterSurface &target, bool has_panes, int dx, int dy, const int recent[4], int damage[4])
{
    const FVM_MovieRaster &base = *camera.base;
    std::memset(damage, 0, sizeof(int) * 4);
    camera_add_damage(base, damage, camera.outline[0], camera.outline[1], camera.outline[2], camera.outline[3]);
    camera_add_damage(base, damage, recent[0], recent[1], recent[2], recent[3]);
    if (dx != camera.shown_x || dy != camera.shown_y)
    {
        camera_moved_tiles(camera, dx, dy, damage);
    }
    const int x = damage[0], y = damage[1];
    const unsigned w = (unsigned)(damage[2] - x), h = (unsigned)(damage[3] - y);
    if (!w || !h)
    {
        return FVM_OK;
    }
    FVM_RasterSurface tile = {target.pixels + y * target.stride + x * camera_bytes_per_pixel, w, h, target.stride};
    const bool ready_background = has_panes && camera.flat;
    const FVM_RasterSurface &source = ready_background ? camera.table_pixels.surface : camera.stage.surface;
    for (unsigned row = 0; row < h; ++row)
    {
        std::memcpy(tile.pixels + row * tile.stride, source.pixels + (row + y) * source.stride +
            x * camera_bytes_per_pixel, w * camera_bytes_per_pixel);
    }
    if (has_panes && !ready_background)
    {
        fvm_raster_over(&tile, &camera.table_pixels.surface, -x, -y);
    }
    fvm_raster_over(&tile, &camera.rail.surface, -x, -y);
    const FVM_Result result = replay(&indicator, &tile, -x, -y, 0);
    if (result == FVM_OK && camera.cover.surface.pixels)
    {
        fvm_raster_over(&tile, &camera.cover.surface, -x, -y);
    }
    return result;
}
