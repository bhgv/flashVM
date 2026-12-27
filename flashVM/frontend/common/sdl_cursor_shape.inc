/* Copyright (c) 2026 bhgv
 * EN: SDL-global system and RGBA cursor lease, used only on the native owner thread.
 * RU: Владение глобальным стандартным и RGBA курсором SDL, только в нативном потоке владельца.
 */

typedef struct FVM_SdlCursorShape
{
    SDL_Cursor *arrow;
    SDL_Cursor *hand;
    SDL_Cursor *ibeam;
    SDL_Cursor *baseline; /* Borrowed until release / Заимствован до освобождения. */
    SDL_Cursor *applied;  /* Owned, currently leased to SDL / Передан во временное пользование SDL. */
    SDL_Cursor *custom; /* Current owned color cursor / Собственный цветной курсор. */
    int native_supported;
    unsigned int custom_width, custom_height, custom_x, custom_y;
    unsigned char pixels[FVM_CURSOR_IMAGE_MAX_EXTENT * FVM_CURSOR_IMAGE_MAX_EXTENT * 4U];
    unsigned long animation_revision; /* Owner-local snapshot / Снимок владельца. */
    Uint32 animation_tick;
    double animation_phase;
    int animation_wait; /* Milliseconds until next frame, zero if inactive / До следующего кадра. */
} FVM_SdlCursorShape;

/* EN: One lease across windows in this SDL adapter. No VM objects or contexts.
 * RU: Одно владение на все окна этого адаптера SDL. Без объектов и контекстов VM. */
static FVM_SdlCursorShape *cursor_shape_owner;


/* EN: Restore only our own cursor; a later embedding-host change wins.
 * RU: Восстановить только наш курсор; более позднее изменение хоста сохраняется. */
static void cursor_shape_release(FVM_SdlCursorShape *shape)
{
    shape->animation_revision = 0;
    shape->animation_wait = 0;
    if (cursor_shape_owner != shape)
    {
        return;
    }
    if (shape->baseline && SDL_GetCursor() == shape->applied)
    {
        SDL_SetCursor(shape->baseline);
    }
    shape->baseline = shape->applied = 0;
    cursor_shape_owner = 0;
}


/* EN: Free owned cursors after returning the active lease, while video is alive.
 * RU: Освободить свои курсоры после возврата владения, пока доступно видео. */
static void cursor_shape_close(FVM_SdlCursorShape *shape)
{
    cursor_shape_release(shape);
    if (shape->arrow)
    {
        SDL_FreeCursor(shape->arrow);
    }
    if (shape->hand)
    {
        SDL_FreeCursor(shape->hand);
    }
    if (shape->ibeam)
    {
        SDL_FreeCursor(shape->ibeam);
    }
    if (shape->custom)
    {
        SDL_FreeCursor(shape->custom);
    }
    shape->custom = shape->arrow = shape->hand = shape->ibeam = 0;
    shape->animation_revision = 0;
    shape->native_supported = 0;
}


/* EN: Publish support only when all standard shapes can be created.
 * RU: Объявлять поддержку только при создании всех стандартных форм. */
static int cursor_shape_available(const FVM_SdlCursorShape *shape)
{
    return shape->arrow && shape->hand && shape->ibeam;
}


/* EN: Create a native color cursor from straight RGBA bytes, with explicit masks.
 * RU: Создать нативный цветной курсор из прямого RGBA с явными масками. */
static SDL_Cursor *cursor_create_rgba(unsigned char *pixels, unsigned int width, unsigned int height,
                                     unsigned int x, unsigned int y)
{
    SDL_Surface *surface;
    SDL_Cursor *cursor;
#if SDL_BYTEORDER == SDL_BIG_ENDIAN
    const Uint32 red = 0xff000000U, green = 0x00ff0000U, blue = 0x0000ff00U, alpha = 0x000000ffU;
#else
    const Uint32 red = 0x000000ffU, green = 0x0000ff00U, blue = 0x00ff0000U, alpha = 0xff000000U;
#endif
    surface = SDL_CreateRGBSurfaceFrom(pixels, (int)width, (int)height, 32, (int)(width * 4U),
        red, green, blue, alpha);
    if (!surface)
    {
        return 0;
    }
    cursor = SDL_CreateColorCursor(surface, (int)x, (int)y);
    SDL_FreeSurface(surface);
    return cursor;
}


/* EN: Probe the actual backend; do not infer native color support from its name.
 * RU: Проверить настоящий backend, не угадывать цветную поддержку по имени. */
