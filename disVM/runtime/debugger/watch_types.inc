/* Copyright (c) 2026 bhgv
 * EN: Apply declared Limbo layouts only within guarded native Dis geometry.
 * RU: Применять раскладки Limbo только в защищённых границах нативного Dis.
 */


/* EN: Return the descriptor's real pointer bit for an addressed subword.
 * RU: Вернуть бит фактического указателя для адресованной части слова. */
static int pointer_slot(const Type *type, size_t byte)
{
    size_t slot = byte / sizeof(void *);
    return slot / 8 < (size_t)type->np && (type->map[slot / 8] & (0x80U >> (slot % 8)));
}


/* EN: Check both ends of a proposed scalar against the native pointer map.
 * RU: Проверить обе границы скаляра по нативной карте указателей. */
static int scalar_slot(const Type *type, size_t offset, size_t width)
{
    return !pointer_slot(type, offset) && !pointer_slot(type, offset + width - 1);
}


/* [GC:] EN: Copy a checked scalar or byte span under the current snapshot guards.
 * RU: Скопировать проверенный скаляр или диапазон байтов под защитой снимка. */
static int copy_scalar(DebugCensus *census, void *out, const void *cell, size_t width)
{
    if (census->fields == CENSUS_FIELDS)
    {
        census->flags |= 2;
        return 0;
    }
    ++census->fields;
    if (!dvm_debug_census_guard(census, (void *)cell, width))
    {
        return 0;
    }
    memcpy(out, cell, width);
    return 1;
}


/* [GC:] EN: Copy a short rooted Dis string without conversion using its mutable cache.
 * RU: Скопировать короткую удерживаемую строку Dis без обращения к её изменяемому кешу. */
static int string_preview(DebugCensus *census, const String *string, char value[41])
{
    size_t extent = poolmsize(heapmem, D2H(string)) - sizeof(Heap);
    size_t start = offsetof(String, data);
    int length;
    if (extent < start || !copy_scalar(census, &length, &string->len, sizeof(length)))
    {
        return 0;
    }
    size_t count = length < 0 ? (size_t)(-(int64_t)length) : (size_t)length;
    size_t width = length < 0 ? sizeof(Rune) : 1;
    if (count > (extent - start) / width)
    {
        census->flags |= 8;
        return 0;
    }
    size_t limit = length < 0 ? 10 : 40;
    if (count > limit)
    {
        census->flags |= 2;
        count = limit;
    }
    if (!count)
    {
        return 1;
    }
    if (length >= 0)
    {
        return copy_scalar(census, value, string->Sascii, count);
    }
    Rune runes[10];
    if (!copy_scalar(census, runes, string->Srune, count * sizeof(*runes)))
    {
        return 0;
    }
    char *end = value;
    for (size_t i = 0; i < count; ++i)
    {
        char bytes[UTFmax];
        int used = runetochar(bytes, runes + i);
        if (used <= 0 || used > value + 40 - end)
        {
            break;
        }
        memcpy(end, bytes, used);
        end += used;
    }
    return 1;
}


/* [GC:] EN: Label the guarded edge and associate its first known declared layout.
 * RU: Подписать защищённую ссылку и связать её с первой известной раскладкой. */
static int typed_edge(DebugCensus *census, const void *cell, unsigned int id, unsigned int kind)
{
    static const char *const types[] = {"array", "string", "list", "channel", "module", "record", "opaque"};
    Watch *watch = census->client;
    if (!watch->label)
    {
        return raw_edge(census, cell, id, kind);
    }
    if (id && !watch->types[id - 1])
    {
        watch->types[id - 1] = watch->reference;
    }
    char value[41] = "";
    if (id && kind == 1 && !string_preview(census, census->nodes[id - 1], value))
    {
        return 0;
    }
    return watch_row(census, watch->label, id, id ? types[kind] : "nil", value);
}


static int project(DebugCensus *census, Type *native, uchar *base, size_t offset, size_t room,
                   const char *label, const SblType *type, unsigned depth); /* Walk an inline declaration. */


