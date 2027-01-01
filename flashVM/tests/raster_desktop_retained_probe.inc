/* Copyright (c) 2026 bhgv
 * EN: Compare retained desktop pixels with fresh capture and exercise bounded window motion.
 * RU: Сравнить кэш рабочего стола с новой записью и проверить локальный перенос окна.
 */


/* EN: Capture the fixture's root with the supplied surface extent and owner policy.
 * RU: Записать корень теста с заданными размерами поверхности и политикой владельца. */
FVM_MovieRaster *capture_desktop_test(FVM_Context *context, FVM_Object *root, const FVM_RasterSurface &surface,
    const FVM_DesktopCapture &policy)
{
    const FVM_Affine camera = {1, 0, 0, 1, 0, 0};
    const FVM_RasterColor background = {236, 241, 238, 255};
    FVM_MovieRaster *picture = 0;
    expect(fvm_movie_raster_capture_desktop(context, root, &camera, surface.width, surface.height, background,
        &policy, &picture) == FVM_OK && picture, "capture the desktop on its owner");
    return picture;
}


/* EN: Mark a fixture clip with a distinct pane key and the supplied position.
 * RU: Пометить клип теста отдельным ключом окна и заданным положением. */
void mark_desktop_test(FVM_Context *context, FVM_Object *clip, unsigned key, double x, double y)
{
    number(context, clip, "_dragRasterKey", key);
    number(context, clip, "_dragRasterWidth", 24);
    number(context, clip, "_dragRasterHeight", 12);
    number(context, clip, "_x", x);
    number(context, clip, "_y", y);
}


/* EN: Compare regional motion over the displayed surface with full previews in the reference buffer.
 * RU: Сравнить локальные обновления показанной поверхности с полными кадрами в эталонном буфере. */
void retained_drag_test(FVM_MovieRaster *base, FVM_RasterSurface &current, FVM_RasterSurface &reference)
{
    FVM_MovieDrag *drag = 0;
    expect(fvm_movie_drag_prepare(base, 1, &drag) == FVM_OK && drag, "freeze one window for motion");
    const FVM_DesktopDragPose poses[] = {{0, 0, 0, 0}, {8, 2, 0, 0}, {-7, 5, 0, 0},
        {0, 0, 1, 0}, {5, 4, 0, 1}, {-2, -3, 0, 1}, {0, 0, 0, 0}};
    for (size_t i = 1; i < sizeof(poses) / sizeof(poses[0]); ++i)
    {
        const FVM_DesktopDragPose &pose = poses[i];
        int edges[4];
        expect(fvm_movie_drag_draw_damage(drag, &poses[i - 1], &pose, &current, edges) == FVM_OK &&
            fvm_movie_drag_draw(drag, pose.dx, pose.dy, pose.hidden, pose.resize, &reference) == FVM_OK,
            "compose movement from the old and new window footprints");
        expect(edges[2] - edges[0] < (int)current.width && edges[3] - edges[1] < (int)current.height,
            "present a strict subset of the desktop for movement and resize");
        expect(!std::memcmp(current.pixels, reference.pixels, current.height * current.stride),
            "match full preview pixels through movement, hiding and resize");
    }
    fvm_movie_drag_destroy(drag);
}


/* EN: Replace pane 1 with the same paint again and verify a cache hit against the uncached pixels.
 * RU: Повторить отрисовку панели 1, проверить попадание в кэш и сравнить с пикселями без кэша. */
void retained_prefix_hit(FVM_Context *context, FVM_Object *pane, FVM_MovieRaster *base, FVM_RasterCache *cache,
    const FVM_Affine &transform, FVM_RasterColor background, FVM_RasterSurface &actual, const FVM_RasterSurface &reference)
{
    FVM_MovieRaster *overlay = 0;
    const unsigned long hits = fvm_raster_cache_hits(cache);
    expect(fvm_movie_raster_capture(context, pane, &transform, actual.width, actual.height, background, &overlay) == FVM_OK &&
        fvm_movie_raster_overlay_backdrop(overlay, base, 1, 1) &&
        fvm_movie_raster_patch_desktop(overlay, &actual) == FVM_OK && fvm_raster_cache_hits(cache) == hits + 1 &&
        !std::memcmp(actual.pixels, reference.pixels, actual.stride * actual.height),
        "reuse unchanged translucent pane pixels exactly, including padded rows");
    fvm_movie_raster_destroy(overlay);
}


