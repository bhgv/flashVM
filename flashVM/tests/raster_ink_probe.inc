/* Copyright (c) 2026 bhgv
 * EN: Verify incremental stroke coverage on an independently captured table.
 * RU: Проверить накопление мазка на независимой записи стола.
 */


/* EN: Stamp into the table fixture's pane at x=4, y=2 and check its pixels.
 * RU: Нанести мазок на панель фикстуры в x=4, y=2 и сверить пиксели. */
void table_ink(FVM_Context *context, FVM_Object *root, FVM_Object *other, const FVM_Affine &transform,
    FVM_RasterColor background, FVM_RasterSurface &surface)
{
    FVM_MovieRaster *desktop = 0;
    FVM_MovieInk *ink = 0;
    FVM_DesktopDamage pane;
    pane.index = (size_t)-1;
    expect(fvm_movie_raster_capture(context, root, &transform, surface.width, surface.height, background, &desktop) == FVM_OK &&
        fvm_movie_raster_draw_desktop(desktop, &surface) == FVM_OK &&
        fvm_movie_raster_pane_damage(desktop, 1, &pane), "prepare a fresh retained pane for ink");
    const FVM_StrokeSegment first = {6.1, 4.4, 11.9, 4.4};
    const FVM_StrokeSegment next = {11.9, 4.4, 15.9, 4.4};
    const int rect[4] = {4, 2, 17, 7};
    const size_t bytes = surface.height * surface.stride;
    const size_t inside = 4 * surface.stride + 8 * 4;
    const size_t tip = 4 * surface.stride + 14 * 4;
    const size_t edge = 3 * surface.stride + 8 * 4;
    const unsigned long blue = 0x2066e0;
    std::memset(surface.pixels, 0x7f, bytes);
    expect(fvm_movie_raster_ink(desktop, &pane, &ink, 1, blue, 1.1, &first, 1, &surface, rect) &&
        surface.pixels[inside + 2] == 0xe0 && surface.pixels[edge + 2] > 0 &&
        surface.pixels[edge + 2] < 0xe0 && surface.pixels[tip + 2] == 0 && surface.pixels[0] == 0x7f,
        "stamp an opaque round center and softened edge inside the requested rectangle");
    std::vector<unsigned char> previous(surface.pixels, surface.pixels + bytes);
    expect(fvm_movie_raster_ink(desktop, &pane, &ink, 1, blue, 1.1, &first, 1, &surface, rect) &&
        !std::memcmp(&previous[0], surface.pixels, bytes), "retracing cannot darken the edge");
    FVM_MovieRaster *neighbor = 0;
    expect(fvm_movie_raster_capture(context, other, &transform, surface.width, surface.height, background, &neighbor) == FVM_OK &&
        fvm_movie_raster_overlay_backdrop(neighbor, desktop, 2, 1), "retain this ink tile for a neighboring pane");
    expect(fvm_movie_raster_ink(desktop, &pane, &ink, 1, blue, 1.1, &next, 1, &surface, rect) &&
        surface.pixels[tip + 2] == 0xe0 && surface.pixels[edge + 2] == previous[edge + 2],
        "extending the stroke preserves the already settled edge");
    expect(fvm_movie_raster_draw_desktop(neighbor, &surface) == FVM_OK && surface.pixels[tip + 2] == previous[tip + 2],
        "a neighboring raster snapshot can still read the older ink");
    fvm_movie_raster_destroy(neighbor);
    fvm_movie_raster_ink_destroy(ink);
    fvm_movie_raster_destroy(desktop);
}
