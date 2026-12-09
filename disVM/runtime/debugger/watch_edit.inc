/* Copyright (c) 2026 bhgv
 * EN: Resolve and compare-and-set a typed Watch scalar inside a retained frame.
 * RU: Разрешить путь скаляра Watch и условно изменить его в удержанном кадре.
 */


/* EN: One borrowed native location. Guarded incoming references pin non-frame bases.
 * RU: Одна заимствованная позиция. Защищённые ссылки удерживают области вне кадра. */
typedef struct WatchLocation
{
    uchar *base;          /* Root of this native storage extent. */
    Type *native;         /* Real pointer map of the full storage extent. */
    size_t offset;        /* Byte offset from base. */
    size_t room;          /* Limit imposed by the enclosing declaration. */
    const SblType *type;  /* Declared type from the frame's symbol map. */
} WatchLocation;


/* EN: Decode one bounded printable nonempty ASCII/UTF-8 token from hex.
 * RU: Декодировать один ограниченный непустой токен ASCII/UTF-8 из hex. */
static int edit_decode(const char *begin, size_t length, char *out, size_t capacity)
{
    static const char digits[] = "0123456789abcdef"; /* Exact lowercase wire alphabet. */
    if (!length || (length & 1) || length / 2 >= capacity)
    {
        return 0;
    }
    for (size_t i = 0; i < length; i += 2)
    {
        const char *hi = strchr(digits, begin[i]);
        const char *lo = strchr(digits, begin[i + 1]);
        if (!hi || !lo || !begin[i] || !begin[i + 1])
        {
            return 0;
        }
        unsigned char byte = ((unsigned int)(hi - digits) << 4) | (unsigned int)(lo - digits);
        if (byte < 32 || byte == 127)
        {
            return 0;
        }
        *out++ = (char)byte;
    }
    *out = 0;
    return 1;
}


/* EN: Consume the next exact hex-encoded path component and its separator.
 * RU: Прочитать следующий точный компонент пути в hex вместе с разделителем. */
static int edit_segment(const char **path, char name[41])
{
    const char *part = *path;
    size_t bytes = strcspn(part, "/");
    if (!edit_decode(part, bytes, name, 41))
    {
        return 0;
    }
    *path = part + bytes;
    if (**path == '/')
    {
        ++*path;
        return **path != 0;
    }
    return 1;
}


/* EN: Select one exact named root at the frame's logical PC. Reject shadowed names and reused slots.
 * RU: Выбрать одно точное имя по логическому PC кадра. Отклонить неоднозначные имена и поля. */
static int edit_root(const DebugFrame *frame, const SblMap *map, int pc, const char *name, WatchLocation *where)
{
    size_t count = sblmap_slots(map, pc);
    for (size_t i = 0; i < count; ++i)
    {
        SblSlot slot;
        if (sblmap_slot(map, pc, i, &slot) != SBL_OK || strcmp(slot.name, name))
        {
            continue;
        }
        if (where->type || slot.offset < NREG * IBY2WD || slot.offset >= (size_t)frame->type->size)
        {
            return 0;
        }
        const SblType *layout = sblmap_slot_type(map, pc, i);
        if (!layout)
        {
            return 0;
        }
        *where = (WatchLocation){frame->data, frame->type, slot.offset,
            (size_t)frame->type->size - slot.offset, layout};
    }
    return where->type != NULL;
}


/* [GC:] EN: Borrow one actual pointer under its incoming cell guard and inspect its native bounds.
 * RU: Заимствовать указатель под защитой входящей ячейки и проверить границы объекта. */
static int edit_object(DebugCensus *census, WatchLocation *where, void **object, Type **native, size_t *extent)
{
    if (where->room < sizeof(void *) || where->offset % sizeof(void *) ||
        !pointer_slot(where->native, where->offset) ||
        !copy_scalar(census, object, where->base + where->offset, sizeof(*object)) || !*object || *object == H)
    {
        return 0;
    }
    Heap *heap = D2H(*object);
    size_t bytes = poolmsize(heapmem, heap);
    if (bytes < sizeof(Heap))
    {
        return 0;
    }
    *native = heap->t;
    *extent = bytes - sizeof(Heap);
    return 1;
}


/* [GC:] EN: Select one named field in a record or active pick layout, checking all enclosing bounds.
 * RU: Выбрать одно именованное поле записи или активного варианта и проверить границы. */
