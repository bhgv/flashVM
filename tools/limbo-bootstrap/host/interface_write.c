/* Copyright (c) 2026 bhgv
 * EN: Emit compiler-resolved names, constant values and the checked public declaration.
 * RU: Запись разрешённых имён, значений констант и проверенной открытой декларации.
 */
#include "limbo.h"
#include "interface_source.h"
#include <math.h>


typedef struct Description
{
    unsigned char *bytes;              /* Writer-owned bounded storage. */
    size_t used;                       /* Committed bytes so far. */
    unsigned members;                  /* Number of written symbol records. */
    const LimboInterfaceSource *block; /* Borrowed lexical extent and ranges. */
} Description;


/* EN: Write a network-order integer to exactly four bytes.
 * RU: Записать целое в сетевом порядке ровно в четыре байта. */
static void put_word(unsigned char *bytes, size_t value)
{
    bytes[0] = value >> 24;
    bytes[1] = value >> 16;
    bytes[2] = value >> 8;
    bytes[3] = value;
}


/* EN: Return the scalar kind and borrow its constant bytes through the write.
 * RU: Вернуть вид скаляра и заимствовать байты константы на время записи. */
static char constant(const Decl *decl, char *number, size_t capacity, StyxRpcDisBytes *value)
{
    const Node *init = decl->init;
    if (!init || init->op != Oconst)
    {
        return 0;
    }
    char type;
    switch (decl->ty->kind)
    {
    case Tstring:
        if (!init->decl || !init->decl->sym)
        {
            return 0;
        }
        *value = (StyxRpcDisBytes){(const unsigned char *)init->decl->sym->name, init->decl->sym->len};
        return 's';
    case Tint:
    case Tbig:
    case Tbyte:
        type = decl->ty->kind == Tbig ? 'b' : decl->ty->kind == Tbyte ? 'y' : 'i';
        snprint(number, capacity, "%lld", init->val);
        break;
    case Treal:
        if (!isfinite(init->rval))
        {
            return 0;
        }
        type = 'f';
        snprint(number, capacity, "%.17g", init->rval);
        break;
    default:
        return 0;
    }
    *value = (StyxRpcDisBytes){(const unsigned char *)number, strlen(number)};
    return type;
}


/* EN: Skip comments and blanks inside the leading list of member names.
 * RU: Пропустить комментарии и пробелы в начальном списке имён. */
static const unsigned char *spaces(const unsigned char *text, const unsigned char *end)
{
    while (text < end)
    {
        if (*text == '#')
        {
            while (text < end && *text != '\n')
            {
                ++text;
            }
        }
        else if (*text <= ' ')
        {
            ++text;
        }
        else
        {
            break;
        }
    }
    return text;
}


/* EN: Match one exact name in the leading comma-separated declaration list.
 * RU: Сопоставить точное имя в начальном списке декларации через запятую. */
static int declares(const LimboInterfaceSource *block, const LimboSourceMember *field, const Sym *name)
{
    const unsigned char *text = block->source.data + field->offset;
    const unsigned char *end = text + field->size;
    do
    {
        text = spaces(text, end);
        const unsigned char *start = text;
        while (text < end && (*text >= 128 || (*text >= 'a' && *text <= 'z') ||
            (*text >= 'A' && *text <= 'Z') || (*text >= '0' && *text <= '9') || *text == '_'))
        {
            ++text;
        }
        if (text - start == name->len && !memcmp(start, name->name, (size_t)name->len))
        {
            return 1;
        }
        text = spaces(text, end);
    } while (text < end && *text++ == ',');
    return 0;
}


/* EN: Find the public declaration by name. Function source positions can point
 * at the definition body by the time Dis output is written.
 * RU: Найти открытую декларацию по имени. К записи Dis позиция функции
 * может указывать на тело реализации. */
static const LimboSourceMember *location(const LimboInterfaceSource *block, const Sym *name)
{
    for (unsigned i = 0; i < block->count; ++i)
    {
        const LimboSourceMember *field = block->members + i;
        if (declares(block, field, name))
        {
            return field;
        }
    }
    return NULL;
}


/* EN: Append an exact named symbol, or return zero on field or space overflow.
 * RU: Добавить точный символ по имени либо вернуть ноль при переполнении. */
