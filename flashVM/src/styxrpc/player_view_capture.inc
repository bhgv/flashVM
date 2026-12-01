/* Copyright (c) 2026 bhgv
 * EN: Export the current movie viewport to one atomic PPM capture.
 * RU: Сохранить текущий вид фильма одним атомарным снимком PPM.
 */


/* EN: Write exactly one raster to the borrowed PPM stream. Return one on success.
 * RU: Записать один растр в заимствованный поток PPM. Вернуть один при успехе. */
static int write_ppm(FILE *file, const FVM_RasterSurface *surface)
{
    unsigned char row[PAIRED_MAX_PIXELS * PAIRED_RGB_BYTES];
    unsigned int x, y;
    if (fprintf(file, "P6\n%u %u\n255\n", surface->width, surface->height) < 0)
    {
        return 0;
    }
    for (y = 0; y < surface->height; ++y)
    {
        const unsigned char *source = surface->pixels + y * surface->stride;
        for (x = 0; x < surface->width; ++x)
        {
            memcpy(row + x * PAIRED_RGB_BYTES, source + x * PAIRED_RGBA_BYTES, PAIRED_RGB_BYTES);
        }
        if (fwrite(row, PAIRED_RGB_BYTES, surface->width, file) != surface->width)
        {
            return 0;
        }
    }
    return 1;
}


/* EN/RU: See player_view.h. / См. player_view.h. */
int fvm_paired_view_capture(FVM_PairedView *view, FVM_StyxRpcPlayback *playback)
{
    static const char suffix[] = ".tmp.XXXXXX";
    FVM_Context *context;
    FVM_Object *root;
    FVM_Affine viewport;
    size_t length;
    char *temporary;
    FILE *file;
    int fd, good = 0;
    if (!view || !view->capture)
    {
        return 1;
    }
    if (!fvm_styxrpc_playback_scene(playback, &context, &root) ||
        !stage_surface(view, context, &viewport) || !render(&view->surface, context, root, &viewport))
    {
        return 0;
    }
    length = strlen(view->capture);
    temporary = malloc(length + sizeof(suffix));
    if (!temporary)
    {
        return 0;
    }
    memcpy(temporary, view->capture, length);
    memcpy(temporary + length, suffix, sizeof(suffix));
    fd = mkstemp(temporary);
    if (fd >= 0)
    {
        file = fdopen(fd, "wb");
        if (file)
        {
            good = write_ppm(file, &view->surface);
            if (fclose(file))
            {
                good = 0;
            }
        }
        else
        {
            close(fd);
        }
        good = good && rename(temporary, view->capture) == 0;
        if (!good)
        {
            unlink(temporary);
        }
    }
    free(temporary);
    return good;
}