static int cursor_probe_rgba(void)
{
    unsigned char pixel[4] = {128, 64, 32, 255};
    SDL_Cursor *cursor = cursor_create_rgba(pixel, 1, 1, 0, 0);
    if (!cursor)
    {
        SDL_ClearError();
        return 0;
    }
    SDL_FreeCursor(cursor);
    return 1;
}


/* EN: No dummy, offscreen or touch-only Android cursor claim. SDL failure is optional.
 * RU: Без декларации курсора dummy, offscreen или Android. Ошибка SDL не фатальна. */
static void cursor_shape_open(FVM_SdlCursorShape *shape)
{
    const char *driver = SDL_GetCurrentVideoDriver();
    if (!driver || !strcmp(driver, "dummy") || !strcmp(driver, "offscreen") ||
        !strcmp(driver, "android") || !SDL_GetDefaultCursor())
    {
        return;
    }
    shape->arrow = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_ARROW);
    shape->hand = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_HAND);
    shape->ibeam = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_IBEAM);
    if (!cursor_shape_available(shape))
    {
        cursor_shape_close(shape);
        SDL_ClearError();
    }
    else
    {
        shape->native_supported = cursor_probe_rgba();
    }
}


/* EN: Apply one owned cursor using the same lease for standard and custom shapes.
 * RU: Установить собственный курсор через единое владение для стандартных и RGBA. */
static int cursor_shape_apply(FVM_SdlCursorShape *shape, SDL_Cursor *selected)
{
    SDL_Cursor *current;
    if (cursor_shape_owner && cursor_shape_owner != shape)
    {
        cursor_shape_release(cursor_shape_owner);
    }
    current = SDL_GetCursor();
    if (cursor_shape_owner == shape && current != shape->applied)
    {
        /* EN: A later host change becomes the new baseline.
         * RU: Более позднее изменение хоста становится исходным курсором. */
        shape->baseline = current;
        shape->applied = 0;
    }
    if (!cursor_shape_owner)
    {
        if (!current)
        {
            return 0;
        }
        shape->baseline = current;
        cursor_shape_owner = shape;
    }
    if (current != selected)
    {
        SDL_SetCursor(selected);
    }
    if (SDL_GetCursor() != selected)
    {
        cursor_shape_release(shape);
        SDL_ClearError();
        return 0;
    }
    shape->applied = selected;
    return 1;
}


/* EN: Unresolved AUTO returns the cursor lease; the caller resolves scene targets.
 * RU: Неразрешённый AUTO возвращает владение; вызывающая сторона определяет цель сцены. */
static void cursor_shape_sync(FVM_SdlCursorShape *shape, FVM_CursorKind kind, int focused)
{
    SDL_Cursor *selected;
    shape->animation_revision = 0;
    if (!focused || !cursor_shape_available(shape) || kind == FVM_CURSOR_AUTO)
    {
        cursor_shape_release(shape);
        return;
    }
    switch (kind)
    {
        case FVM_CURSOR_ARROW: selected = shape->arrow; break;
        case FVM_CURSOR_BUTTON:
        case FVM_CURSOR_HAND: selected = shape->hand; break;
        case FVM_CURSOR_IBEAM: selected = shape->ibeam; break;
        default: cursor_shape_release(shape); return;
    }
    if (!cursor_shape_apply(shape, selected))
    {
        cursor_shape_close(shape);
    }
}


/* EN: Limit an SDL wait to the next cursor frame, even when the movie is paused.
 * RU: Ограничить ожидание SDL следующим кадром курсора, даже на паузе фильма. */
static int cursor_shape_wait(const FVM_SdlCursorShape *shape, int timeout, Uint32 tick)
{
    Uint32 elapsed;
    int remaining;
    if (!shape->animation_wait || cursor_shape_owner != shape)
    {
        return timeout;
    }
    elapsed = tick - shape->animation_tick;
    remaining = elapsed >= (Uint32)shape->animation_wait ? 0 : shape->animation_wait - (int)elapsed;
    return timeout < 0 || remaining < timeout ? remaining : timeout;
}


/* EN: Round the next deadline up to the SDL millisecond clock; avoid overflow.
 * RU: Округлить дедлайн вверх до миллисекунд SDL, без переполнения. */
