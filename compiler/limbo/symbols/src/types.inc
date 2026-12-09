/* Copyright (c) 2026 bhgv
 * EN: Shared SBL declaration grammar for skipped and retained layouts.
 * RU: Общая грамматика объявлений SBL для пропуска и хранения раскладок.
 */


/* EN: Release one partially or fully decoded layout.
 * RU: Освободить полностью или частично прочитанную раскладку. */
static void free_type(const SblType *type)
{
    if (type)
    {
        for (size_t i = 0; i < type->count; ++i)
        {
            free((char *)type->fields[i].name);
            free_type(type->fields[i].type);
        }
        free((SblField *)type->fields);
        for (size_t i = 0; i < type->variant_count; ++i)
        {
            const SblVariant *variant = type->variants + i;
            free((char *)variant->name);
            if (!i || variant->layout != variant[-1].layout)
            {
                free_type(variant->layout);
            }
        }
        free((SblVariant *)type->variants);
        free((char *)type->name);
        free_type(type->element);
        free((SblType *)type);
    }
}


/* EN: Decode or skip a declaration, including types without an addressable offset.
 * RU: Прочитать или пропустить объявление, включая типы без адресуемого смещения. */
static int declaration(const char **cursor, const char *end, unsigned depth, SblField *member)
{
    const char *start = *cursor;
    uint32_t offset;
    int located = member && sblmap_number(&start, &offset) && *start == ':';
    if (!field(cursor, ':'))
    {
        return 0;
    }
    const char *name = *cursor;
    if (!field(cursor, ':'))
    {
        return 0;
    }
    if (located)
    {
        member->name = copy_name(name, *cursor - 1);
        member->offset = offset;
        if (!member->name)
        {
            return 0;
        }
    }
    SblType *type = NULL;
    int ok = field(cursor, ' ') && read_type(cursor, end, depth, located ? &type : NULL) && eol(cursor);
    if (located)
    {
        member->type = type;
    }
    return ok;
}


/* EN: Decode or skip a counted list. The owner releases retained fields on error.
 * RU: Прочитать или пропустить список. При ошибке поля освободит владелец. */
static int declarations(const char **cursor, const char *end, unsigned depth, SblType *type)
{
    uint32_t count;
    if (!sblmap_number(cursor, &count) || !eol(cursor) || count > (size_t)(end - *cursor) / 4)
    {
        return 0;
    }
    SblField *fields = NULL;
    if (type && count)
    {
        fields = calloc(count, sizeof(*fields));
        if (!fields)
        {
            return 0;
        }
        type->fields = fields;
        type->count = count;
    }
    for (size_t i = 0; i < count; ++i)
    {
        if (!declaration(cursor, end, depth, fields ? fields + i : NULL))
        {
            return 0;
        }
    }
    return 1;
}


/* EN: Release indexed layouts, including entries not yet decoded.
 * RU: Освободить таблицу раскладок, включая ещё не прочитанные записи. */
void sblmap_free_types(SblType **types, size_t count)
{
    for (size_t i = 0; i < count; ++i)
    {
        free_type(types[i]);
    }
    free(types);
}


/* EN: Read pick variants, retaining layouts and reusing immediately preceding aliases.
 * RU: Прочитать варианты pick, переиспользуя раскладку предыдущего псевдонима. */
static int variants(const char **cursor, const char *end, unsigned depth, SblType *type)
{
    uint32_t count;
    if (!sblmap_number(cursor, &count) || !eol(cursor) || count > (size_t)(end - *cursor) / 3)
    {
        return 0;
    }
    SblVariant *items = NULL;
    if (type && count)
    {
        items = calloc(count, sizeof(*items));
        if (!items)
        {
            return 0;
        }
        type->variants = items;
        type->variant_count = count;
    }
    for (size_t i = 0; i < count; ++i)
    {
        const char *name = *cursor;
        if (!field(cursor, ':'))
        {
            return 0;
        }
        if (items && !(items[i].name = copy_name(name, *cursor - 1)))
        {
            return 0;
        }
        if (!field(cursor, ' '))
        {
            return 0;
        }
        if (eol(cursor))
        {
            if (items && i)
            {
                items[i].layout = items[i - 1].layout;
            }
            continue;
        }
        uint32_t size;
        if (!sblmap_number(cursor, &size) || !eol(cursor))
        {
            return 0;
        }
        SblType *layout = items ? calloc(1, sizeof(*layout)) : NULL;
        if (items)
        {
            if (!layout)
            {
                return 0;
            }
            items[i].layout = layout;
            layout->kind = 'a';
            layout->size = size;
        }
        if (!declarations(cursor, end, depth, layout))
        {
            return 0;
        }
    }
    return 1;
}


/* EN: Decode the shared header and fields of named regular or pick records.
 * RU: Прочитать общий заголовок и поля именованной записи или pick. */
static int record_type(const char **cursor, const char *end, unsigned depth, char tag, SblType *type)
{
    const char *name = *cursor;
    uint32_t size;
    if (!field(cursor, ' '))
    {
        return 0;
    }
    if (type && !(type->name = copy_name(name, *cursor - 1)))
    {
        return 0;
    }
    if (!field(cursor, ' ') || !sblmap_number(cursor, &size) || !eol(cursor))
    {
        return 0;
    }
    if (type)
    {
        type->size = size;
    }
    return declarations(cursor, end, depth, type) && (tag == 'a' || variants(cursor, end, depth, type));
}


/* EN: Advance over a type body and retain layout when requested.
 * RU: Пройти тело типа и сохранить раскладку по запросу. */
static int type_body(const char **cursor, const char *end, unsigned depth, char tag, SblType *type)
{
    uint32_t operand;
    switch (tag)
    {
        case 'A':
        case 'C':
        case 'L':
        case 'R':
        {
            SblType *element = NULL;
            int ok = read_type(cursor, end, depth + 1, type ? &element : NULL);
            if (type)
            {
                type->element = element;
            }
            return ok;
        }
        case '@':
            if (!sblmap_number(cursor, &operand) || !eol(cursor))
            {
                return 0;
            }
            if (type)
            {
                type->size = operand;
            }
            return 1;
        case 't':
            if (!sblmap_number(cursor, &operand) || **cursor != '.')
            {
                return 0;
            }
            if (type)
            {
                type->size = operand;
            }
            ++*cursor;
            return declarations(cursor, end, depth + 1, type);
        case 'F':
            return declarations(cursor, end, depth + 1, NULL) && read_type(cursor, end, depth + 1, NULL);
        case 'm':
            return line(cursor) && field(cursor, ' ') && declarations(cursor, end, depth + 1, NULL);
        case 'p':
        case 'a':
            return record_type(cursor, end, depth + 1, tag, type);
        default:
            return strchr("BbfisnNP", tag) != NULL;
    }
}


/* EN: Decode a type, bounding recursion and transferring ownership only on success.
 * RU: Разобрать тип с ограничением глубины и передать владение только при успехе. */
static int read_type(const char **cursor, const char *end, unsigned depth, SblType **out)
{
    if (depth >= SYMBOL_DEPTH || !**cursor)
    {
        return 0;
    }
    char tag = *(*cursor)++;
    SblType *type = out ? calloc(1, sizeof(*type)) : NULL;
    if (out && !type)
    {
        return 0;
    }
    if (!type_body(cursor, end, depth, tag, type))
    {
        free_type(type);
        return 0;
    }
    if (type)
    {
        type->kind = tag;
        *out = type;
    }
    return 1;
}
