/* Copyright (c) 2026 bhgv
 * EN: Forward explicit desktop clipboard and reference actions to SDL.
 * RU: Передать явные команды копирования и открытия справки в SDL. */

#define FVM_DESKTOP_REFERENCE_MAX_BYTES 16384U /* Maximum HTTPS address byte count. */
#define FVM_DESKTOP_CLIPBOARD_MAX_BYTES 65536U /* Maximum copied text, including a complete crash report. */


/* EN: Return an owned NUL-terminated copy of a bounded counted string, or NULL.
 * RU: Вернуть строку заданной длины с нулём в конце либо NULL. */
static char *reference_text(FVM_DesktopWindow *view, const char *text, size_t size, size_t limit)
{
    char *copy;
    if (!view || !view->window || !text || size > limit || memchr(text, 0, size))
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
    char *copy = reference_text(view, text, size, FVM_DESKTOP_CLIPBOARD_MAX_BYTES);
    int ok = 0;
    if (copy)
    {
        ok = SDL_SetClipboardText(copy) == 0;
        free(copy);
    }
    return ok;
}


/* EN/RU: See window.h. / См. window.h. */
FVM_Result fvm_desktop_window_paste_text(FVM_DesktopWindow *view, FVM_Context *context, FVM_Value *out)
{
    char *text;
    unsigned short *units;
    size_t size, used;
    FVM_Value bytes;
    FVM_Result result;
    if (!view || !view->window)
    {
        return FVM_UNSUPPORTED;
    }
    SDL_ClearError();
    text = SDL_GetClipboardText();
    if (!text || (!text[0] && SDL_GetError()[0]))
    {
        SDL_free(text);
        return FVM_ERROR;
    }
    size = strlen(text);
    if (size > FVM_DESKTOP_CLIPBOARD_MAX_BYTES)
    {
        SDL_free(text);
        return FVM_INVALID_ARGUMENT;
    }
    units = (unsigned short *)malloc((size + 1U) * sizeof(*units));
    if (!units)
    {
        SDL_free(text);
        return FVM_OUT_OF_MEMORY;
    }
    result = fvm_value_string_bytes(&bytes, text, size);
    if (result == FVM_OK)
    {
        result = fvm_value_get_utf16(&bytes, units, size + 1U, &used);
    }
    if (result == FVM_OK)
    {
        result = fvm_value_string_utf16(context, units, used, out);
    }
    free(units);
    SDL_free(text);
    return result;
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
    copy = reference_text(view, text, size, FVM_DESKTOP_REFERENCE_MAX_BYTES);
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


/* EN/RU: See window.h. / См. window.h. */
int fvm_desktop_window_clipboard_key(FVM_DesktopWindow *view, int reading)
{
    unsigned int key = view ? view->clipboard_key : 0;
    if (key == FVM_DESKTOP_CLIPBOARD_CLICK || (reading && key == 'V') || (!reading && (key == 'C' || key == 'X')))
    {
        view->clipboard_key = 0;
        return 1;
    }
    return 0;
}