/* [GC:] EN: Project named fields of a bounded inline record, tuple or referenced ADT.
 * RU: Показать именованные поля ограниченной записи, кортежа или ADT по ссылке. */
static int record_fields(DebugCensus *census, Type *native, uchar *base, size_t offset,
                         const SblType *type, unsigned depth)
{
    for (size_t i = 0; i < type->count; ++i)
    {
        const SblField *field = type->fields + i;
        if (!field->name || !field->type || field->offset >= type->size)
        {
            census->flags |= 16;
            continue;
        }
        if (!project(census, native, base, offset + field->offset, type->size - field->offset,
                     field->name, field->type, depth))
        {
            return 0;
        }
    }
    return 1;
}


/* [GC:] EN: Read a pick tag as a native scalar and select only the active layout.
 * RU: Прочитать тег pick как нативный скаляр и выбрать только активную раскладку. */
static const SblVariant *pick_variant(DebugCensus *census, Type *native, uchar *base, size_t offset,
                                      size_t room, const SblType *type)
{
    UWORD tag;
    if (room >= sizeof(tag) && scalar_slot(native, offset, sizeof(tag)) &&
        copy_scalar(census, &tag, base + offset, sizeof(tag)) && tag < type->variant_count)
    {
        const SblVariant *active = type->variants + tag;
        if (active->layout && active->layout->size <= room && active->layout->size >= type->size)
        {
            return active;
        }
    }
    census->flags |= 16;
    return NULL;
}


/* [GC:] EN: Project base fields and, for a pick value, the checked active variant.
 * RU: Показать общие поля и проверенный активный вариант значения pick. */
static int layout_fields(DebugCensus *census, Type *native, uchar *base, size_t offset, size_t room,
                         const SblType *type, unsigned depth)
{
    if (type->kind != 'p')
    {
        return record_fields(census, native, base, offset, type, depth);
    }
    const SblVariant *active = pick_variant(census, native, base, offset, room, type);
    SblType base_layout = *type;
    if (!base_layout.size)
    {
        base_layout.size = active ? active->layout->size : room;
    }
    return record_fields(census, native, base, offset, &base_layout, depth) &&
        (!active || (watch_row(census, "<tag>", 0, "tag", active->name) &&
            record_fields(census, native, base, offset, active->layout, depth)));
}


/* EN: Provide the record's declared name, bounded by the individual Watch cell budget.
 * RU: Вернуть имя записи в пределах лимита ячейки Watch. */
static const char *layout_name(const SblType *type)
{
    return type->name && strlen(type->name) <= 40 ? type->name : "";
}


/* [GC:] EN: Assign an inline value a query-local identity without treating it as a heap cell.
 * RU: Присвоить встроенному значению номер снимка без обращения с ним как с ячейкой кучи. */
static int inline_record(DebugCensus *census, Type *native, uchar *base, size_t offset, size_t room,
                         const char *label, const SblType *type, unsigned depth)
{
    Watch *watch = census->client;
    if (type->size > room || (!type->size && type->kind != 'p') || depth >= 8 || watch->inline_id >= 999)
    {
        census->flags |= 16;
        return watch_row(census, label, 0, "record", "");
    }
    unsigned int id = ++watch->inline_id;
    if (!watch_row(census, label, id, type->kind == 't' ? "tuple" : "record", layout_name(type)))
    {
        return 0;
    }
    unsigned int parent = census->parent;
    census->parent = id;
    int ok = layout_fields(census, native, base, offset, room, type, depth + 1);
    census->parent = parent;
    return ok;
}


/* EN: Native bits for the four supported scalar declarations.
 * RU: Нативные биты четырёх поддерживаемых скалярных объявлений. */
typedef union WatchScalar
{
    uchar byte; /* Dis byte. */
    UWORD word; /* Native-width Dis int bits. */
    LONG big;   /* Signed Limbo big. */
    REAL real;  /* Limbo real. */
} WatchScalar;


/* EN: Return the physical width of a declared scalar, zero for other layouts.
 * RU: Вернуть ширину скаляра в байтах либо ноль для других типов. */
