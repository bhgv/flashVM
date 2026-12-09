/* Copyright (c) 2026 bhgv
 * EN: Resolve and compare-and-set a typed Watch scalar inside a retained frame.
 * RU: Разрешить путь скаляра Watch и условно изменить его в удержанном кадре.
 */


/* EN: Parse a bounded integer magnitude in decimal or explicit hex/binary.
 * RU: Прочитать ограниченный модуль целого из десятичной записи, hex или binary. */
static int edit_integer(const char *text, char kind, WatchScalar *out)
{
    int negative = *text == '-';
    if (negative || *text == '+')
    {
        ++text;
    }
    if (*text < '0' || *text > '9')
    {
        return 0;
    }
    int base = 10;
    if (text[0] == '0' && (text[1] == 'x' || text[1] == 'X' || text[1] == 'b' || text[1] == 'B'))
    {
        base = text[1] == 'x' || text[1] == 'X' ? 16 : 2;
        text += 2;
        if (!isxdigit((unsigned char)*text))
        {
            return 0;
        }
    }
    errno = 0;
    char *end;
    unsigned long long value = strtoull(text, &end, base);
    if (errno || *end || end == text)
    {
        return 0;
    }
    uint64_t word_max = (UWORD)~(UWORD)0;
    uint64_t signed_max = kind == 'B' ? (uint64_t)INT64_MAX : word_max >> 1;
    uint64_t limit = kind == 'b' ? UCHAR_MAX : signed_max;
    if (negative && kind != 'b')
    {
        ++limit;
    }
    else if (!negative && kind == 'i' && base != 10)
    {
        limit = word_max;
    }
    if (value > limit || (negative && kind == 'b'))
    {
        return 0;
    }
    uint64_t bits = negative ? UINT64_C(0) - value : value;
    if (kind == 'b')
    {
        out->byte = (uchar)bits;
    }
    else if (kind == 'i')
    {
        out->word = (UWORD)bits;
    }
    else
    {
        memcpy(&out->big, &bits, sizeof(out->big));
    }
    return 1;
}


/* EN: Convert one user-entered finite scalar before changing the retained frame.
 * RU: Преобразовать введённый конечный скаляр до изменения удержанного кадра. */
static int edit_value(const char *text, char kind, WatchScalar *value)
{
    if (kind != 'f')
    {
        return edit_integer(text, kind, value);
    }
    errno = 0;
    char *end;
    value->real = strtod(text, &end);
    return end != text && !*end && errno != ERANGE && isfinite(value->real);
}


/* [GC:] EN: Compare the exact copied scalar under the same guards and write only the declared scalar bytes.
 * RU: Под теми же защитами сверить копию и записать только байты объявленного скаляра. */
static const char *edit_cell(DebugCensus *census, const WatchLocation *where, const SblMap *map,
                              const char *expected, const char *replacement)
{
    const SblType *layout = sblmap_resolve_type(map, where->type);
    size_t width = layout ? scalar_width(layout->kind) : 0;
    if (!width || width > where->room || where->offset % width || !scalar_slot(where->native, where->offset, width))
    {
        return "not a typed scalar";
    }
    WatchScalar desired = {0};
    if (!edit_value(replacement, layout->kind, &desired))
    {
        return "value outside the declared type";
    }
    uchar *cell = where->base + where->offset;
    WatchScalar current = {0};
    if (!copy_scalar(census, &current, cell, width))
    {
        return "value unavailable";
    }
    char text[32];
    scalar_text(text, current, layout->kind);
    if (strcmp(text, expected))
    {
        return "value changed";
    }
    memcpy(cell, &desired, width);
    return NULL;
}


/* [GC:] EN: Resolve a bounded expression and conditionally write its copied value while all guards stay held.
 * RU: Разрешить ограниченный путь и условно записать его значение под защитой всех областей. */
static const char *edit_path(const DebugFrame *frame, const SblMap *map, int pc, const char *path,
                            const char *previous, const char *next)
{
    int string = previous[0] == 's' && next[0] == 's';
    String *desired = H;
    String *retired = H;
    if (string)
    {
        void *parts[] = {(void *)(next + 1), &desired};
        if (!edit_text_utf8(next + 1) || !kprotect(create_edit_text, parts))
        {
            return "invalid string or allocation failed";
        }
    }
    DebugCensus census = {0};
    DVM_CellResult acquired = dvm_managed_ranges_begin(NULL, 0, NULL, 0, &census.access);
    if (acquired != DVM_CELL_ACQUIRED)
    {
        destroy(desired);
        return "value unavailable";
    }
    WatchLocation where = {0};
    int valid = watch_location(&census, frame, map, pc, path, &where);
    const char *error = "field unavailable";
    if (valid)
    {
        if (string)
        {
            error = edit_text_cell(&census, &where, map, previous + 1, desired, &retired);
            if (!error)
            {
                desired = H;
            }
        }
        else
        {
            error = edit_cell(&census, &where, map, previous, next);
        }
    }
    if (!dvm_range_access_end(&census.access))
    {
        abort();
    }
    destroy(desired);
    destroy(retired);
    return census.flags & 4 ? "busy" : error;
}


/* EN/RU: See census.h. / См. census.h. */
void dvm_debug_watch_edit(const DebugFrame *frame, int pc, const char *path, const char *oldhex,
                          const char *newhex, char *output, size_t capacity)
{
    char previous[42], next[49];
    const SblMap *map = dvm_debug_module_symbols(frame->module->m);
    const char *error = "invalid value or symbols unavailable";
    if (pc >= 0 && sblmap_slots(map, pc) && edit_decode(oldhex, strlen(oldhex), previous, sizeof(previous)) &&
        edit_decode(newhex, strlen(newhex), next, sizeof(next)))
    {
        error = edit_path(frame, map, pc, path, previous, next);
    }
    if (error)
    {
        snprintf(output, capacity, "{\"ok\":false,\"error\":\"%s\"}\n", error);
    }
    else
    {
        snprintf(output, capacity, "{\"ok\":true}\n");
    }
}
