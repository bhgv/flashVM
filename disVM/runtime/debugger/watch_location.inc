/* Copyright (c) 2026 bhgv
 * EN: Resolve a declared Watch path under a retained frame's guards.
 * RU: Разрешить объявленный путь Watch под защитой удерживаемого кадра.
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


/* [GC:] EN: Resolve a shown index of an array or slice with a checked native stride.
 * RU: Разрешить показанный индекс массива или среза с проверенным нативным шагом. */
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
    if (errno || *end != ']' || end[1])
    {
        return 0;
    }
    Array copy;
    if (!array_view(census, object, extent, &copy) || index >= (size_t)copy.len)
    {
        return 0;
    }
    *where = (WatchLocation){copy.data + index * copy.t->size, copy.t, 0, (size_t)copy.t->size, element};
    return 1;
}


/* [GC:] EN: Follow a list head or its typed tail from a retained, guarded node.
 * RU: Перейти к голове или типизированному хвосту защищённого узла списка. */
static int list_location(DebugCensus *census, WatchLocation *where, const SblType *element,
                         List *list, size_t extent, const char *name)
{
    static Type links = {.size = sizeof(void *), .np = 1, .map = {0x80}};
    if (!strcmp(name, "tail") && extent >= offsetof(List, data))
    {
        *where = (WatchLocation){(uchar *)&list->tail, &links, 0, sizeof(void *), where->type};
        return 1;
    }
    Type *native;
    size_t room;
    if (strcmp(name, "head") || !list_payload(census, list, extent, &native, &room))
    {
        return 0;
    }
    *where = (WatchLocation){(uchar *)list->data, native, 0, room, element};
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
    if (layout->kind == 'R' || layout->kind == 'A' || layout->kind == 'L')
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
        if (layout->kind == 'L')
        {
            return native == &Tlist && list_location(census, where, element, object, extent, name);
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


/* [GC:] EN: Resolve one named root followed by a bounded path of members and indices.
 * RU: Разрешить именованный корень и ограниченный путь полей и индексов. */
static int watch_location(DebugCensus *census, const DebugFrame *frame, const SblMap *map,
                          int pc, const char *path, WatchLocation *where)
{
    char name[41];
    if (!edit_segment(&path, name) || !edit_root(frame, map, pc, name, where))
    {
        return 0;
    }
    for (unsigned depth = 0; *path; ++depth)
    {
        if (depth == 8 || !edit_segment(&path, name) || !edit_child(census, where, map, name))
        {
            return 0;
        }
    }
    return 1;
}