static int symbol(Description *description, const Decl *decl, const LimboSourceMember *field,
    const char *name, char kind)
{
    char numeric[64];
    StyxRpcDisBytes value = {0};
    size_t length = strlen(name);
    char type = kind == 'c' ? constant(decl, numeric, sizeof(numeric), &value) : 0;
    size_t used = STYXRPC_DIS_SYMBOL_HEADER + length + value.size;
    if (!field || !length || length > STYXRPC_DIS_SYMBOL_NAME ||
        description->members >= STYXRPC_DIS_SYMBOL_LIMIT || used > STYXRPC_DIS_INFO_LIMIT - description->used)
    {
        return 0;
    }
    unsigned char *bytes = description->bytes + description->used;
    bytes[0] = kind;
    bytes[1] = type;
    bytes[2] = length >> 8;
    bytes[3] = length;
    put_word(bytes + 4, field->offset);
    put_word(bytes + 8, field->size);
    put_word(bytes + 12, value.size);
    memcpy(bytes + STYXRPC_DIS_SYMBOL_HEADER, name, length);
    if (value.size)
    {
        memcpy(bytes + STYXRPC_DIS_SYMBOL_HEADER + length, value.data, value.size);
    }
    description->used += used;
    ++description->members;
    return 1;
}


/* EN: Translate one checked declaration into its public reflection kind.
 * RU: Преобразовать проверенную декларацию в вид открытого символа. */
static char reflection_kind(const Decl *decl)
{
    switch (decl->store)
    {
    case Dconst: return decl->ty->kind == Texception ? 'e' : 'c';
    case Dtype: return 't';
    case Dfn: return 'f';
    case Dglobal:
    case Dfield: return 'v';
    default: return 0;
    }
}


/* EN: Index an ADT's named constants, data fields and methods by qualified name.
 * RU: Индексировать константы, поля и методы ADT по составному имени. */
static int adt_members(Description *description, const Decl *adt, const LimboSourceMember *field)
{
    for (const Decl *decl = adt->ty->ids; decl; decl = decl->next)
    {
        char kind = reflection_kind(decl);
        if (!kind || !decl->sym)
        {
            continue;
        }
        char name[STYXRPC_DIS_SYMBOL_NAME + 2];
        size_t length = snprint(name, sizeof(name), "%s.%s", adt->sym->name, decl->sym->name);
        if (length > STYXRPC_DIS_SYMBOL_NAME || !symbol(description, decl, field, name, kind))
        {
            return 0;
        }
    }
    return 1;
}


/* EN: Index the public fields of this module, retaining their exact source spans.
 * RU: Индексировать открытые поля модуля с точными диапазонами исходника. */
static int members(Description *description, const Decl *module)
{
    for (const Decl *decl = module->ty->ids; decl; decl = decl->next)
    {
        char kind = reflection_kind(decl);
        if (!kind || !decl->sym)
        {
            continue;
        }
        const LimboSourceMember *field = location(description->block, decl->sym);
        if (!field)
        {
            continue; /* A compiler-synthesized declaration has no public source name. */
        }
        if (!symbol(description, decl, field, decl->sym->name, kind) ||
            (kind == 't' && decl->ty->kind == Tadt && decl->ty->decl == decl &&
             !adt_members(description, decl, field)))
        {
            return 0;
        }
    }
    return 1;
}


/* EN/RU: See interface_source.h. / См. interface_source.h. */
void limbo_interface_write(const Decl *module)
{
    const LimboInterfaceSource *block = limbo_interface_source(module);
    size_t length = strlen(module->sym->name);
    if (!block || !length || length > STYXRPC_DIS_INFO_NAME ||
        block->source.size > STYXRPC_DIS_INFO_LIMIT - STYXRPC_DIS_INFO_HEADER - length)
    {
        return;
    }
    unsigned char *bytes = malloc(STYXRPC_DIS_INFO_LIMIT);
    if (!bytes)
    {
        fatal("out of memory writing Dis module interface");
    }
    memcpy(bytes, STYXRPC_DIS_INFO_MAGIC, 4);
    put_word(bytes + 4, block->source.size);
    bytes[8] = length >> 8;
    bytes[9] = length;
    memcpy(bytes + STYXRPC_DIS_INFO_HEADER, module->sym->name, length);
    memcpy(bytes + STYXRPC_DIS_INFO_HEADER + length, block->source.data, block->source.size);
    Description description = {bytes, STYXRPC_DIS_INFO_HEADER + length + block->source.size, 0, block};
    StyxRpcDisInfo info;
    if (members(&description, module) && styxrpc_dis_info_parse(bytes, description.used, &info))
    {
        if (Bwrite(bout, bytes, description.used) != description.used)
        {
            fatal("cannot write Dis module interface");
        }
        disword(description.used);
        if (Bwrite(bout, STYXRPC_DIS_INFO_FOOTER, STYXRPC_DIS_INFO_TAIL - 4) != STYXRPC_DIS_INFO_TAIL - 4)
        {
            fatal("cannot write Dis interface footer");
        }
    }
    else
    {
        warn(module->src.start, "Dis interface metadata exceeds the supported format");
    }
    free(bytes);
}