/* EN: Compare each complete patch with fresh composition, including the translucent overlap.
 * RU: Сравнить каждое полное обновление с новой композицией, включая полупрозрачное перекрытие. */
void retained_bitmap_step(FVM_Context *context, FVM_Object *root, FVM_Object *pane, FVM_MovieRaster *base,
    FVM_RasterSurface &actual, FVM_RasterSurface &reference, bool reuse)
{
    const FVM_Affine camera = {1, 0, 0, 1, 0, 0};
    const FVM_RasterColor background = {236, 241, 238, 255};
    FVM_MovieRaster *overlay = 0;
    expect(fvm_movie_raster_capture(context, pane, &camera, actual.width, actual.height, background, &overlay) == FVM_OK &&
        fvm_movie_raster_overlay_backdrop(overlay, base, 1, 1) &&
        fvm_movie_raster_patch_desktop(overlay, &actual) == FVM_OK &&
        (fvm_movie_raster_patch_reused_bitmap(overlay) != 0) == reuse, "match the expected complete bitmap hit or miss");
    const FVM_DesktopCapture fresh = {};
    number(context, pane, "_retainPanePixels", 0);
    FVM_MovieRaster *redrawn = capture_desktop_test(context, root, reference, fresh);
    expect(fvm_movie_raster_draw_desktop(redrawn, &reference) == FVM_OK &&
        !std::memcmp(actual.pixels, reference.pixels, actual.stride * actual.height),
        "cached or redrawn pane matches fresh compositing and row padding");
    fvm_movie_raster_destroy(redrawn);
    fvm_movie_raster_destroy(overlay);
    number(context, pane, "_retainPanePixels", 1);
}


/* EN: Verify reuse, overlap, ownership and subpixel fallback through the fixture's VM context.
 * RU: Проверить переиспользование, перекрытие, владение и дробный сдвиг через контекст VM теста. */
