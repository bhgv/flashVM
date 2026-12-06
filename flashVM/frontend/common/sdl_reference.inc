/* Copyright (c) 2026 bhgv
 * EN: Forward explicit desktop clipboard and reference actions to SDL.
 * RU: Передать явные команды копирования и открытия справки в SDL. */

#define FVM_DESKTOP_REFERENCE_MAX_BYTES 16384U /* Maximum copied text or HTTPS address byte count. */


/* EN: Return an owned NUL-terminated copy of a bounded counted string, or NULL.
 * RU: Вернуть строку заданной длины с нулём в конце либо NULL. */
static char *reference_text(FVM_DesktopWindow *view, const char *text, size_t size)
{
    char *copy;
    if (!view || !view->window || !text || size > FVM_DESKTOP_REFERENCE_MAX_BYTES || memchr(text, 0, size))
    {
        return NULL;
    }
    copy = (char *)malloc(size + 1U);
    if (copy)
    {
        memcpy(copy, text, size);
        copy[size] = 0;
    }
    return copy;
}


/* EN/RU: See window.h. / См. window.h. */
int fvm_desktop_window_copy_text(FVM_DesktopWindow *view, const char *text, size_t size)
{
    char *copy = reference_text(view, text, size);
    int ok = 0;
    if (copy)
    {
        ok = SDL_SetClipboardText(copy) == 0;
        free(copy);
    }
    return ok;
}


/* EN/RU: See window.h. / См. window.h. */
int fvm_desktop_window_open_reference(FVM_DesktopWindow *view, const char *text, size_t size)
{
#if SDL_VERSION_ATLEAST(2, 0, 14)
    char *copy;
    int ok = 0;
    if (!text || size <= 8U || memcmp(text, "https://", 8U))
    {
        return 0;
    }
    copy = reference_text(view, text, size);
    if (copy)
    {
        ok = SDL_OpenURL(copy) == 0;
        free(copy);
    }
    return ok;
#else
    (void)view;
    (void)text;
    (void)size;
    return 0;
#endif
}