static size_t scalar_width(char kind)
{
    switch (kind)
    {
        case 'b': return sizeof(uchar);
        case 'i': return sizeof(UWORD);
        case 'B': return sizeof(LONG);
        case 'f': return sizeof(REAL);
        default: return 0;
    }
}


/* EN: Name one scalar kind as it appears in the Watch graph.
 * RU: Вернуть имя скалярного типа из графа Watch. */
static const char *scalar_kind(char kind)
{
    return kind == 'b' ? "byte" : kind == 'f' ? "number" : kind == 'B' ? "big" : "word";
}


/* EN: Format exact integer bits or a round-trippable real into the caller's slot.
 * RU: Записать биты целого или обратимое представление вещественного в буфер. */
static void scalar_text(char text[32], WatchScalar value, char kind)
{
    switch (kind)
    {
        case 'f':
            snprintf(text, 32, "%.17g", value.real);
            break;
        case 'B':
        {
            ULONG bits = (ULONG)value.big;
            ULONG magnitude = value.big < 0 ? (ULONG)0 - bits : bits;
            snprintf(text, 32, "%s0x%llx", value.big < 0 ? "-" : "", (unsigned long long)magnitude);
            break;
        }
        default:
            snprintf(text, 32, "0x%llx", kind == 'b' ? (unsigned long long)value.byte :
                (unsigned long long)value.word);
            break;
    }
}


/* [GC:] EN: Render a scalar under guards after validating its declared width and native pointer map.
 * RU: Показать скаляр под защитой после проверки ширины и нативной карты указателей. */
static int scalar(DebugCensus *census, Type *native, uchar *base, size_t offset, size_t room,
                  const char *label, char kind)
{
    size_t width = scalar_width(kind);
    if (!width || width > room || !scalar_slot(native, offset, width))
    {
        census->flags |= 16;
        return 1;
    }
    WatchScalar value = {0};
    if (!copy_scalar(census, &value, base + offset, width))
    {
        return 0;
    }
    char text[32];
    scalar_text(text, value, kind);
    return watch_row(census, label, 0, scalar_kind(kind), text);
}


/* [GC:] EN: Project one declaration after verifying it against the enclosing descriptor.
 * RU: Показать объявление после проверки по дескриптору содержащей области. */
static int project(DebugCensus *census, Type *native, uchar *base, size_t offset, size_t room,
                   const char *label, const SblType *type, unsigned depth)
{
    Watch *watch = census->client;
    type = sblmap_resolve_type(watch->symbols, type);
    if (!type || !room)
    {
        census->flags |= 16;
        return 1;
    }
    if (strchr("bifB", type->kind))
    {
        return scalar(census, native, base, offset, room, label, type->kind);
    }
    if (type->kind == 'a' || type->kind == 't' || type->kind == 'p')
    {
        return inline_record(census, native, base, offset, room, label, type, depth);
    }
    if (strchr("ARLFCms", type->kind) && room >= sizeof(void *) && offset % sizeof(void *) == 0 &&
        pointer_slot(native, offset))
    {
        watch->reference = type;
        watch->label = label;
        int ok = dvm_debug_census_field(census, base + offset, census->parent == 0);
        watch->label = NULL;
        watch->reference = NULL;
        return ok;
    }
    census->flags |= 16;
    return 1;
}


/* [GC:] EN: Resolve frame declarations at the actual Dis PC. Keep offset-based root keys for the UI.
 * RU: Найти объявления по текущему Dis PC. Сохранить ключи полей кадра по смещениям для интерфейса. */
static int typed_roots(DebugCensus *census, const DebugFrame *frame, const SblMap *symbols, int pc)
{
    size_t count = sblmap_slots(symbols, pc);
    for (size_t i = 0; i < count && i < CENSUS_FIELDS; ++i)
    {
        SblSlot slot;
        const SblType *type = sblmap_slot_type(symbols, pc, i);
        if (!type || sblmap_slot(symbols, pc, i, &slot) != SBL_OK || slot.offset < NREG * IBY2WD ||
            slot.offset >= (size_t)frame->type->size)
        {
            census->flags |= 16;
            continue;
        }
        char label[32];
        snprintf(label, sizeof(label), "+%u", slot.offset);
        if (!project(census, frame->type, frame->data, slot.offset, frame->type->size - slot.offset,
                     label, type, 0))
        {
            return 0;
        }
    }
    if (count > CENSUS_FIELDS)
    {
        census->flags |= 2;
    }
    return 1;
}