static void cursor_shape_schedule(FVM_SdlCursorShape *shape, const FVM_CursorImageInfo *info)
{
    double remaining;
    shape->animation_wait = 0;
    if (info->frame_count > 1 && info->frame_rate > 0.0 && shape->animation_revision)
    {
        remaining = (1.0 - (shape->animation_phase - floor(shape->animation_phase))) * 1000.0;
        shape->animation_wait = info->frame_rate <= remaining / INT_MAX ? INT_MAX :
            (int)ceil(remaining / info->frame_rate);
        if (!shape->animation_wait)
        {
            shape->animation_wait = 1;
        }
    }
}


/* EN: Advance phase using bounded arithmetic even for huge finite frame rates.
 * Uint32 subtraction tolerates one SDL tick wrap. A new snapshot starts at 0.
 * RU: Продвигать фазу ограниченной арифметикой даже при огромной конечной
 * частоте. Вычитание Uint32 учитывает одно переполнение SDL ticks.
 * Новый снимок начинается с нулевого кадра. */
static unsigned int cursor_frame(FVM_SdlCursorShape *shape, const FVM_CursorImageInfo *info, Uint32 tick)
{
    double step;
    if (shape->animation_revision != info->revision)
    {
        shape->animation_revision = info->revision;
        shape->animation_phase = 0.0;
        shape->animation_tick = tick;
        return 0;
    }
    if (info->frame_count > 1 && info->frame_rate > 0.0)
    {
        step = fmod(info->frame_rate / 1000.0, (double)info->frame_count);
        shape->animation_phase = fmod(shape->animation_phase +
            step * (double)(tick - shape->animation_tick), (double)info->frame_count);
    }
    else
    {
        shape->animation_phase = 0.0;
    }
    shape->animation_tick = tick;
    return (unsigned int)shape->animation_phase;
}


/* EN: Copy only the selected frame into host memory; never retain a VM pointer.
 * Compare pixels too, because revisions are context-local, not global IDs.
 * RU: Копировать только выбранный кадр в память хоста, не хранить указатель VM.
 * Сравнить и пиксели: revision локален для контекста, а не глобален. */
static void cursor_shape_custom(FVM_SdlCursorShape *shape, FVM_Context *context, int focused, Uint32 tick)
{
    FVM_CursorImageInfo info;
    unsigned char pixels[FVM_CURSOR_IMAGE_MAX_EXTENT * FVM_CURSOR_IMAGE_MAX_EXTENT * 4U];
    unsigned int frame;
    SDL_Cursor *replacement;
    if (!focused || !shape->native_supported)
    {
        shape->animation_revision = 0;
        cursor_shape_release(shape);
        return;
    }
    info.struct_size = sizeof(info);
    if (fvm_input_get_cursor_image(context, &info) != FVM_OK || !info.frame_count ||
        !info.width || !info.height || info.width > FVM_CURSOR_IMAGE_MAX_EXTENT ||
        info.height > FVM_CURSOR_IMAGE_MAX_EXTENT || info.frame_bytes != (size_t)info.width * info.height * 4U)
    {
        shape->animation_revision = 0;
        cursor_shape_release(shape);
        return;
    }
    frame = cursor_frame(shape, &info, tick);
    if (fvm_input_copy_cursor_frame(context, info.revision, frame, pixels, sizeof(pixels)) != FVM_OK)
    {
        cursor_shape_release(shape);
        return;
    }
    if (shape->custom && shape->custom_width == info.width && shape->custom_height == info.height &&
        shape->custom_x == info.hotspot_x && shape->custom_y == info.hotspot_y &&
        !memcmp(shape->pixels, pixels, info.frame_bytes))
    {
        if (!cursor_shape_apply(shape, shape->custom))
        {
            shape->native_supported = 0;
        }
        else
        {
            cursor_shape_schedule(shape, &info);
        }
        return;
    }
    replacement = cursor_create_rgba(pixels, info.width, info.height, info.hotspot_x, info.hotspot_y);
    if (!replacement || !cursor_shape_apply(shape, replacement))
    {
        /* EN: Custom backend refusal is independent of working standard shapes.
         * RU: Отказ цветного курсора не выключает рабочие стандартные формы. */
        cursor_shape_release(shape);
        if (replacement)
        {
            SDL_FreeCursor(replacement);
        }
        shape->native_supported = 0;
        SDL_ClearError();
        return;
    }
    if (shape->custom)
    {
        SDL_FreeCursor(shape->custom);
    }
    shape->custom = replacement;
    shape->custom_width = info.width;
    shape->custom_height = info.height;
    shape->custom_x = info.hotspot_x;
    shape->custom_y = info.hotspot_y;
    memcpy(shape->pixels, pixels, info.frame_bytes);
    cursor_shape_schedule(shape, &info);
}