static int edit_member(DebugCensus *census, WatchLocation *where, const SblType *layout, const char *name)
{
    size_t size = layout->size;
    const SblType *variant = NULL;
    if (size > where->room)
    {
        return 0;
    }
    if (layout->kind == 'p')
    {
        const SblVariant *active = pick_variant(census, where->native, where->base, where->offset, where->room, layout);
        if (!active)
        {
            return 0;
        }
        variant = active->layout;
        if (!size)
        {
            size = variant->size;
        }
    }
    const SblField *selected = NULL;
    size_t remaining = 0;
    for (const SblType *type = layout; type; type = type == layout ? variant : NULL)
    {
        size_t limit = type == layout ? size : type->size;
        for (size_t i = 0; i < type->count; ++i)
        {
            const SblField *field = type->fields + i;
            if (field->name && !strcmp(field->name, name))
            {
                if (selected || !field->type || field->offset >= limit)
                {
                    return 0;
                }
                selected = field;
                remaining = limit - field->offset;
            }
        }
    }
    if (!selected)
    {
        return 0;
    }
    where->offset += selected->offset;
    where->room = remaining;
    where->type = selected->type;
    return 1;
}


/* [GC:] EN: Resolve a shown index of an owning array with a checked native stride.
 * RU: Разрешить показанный индекс владеющего массива с проверенным нативным шагом. */
static int edit_element(DebugCensus *census, WatchLocation *where, const SblType *element,
                        Array *object, size_t extent, const char *name)
{
    if (name[0] != '[' || name[1] < '0' || name[1] > '9')
    {
        return 0;
    }
    char *end;
    errno = 0;
    unsigned long index = strtoul(name + 1, &end, 10);
    if (errno || *end != ']' || end[1] || index >= 32)
    {
        return 0;
    }
    Array copy;
    if (owning_array(census, object, extent, &copy) != 1 || index >= (size_t)copy.len)
    {
        return 0;
    }
    *where = (WatchLocation){copy.data + index * copy.t->size, copy.t, 0, (size_t)copy.t->size, element};
    return 1;
}


/* [GC:] EN: Follow a member or index while retaining every visited incoming reference.
 * RU: Перейти к полю или индексу, удерживая каждую пройденную входящую ссылку. */
static int edit_child(DebugCensus *census, WatchLocation *where, const SblMap *map, const char *name)
{
    const SblType *layout = sblmap_resolve_type(map, where->type);
    if (!layout)
    {
        return 0;
    }
    if (layout->kind == 'R' || layout->kind == 'A')
    {
        const SblType *element = sblmap_resolve_type(map, layout->element);
        void *object;
        Type *native;
        size_t extent;
        if (!element || !edit_object(census, where, &object, &native, &extent))
        {
            return 0;
        }
        if (layout->kind == 'A')
        {
            return native == &Tarray && edit_element(census, where, element, object, extent, name);
        }
        if (!record_geometry(element, native, extent))
        {
            return 0;
        }
        *where = (WatchLocation){object, native, 0, (size_t)native->size, element};
        layout = element;
    }
    return strchr("apt", layout->kind) && edit_member(census, where, layout, name);
}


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
    DebugCensus census = {0};
    DVM_CellResult acquired = dvm_managed_ranges_begin(NULL, 0, NULL, 0, &census.access);
    if (acquired != DVM_CELL_ACQUIRED)
    {
        return "value unavailable";
    }
    char name[41];
    WatchLocation where = {0};
    int valid = edit_segment(&path, name) && edit_root(frame, map, pc, name, &where);
    for (unsigned depth = 0; valid && *path; ++depth)
    {
        valid = depth < 8 && edit_segment(&path, name) && edit_child(&census, &where, map, name);
    }
    const char *error = valid ? edit_cell(&census, &where, map, previous, next) : "field unavailable";
    if (!dvm_range_access_end(&census.access))
    {
        abort();
    }
    return census.flags & 4 ? "busy" : error;
}


/* EN/RU: See census.h. / См. census.h. */
void dvm_debug_watch_edit(const DebugFrame *frame, int pc, const char *path, const char *oldhex,
                          const char *newhex, char *output, size_t capacity)
{
    char previous[32], next[49];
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