/* [GC:] EN: Copy an array header and prove the elements occupy its allocation.
 * Return 1 for owned data, 0 for a view, or -1 on invalid geometry or contention.
 * RU: Скопировать заголовок массива и проверить область элементов.
 * Вернуть 1 для владеющих данных, 0 для среза либо -1 при ошибке или конфликте. */
static int owning_array(DebugCensus *census, Array *value, size_t extent, Array *copy)
{
    if (extent < sizeof(*copy) || !copy_scalar(census, copy, value, sizeof(*copy)))
    {
        return -1;
    }
    if (copy->root && copy->root != H)
    {
        return 0;
    }
    Type *native = copy->t;
    if (!native || native == H || native->size <= 0 || copy->len < 0 ||
        copy->data != (uchar *)value + sizeof(Array) || (size_t)copy->len > (extent - sizeof(Array)) / native->size)
    {
        census->flags |= 8;
        return -1;
    }
    return 1;
}


/* [GC:] EN: Visit owned array elements within checked native stride and allocation extent.
 * RU: Обойти элементы владеющего массива в границах нативного шага и выделенной памяти. */
static int typed_array(DebugCensus *census, Array *value, size_t extent, const SblType *element)
{
    Array copy;
    int geometry = owning_array(census, value, extent, &copy);
    if (geometry != 1)
    {
        return !geometry && dvm_debug_census_node(census, value);
    }
    Type *native = copy.t;
    size_t count = (size_t)copy.len;
    if (count > 32)
    {
        count = 32;
        census->flags |= 2;
    }
    for (size_t i = 0; i < count; ++i)
    {
        char label[24];
        snprintf(label, sizeof(label), "[%zu]", i);
        if (!project(census, native, copy.data + i * native->size, 0, native->size, label, element, 0))
        {
            return 0;
        }
    }
    return 1;
}


/* EN: Admit a referenced record only within its native heap descriptor and allocation.
 * RU: Допустить запись по ссылке только в пределах дескриптора и выделенной памяти. */
static int record_geometry(const SblType *layout, const Type *native, size_t extent)
{
    return layout && (layout->kind == 'a' || layout->kind == 'p') &&
        native && native != H && (native->mark == markheap || native->mark == noptrs) &&
        native->size > 0 && (size_t)native->size <= extent &&
        (layout->kind == 'p' ? layout->size <= (size_t)native->size : layout->size == (size_t)native->size);
}


/* [GC:] EN: Traverse each rooted heap identity once; use typed layouts when available.
 * RU: Обойти каждый удерживаемый объект один раз, используя доступные раскладки. */
static void typed_graph(DebugCensus *census)
{
    Watch *watch = census->client;
    for (unsigned int i = 0; i < census->count; ++i)
    {
        census->parent = i + 1;
        const SblType *type = watch->types[i];
        const SblType *element = type ? sblmap_resolve_type(watch->symbols, type->element) : NULL;
        void *node = census->nodes[i];
        Type *native = D2H(node)->t;
        size_t extent = poolmsize(heapmem, D2H(node)) - sizeof(Heap);
        int ok;
        if (element && type->kind == 'A' && native == &Tarray)
        {
            ok = typed_array(census, node, extent, element);
        }
        else if (type && type->kind == 'R' && record_geometry(element, native, extent))
        {
            ok = layout_fields(census, native, node, 0, native->size, element, 0);
        }
        else
        {
            ok = dvm_debug_census_node(census, node);
        }
        if (!ok)
        {
            if (!census->flags)
            {
                census->flags = 8;
            }
            return;
        }
    }
}
