/* Copyright (c) 2026 bhgv
 * EN: Replace a declared string after comparing its complete captured text.
 * RU: Заменить объявленную строку после сверки её полных снятых байтов.
 */


/* EN: Reject malformed UTF-8 before handing text to the VM string constructor.
 * RU: Отклонить неверный UTF-8 до передачи текста конструктору строк VM. */
static int edit_text_utf8(const char *text)
{
    size_t left = strlen(text);
    while (left)
    {
        Rune rune;
        if (!fullrune((char *)text, (int)left))
        {
            return 0;
        }
        int size = chartorune(&rune, (char *)text);
        if (size <= 0 || (rune == Runeerror && size == 1) || (size_t)size > left)
        {
            return 0;
        }
        left -= (size_t)size;
        text += size;
    }
    return 1;
}


/* [GC:] EN: Allocate one new rooted string under the inspector's error guard.
 * RU: Выделить одну новую строку под защитой ошибок потока инспекции. */
static int create_edit_text(void *argument)
{
    const char *text;
    String **slot;
    void **parts = argument;
    text = parts[0];
    slot = parts[1];
    *slot = *text ? c2string((char *)text, (int)strlen(text)) : H;
    return 1;
}


/* [GC:] EN: Install a fresh string and return the displaced owning reference.
 * Compare the entire original snapshot. The caller destroys retired references after unlocking.
 * RU: Установить новую строку и вернуть вытесненную владеющую ссылку.
 * Сравнить весь исходный снимок. Вызывающий освободит вытесненное значение после снятия защиты. */
static const char *edit_text_cell(DebugCensus *census, const WatchLocation *where, const SblMap *map,
                                   const char *expected, String *desired, String **retired)
{
    const SblType *layout = sblmap_resolve_type(map, where->type);
    if (!layout || layout->kind != 's' || where->room < sizeof(String *) ||
        where->offset % sizeof(String *) || !pointer_slot(where->native, where->offset))
    {
        return "not a declared string";
    }
    String *current;
    uchar *cell = where->base + where->offset;
    if (!copy_scalar(census, &current, cell, sizeof(current)))
    {
        return "value unavailable";
    }
    char text[41] = {0};
    if (!current || (current != H && (D2H(current)->t != &Tstring || !string_preview(census, current, text))))
    {
        return "string unavailable";
    }
    if ((census->flags & 2) || strcmp(text, expected))
    {
        return "string changed or exceeds the complete preview";
    }
    memcpy(cell, &desired, sizeof(desired));
    *retired = current;
    return NULL;
}
