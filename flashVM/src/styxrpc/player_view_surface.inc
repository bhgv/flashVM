/* Copyright (c) 2026 bhgv
 * EN: Size and paint the paired view surface on the VM owner.
 * RU: Вычислить размер и нарисовать поверхность парного окна в потоке VM.
 */


/* EN: Allocate the native-size surface and copy the translation from authored twips.
 * RU: Выделить буфер размера сцены и скопировать смещение из авторских твипов. */
static int stage_surface(FVM_PairedView *view, FVM_Context *context, FVM_Affine *viewport)
{
    FVM_SWFStageBounds bounds;
    double width, height;
    unsigned int w, h;
    unsigned char *pixels;
    bounds.struct_size = sizeof(bounds);
    if (fvm_swf_stage_bounds(context, &bounds) != FVM_OK)
    {
        return 0;
    }
    width = ((double)bounds.x_max - bounds.x_min) / FVM_SWF_TWIPS_PER_PIXEL;
    height = ((double)bounds.y_max - bounds.y_min) / FVM_SWF_TWIPS_PER_PIXEL;
    if (!(width > 0 && height > 0 && width <= PAIRED_MAX_PIXELS && height <= PAIRED_MAX_PIXELS))
    {
        return 0;
    }
    w = (unsigned int)width;
    h = (unsigned int)height;
    w += w < width;
    h += h < height;
#ifdef FVM_STYXRPC_WINDOW
    observe_canvas(context, &w, &h);
#endif
    if (w != view->surface.width || h != view->surface.height)
    {
        pixels = realloc(view->surface.pixels, (size_t)w * h * PAIRED_RGBA_BYTES);
        if (!pixels)
        {
            return 0;
        }
        view->surface.pixels = pixels;
        view->surface.width = w;
        view->surface.height = h;
        view->surface.stride = (size_t)w * PAIRED_RGBA_BYTES;
    }
    viewport->xx = viewport->yy = 1;
    viewport->xy = viewport->yx = 0;
    viewport->x0 = -(double)bounds.x_min / FVM_SWF_TWIPS_PER_PIXEL;
    viewport->y0 = -(double)bounds.y_min / FVM_SWF_TWIPS_PER_PIXEL;
    return 1;
}


/* EN: Clear the surface to the current stage color, then render the live scene.
 * RU: Очистить буфер цветом сцены, затем отрисовать живое представление. */
static int render(FVM_RasterSurface *surface, FVM_Context *context, FVM_Object *root, const FVM_Affine *viewport)
{
    FVM_RasterColor background = {255, 255, 255, 255};
    FVM_Result status = fvm_stage_get_background(context, &background);
    unsigned int x, y;
    if (status != FVM_OK && status != FVM_NOT_FOUND)
    {
        return 0;
    }
    for (y = 0; y < surface->height; ++y)
    {
        unsigned char *pixel = surface->pixels + y * surface->stride;
        for (x = 0; x < surface->width; ++x, pixel += PAIRED_RGBA_BYTES)
        {
            pixel[0] = background.r;
            pixel[1] = background.g;
            pixel[2] = background.b;
            pixel[3] = background.a;
        }
    }
    status = fvm_movieclip_render_view(context, root, surface, viewport);
    if (status != FVM_OK)
    {
        fprintf(stderr, "flashvm_styx_player: scene raster status %d\n", (int)status);
    }
    return status == FVM_OK;
}
