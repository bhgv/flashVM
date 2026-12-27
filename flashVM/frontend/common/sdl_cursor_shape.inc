/* Copyright (c) 2026 bhgv
 * EN: SDL-global system cursor lease, used only on the native owner thread.
 * RU: Владение глобальным курсором SDL, только в нативном потоке владельца.
 */

typedef struct FVM_SdlCursorShape
{
    SDL_Cursor *arrow;
    SDL_Cursor *hand;
    SDL_Cursor *ibeam;
    SDL_Cursor *baseline; /* Borrowed until release / Заимствован до освобождения. */
    SDL_Cursor *applied;  /* Owned, currently leased to SDL / Передан во временное пользование SDL. */
} FVM_SdlCursorShape;

/* EN: One lease across windows in this SDL adapter. No VM objects or contexts.
 * RU: Одно владение на все окна этого адаптера SDL. Без объектов и контекстов VM. */
static FVM_SdlCursorShape *cursor_shape_owner;


/* EN: Restore only our own cursor; a later embedding-host change wins.
 * RU: Восстановить только наш курсор; более позднее изменение хоста сохраняется. */
static void cursor_shape_release(FVM_SdlCursorShape *shape)
{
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
    shape->arrow = shape->hand = shape->ibeam = 0;
}


/* EN: Publish support only when all standard shapes can be created.
 * RU: Объявлять поддержку только при создании всех стандартных форм. */
static int cursor_shape_available(const FVM_SdlCursorShape *shape)
{
    return shape->arrow && shape->hand && shape->ibeam;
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
}


/* EN: AUTO returns the cursor lease; target-specific AUTO is a later VM feature.
 * RU: AUTO возвращает владение курсором; AUTO по цели — следующий этап VM. */
static void cursor_shape_sync(FVM_SdlCursorShape *shape, FVM_CursorKind kind, int focused)
{
    SDL_Cursor *selected;
    SDL_Cursor *current;
    if (!focused || !cursor_shape_available(shape) || (kind == FVM_CURSOR_AUTO || kind == FVM_CURSOR_CUSTOM))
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
        default: return;
    }
    if (cursor_shape_owner && cursor_shape_owner != shape)
    {
        cursor_shape_release(cursor_shape_owner);
    }
    current = SDL_GetCursor();
    if (cursor_shape_owner == shape && current != shape->applied)
    {
        /* EN: A host replaced our cursor during the lease; capture its new baseline.
         * RU: Хост заменил курсор во время владения; принять новую исходную форму. */
        cursor_shape_release(shape);
    }
    if (!cursor_shape_owner)
    {
        if (!current)
        {
            return;
        }
        shape->baseline = current;
        cursor_shape_owner = shape;
    }
    if (current != selected)
    {
        SDL_SetCursor(selected);
    }
    if (SDL_GetCursor() == selected)
    {
        shape->applied = selected;
    }
    else
    {
        /* EN/RU: Optional backend refusal; stop claiming shape support. */
        cursor_shape_close(shape);
        SDL_ClearError();
    }
}
