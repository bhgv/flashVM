/* Copyright (c) 2027 bhgv
 * EN: Shared texture updates for camera frames and both desktop planes.
 * RU: Общее обновление текстур для камеры и обоих слоёв рабочего стола.
 */


/* EN: Find the changed vertical extent of one band in packed retained pixels.
 * RU: Найти изменившиеся строки полосы по сохранённым пикселям без пропусков. */
static SDL_Rect changed_band(const FVM_RasterSurface *surface, const unsigned char *retained,
                             int x, int width)
{
    const size_t pitch = (size_t)surface->width * FVM_DESKTOP_RGBA_BYTES;
    const size_t start = (size_t)x * FVM_DESKTOP_RGBA_BYTES;
    const size_t bytes = (size_t)width * FVM_DESKTOP_RGBA_BYTES;
    int top = 0;
    int bottom = (int)surface->height;
    SDL_Rect rect;
    while (top < bottom && !memcmp(surface->pixels + top * surface->stride + start,
                                  retained + top * pitch + start, bytes))
    {
        ++top;
    }
    while (bottom > top && !memcmp(surface->pixels + (bottom - 1) * surface->stride + start,
                                 retained + (bottom - 1) * pitch + start, bytes))
    {
        --bottom;
    }
    rect.x = x;
    rect.y = top;
    rect.w = width;
    rect.h = bottom - top;
    return rect;
}


/* EN: Update the optional snapshot only after the texture upload succeeds.
 * RU: Обновить необязательный снимок только после успешной передачи в текстуру. */
static int upload_band(SDL_Texture *texture, const FVM_RasterSurface *surface, const SDL_Rect *rect,
                       unsigned char *copy)
{
    const size_t pitch = (size_t)surface->width * FVM_DESKTOP_RGBA_BYTES;
    const size_t x = (size_t)rect->x * FVM_DESKTOP_RGBA_BYTES;
    const unsigned char *source = surface->pixels + rect->y * surface->stride + x;
    int row;
    if (SDL_UpdateTexture(texture, rect, source, (int)surface->stride) != 0)
    {
        return 0;
    }
    for (row = rect->y; copy && row < rect->y + rect->h; ++row)
    {
        memcpy(copy + row * pitch + x, surface->pixels + row * surface->stride + x,
               (size_t)rect->w * FVM_DESKTOP_RGBA_BYTES);
    }
    return 1;
}


/* EN: Optional buffer exchange for packed camera frames.
 * RU: Необязательный обмен буферами для плотно упакованных кадров. */
typedef struct
{
    FVM_DesktopWindow *view; /* Borrowed window / Окно на время вызова. */
    unsigned char *previous; /* Returned owned snapshot / Возвращаемый снимок. */
    int exchange; /* Transfer pixels / Передать пиксели. */
} CameraPresentation;


/* EN: Merge adjacent changed bands. Return -1 on failure, 0 if unchanged, 1 after uploads.
 * RU: Объединить соседние изменённые полосы. Вернуть -1 при ошибке, 0 без изменений, 1 после передачи. */
static int update_changed_bands(SDL_Texture *texture, unsigned char *retained,
    const FVM_RasterSurface *surface, int exchange)
{
    const int width = (int)surface->width;
    SDL_Rect pending = {0, 0, 0, 0};
    int changed = 0;
    int x;
    if (surface->stride == (size_t)width * FVM_DESKTOP_RGBA_BYTES &&
        !memcmp(retained, surface->pixels, surface->stride * surface->height))
    {
        return 0;
    }
    for (x = 0; x < width; x += 64)
    {
        const SDL_Rect band = changed_band(surface, retained, x, width - x < 64 ? width - x : 64);
        if (pending.h && band.h && pending.x + pending.w == x &&
            pending.y == band.y && pending.h == band.h)
        {
            pending.w += band.w;
            continue;
        }
        if (pending.h)
        {
            if (!upload_band(texture, surface, &pending, exchange ? NULL : retained))
            {
                return -1;
            }
            changed = 1;
        }
        pending = band;
    }
    if (pending.h)
    {
        if (!upload_band(texture, surface, &pending, exchange ? NULL : retained))
        {
            return -1;
        }
        changed = 1;
    }
    return changed;
}


/* EN: Draw changed desktop pixels or any newly staged model.
 * RU: Вывести изменившиеся пиксели рабочего стола или новую позу модели. */
static FVM_Result present_sdl_delta(const FVM_RasterSurface *surface, void *userdata);