void retained_desktop_test(FVM_Context *context)
{
    FVM_Object *root = 0;
    expect(fvm_construct(context, "MovieClip", 0, 0, &root) == FVM_OK &&
        fvm_gc_pin(context, root) == FVM_OK, "create the retained desktop");
    FVM_Value args[2];
    fvm_value_string(args, "table");
    fvm_value_number(args + 1, 1);
    FVM_Value table = call(context, root, "createEmptyMovieClip", 2, args);
    number(context, table.object, "_dragRasterKey", FVM_DESKTOP_RASTER_WINDOWS);
    FVM_Value first = add_clip(context, table.object, "first", 1, 23, 100);
    FVM_Value second = add_clip(context, table.object, "second", 2, 21, 60);
    FVM_Value third = add_clip(context, table.object, "third", 3, 19, 85);
    mark_desktop_test(context, first.object, 1, 14, 11);
    mark_desktop_test(context, second.object, 2, 17, 15);
    mark_desktop_test(context, third.object, 3, 48, 9);
    FVM_Value inside = add_clip(context, first.object, "inside", 1, 20, 45);
    FVM_Value rectangle[4], crop;
    fvm_value_number(rectangle, 1);
    fvm_value_number(rectangle + 1, 1);
    fvm_value_number(rectangle + 2, 16);
    fvm_value_number(rectangle + 3, 8);
    expect(fvm_construct(context, "flash.geom.Rectangle", 4, rectangle, &crop.object) == FVM_OK,
        "create the pane's internal viewport");
    crop.type = FVM_VALUE_OBJECT;
    FVM_Object *display = 0;
    expect(fvm_movieclip_storage::state(inside.object, display) == FVM_OK, "read the pane's display state");
    display->properties[fvm_movieclip_viewport::Scroll] = crop;
    double viewport[4];
    expect(fvm_movieclip_viewport::rectangle(*display, viewport), "install the pane's internal viewport");
    const FVM_Value rows = add_clip(context, root, "rows", 2, 20, 85);
    const FVM_Value row = add_clip(context, rows.object, "result", 1, 16, 55);
    mark_desktop_test(context, rows.object, FVM_DESKTOP_RASTER_PROJECT_ROWS, 24, 15);
    number(context, rows.object, "_projectRowsRevision", 1);
    const unsigned width = 91, height = 68, stride = (width + 2) * 4;
    unsigned char pixels[stride * height], expected[stride * height];
    std::memset(pixels, 0, sizeof(pixels));
    std::memset(expected, 0, sizeof(expected));
    FVM_RasterSurface actual = {pixels, width, height, stride};
    FVM_RasterSurface reference = {expected, width, height, stride};
    const FVM_DesktopCapture fresh = {};
    FVM_MovieRaster *base = capture_desktop_test(context, root, actual, fresh);
    FVM_RasterCache *pane_cache = fvm_raster_cache_create(0);
    expect(pane_cache != 0, "allocate shared pane bitmap cache");
    fvm_movie_raster_pane_cache(base, pane_cache);
    fvm_raster_cache_release(pane_cache);
    expect(fvm_movie_raster_draw_desktop(base, &actual) == FVM_OK, "build the initial desktop planes");
    number(context, first.object, "_retainPanePixels", 1);
    retained_bitmap_step(context, root, first.object, base, actual, reference, false);
    number(context, inside.object, "_alpha", 65);
    retained_bitmap_step(context, root, first.object, base, actual, reference, false);
    number(context, inside.object, "_alpha", 100);
    retained_bitmap_step(context, root, first.object, base, actual, reference, true);
    retained_drag_test(base, actual, reference);

    // Repaint one child window and move two clean ones, keeping overlap and paint order.
    number(context, first.object, "_x", 19);
    number(context, second.object, "_alpha", 72);
    number(context, third.object, "_y", 13);
    const unsigned dirty[] = {2};
    const unsigned clean[] = {1, 3, FVM_DESKTOP_RASTER_PROJECT_ROWS};
    const FVM_DesktopCapture reuse = {base, dirty, 1, clean, 3, 0};
    FVM_MovieRaster *updated = capture_desktop_test(context, root, actual, reuse);
    FVM_MovieRaster *uncached = capture_desktop_test(context, root, reference, fresh);
    expect(fvm_movie_raster_reused_panes(updated) == 3 && fvm_movie_raster_reused_project_rows(updated),
        "substitute two clean windows and the fixed list during capture");
    fvm_movie_raster_destroy(base);
    FVM_DesktopRasterStats stats;
    expect(fvm_movie_raster_draw_desktop_profiled(updated, &actual, &stats) == FVM_OK &&
        fvm_movie_raster_draw_desktop(uncached, &reference) == FVM_OK &&
        !std::memcmp(pixels, expected, sizeof(pixels)), "match fresh pixels and padding after a scoped refresh");
    fvm_movie_raster_destroy(uncached);

    number(context, first.object, "_x", 19.5);
    number(context, row.object, "_x", 5);
    number(context, rows.object, "_projectRowsRevision", 2);
    const FVM_DesktopCapture fractional = {updated, 0, 0, clean, 3, 0};
    FVM_MovieRaster *shifted = capture_desktop_test(context, root, actual, fractional);
    expect(fvm_movie_raster_reused_panes(shifted) == 1 && !fvm_movie_raster_reused_project_rows(shifted),
        "reject a fractional shift and stale result rows while keeping the other clean pane");
    uncached = capture_desktop_test(context, root, reference, fresh);
    expect(fvm_movie_raster_draw_desktop(shifted, &actual) == FVM_OK &&
        fvm_movie_raster_draw_desktop(uncached, &reference) == FVM_OK &&
        !std::memcmp(pixels, expected, sizeof(pixels)), "match fresh pixels after fractional motion and a list revision");
    fvm_movie_raster_destroy(updated);
    fvm_movie_raster_destroy(shifted);
    fvm_movie_raster_destroy(uncached);
    expect(fvm_gc_unpin(context, root) == FVM_OK, "release the live desktop fixture");
}
