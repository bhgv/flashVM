/* Copyright (c) 2026 bhgv
 * EN: Describe resolved export and import types using the compiler linkage order.
 * RU: Описание типов экспортов и импортов в порядке таблицы связей компилятора.
 */
#include "limbo.h"
#include "styx_export.h"
#include "interface_source.h"

#define SHAPE_MAX 48U /* Shape bytes excluding NUL, consistent with hosted Dis. */
#define TABLE_MAX 65536U /* Limit for each section, including its final marker. */
#define DEPTH_MAX 6U /* Per-value bound on nested compiler types. */
#define REF_NAMES_LIMIT 32768U /* Maximum optional metadata section including its marker. */
#define REF_NAMES_METHOD 8192U /* Upper bound for one argument and result name map. */
#define REF_NAMES_RESULT 128U /* Base offset for result sites. */
#define REF_NAMES_MARKER "RN1\n" /* Shared Styx metadata version. */
#define FIELD_LIMIT 8U /* Maximum direct fields in an RPC reference. */
#define FIELD_NAME_LIMIT 63U /* Maximum bytes of one field name. */
#define EXPORT_NAME_LIMIT 48U /* Maximum export name that can accompany a map. */


typedef struct RefNames
{
    unsigned char bytes[REF_NAMES_METHOD]; /* Position records in shape order. */
    size_t size; /* Current count of emitted bytes. */
    int unavailable; /* A field cannot be represented in this optional map. */
} RefNames;


typedef struct Shape
{
    char text[SHAPE_MAX]; /* Current shape bytes, counted without NUL. */
    size_t size; /* Bytes written into text. */
    RefNames *names; /* Optional borrowed map shared with the other shape. */
    unsigned base; /* Argument or result offset base. */
} Shape;


/* EN: Append ch to shape and return zero on exhaustion.
 * RU: Добавить ch к shape и вернуть ноль при исчерпании места. */
static int token(Shape *shape, char ch)
{
    if (shape->size == sizeof(shape->text))
    {
        return 0;
    }
    shape->text[shape->size++] = ch;
    return 1;
}


/* EN: Recognize the resolved hosted Bigtable handle before expanding ADT fields.
 * RU: Распознать разрешённый дескриптор Bigtable до раскрытия полей ADT. */
static int table_handle(const Type *type)
{
    const Decl *name = type && type->kind == Tadt ? type->decl : nil;
    const Decl *module = name ? name->dot : nil;
    if (!name || !name->sym || strcmp(name->sym->name, "Handle") ||
        !module || !module->sym || !module->ty || module->ty->kind != Tmodule ||
        strcmp(module->sym->name, "Bigtable"))
    {
        return 0;
    }
    for (const Decl *member = module->ty->ids; member; member = member->next)
    {
        if (member->store == Dconst && member->sym && !strcmp(member->sym->name, "PATH") &&
            member->init && member->init->op == Oconst && member->init->ty && member->init->ty->kind == Tstring &&
            member->init->decl && member->init->decl->sym &&
            !strcmp(member->init->decl->sym->name, "$Bigtable"))
        {
            return 1;
        }
    }
    return 0;
}


/* EN: Remember one ADT's direct fields before descending into its children.
 * RU: Сохранить непосредственные поля ADT перед обходом вложенных типов. */
static void collect_names(Shape *shape, const Type *type)
{
    RefNames *names = shape->names;
    if (!names || names->unavailable)
    {
        return;
    }
    if (sizeof(names->bytes) - names->size < 2)
    {
        names->unavailable = 1;
        return;
    }
    names->bytes[names->size++] = shape->base + shape->size;
    size_t count_at = names->size++;
    unsigned count = 0;
    for (const Decl *field = type->ids; field; field = field->next)
    {
        if (field->store == Dfield)
        {
            const char *name = field->sym ? field->sym->name : nil;
            size_t size = name ? strlen(name) : 0;
            if (++count > FIELD_LIMIT || !size || size > FIELD_NAME_LIMIT ||
                size + 1 > sizeof(names->bytes) - names->size)
            {
                names->unavailable = 1;
                return;
            }
            memcpy(names->bytes + names->size, name, size + 1);
            names->size += size + 1;
        }
    }
    names->bytes[count_at] = count;
    names->unavailable = !count;
}


/* EN: New hosted images retain the managed shape grammar by default.
 * RU: Новые хостовые образы по умолчанию сохраняют управляемую грамматику типов. */
static int managed_types(void)
{
    return !debug['L'] || debug['G'];
}


/* EN: Serialize a supported resolved type with bounded recursion.
 * RU: Записать поддерживаемый разрешённый тип с ограниченной вложенностью. */
static int shape_type(Shape *shape, const Type *type, unsigned depth)
{
    if (!type || depth == DEPTH_MAX)
    {
        return 0;
    }
    switch (type->kind)
    {
    case Tint:
        return token(shape, 'i');
    case Tbig:
        return token(shape, 'b');
    case Tbyte:
        return token(shape, 'y');
    case Treal:
        return token(shape, 'f');
    case Tstring:
        return managed_types() && token(shape, 's');
    case Tarray:
        return managed_types() && token(shape, 'a') && token(shape, '[') &&
            shape_type(shape, type->tof, depth + 1) && token(shape, ']');
    case Tlist:
        return managed_types() && token(shape, 'l') && token(shape, '[') &&
            shape_type(shape, type->tof, depth + 1) && token(shape, ']');
    case Tchan:
        return managed_types() && token(shape, 'c') && token(shape, '[') &&
            shape_type(shape, type->tof, depth + 1) && token(shape, ']');
    case Ttuple:
        if (!token(shape, '('))
        {
            return 0;
        }
        for (const Decl *field = type->ids; field; field = field->next)
        {
            if (!shape_type(shape, field->ty, depth + 1))
            {
                return 0;
            }
        }
        return token(shape, ')');
    case Tref:
        type = type->tof;
        if (managed_types() && table_handle(type))
        {
            return token(shape, 'h');
        }
        if (!type || type->kind != Tadt || type->tags || type->polys)
        {
            return 0;
        }
        collect_names(shape, type);
        if (!token(shape, 'r') || !token(shape, '['))
        {
            return 0;
        }
        for (const Decl *field = type->ids; field; field = field->next)
        {
            if (field->store == Dfield &&
                ((!managed_types() && field->ty->kind != Tint && field->ty->kind != Tbig) ||
                    !shape_type(shape, field->ty, depth + 1)))
            {
                return 0;
            }
        }
        return token(shape, ']');
    default:
        return 0;
    }
}


/* EN: Fill args and result from a checked function, or return zero for omission.
 * RU: Заполнить args и result из проверенной функции либо вернуть ноль. */
static int shape_function(const Type *type, Shape *args, Shape *result)
{
    if (type->kind != Tfn || type->varargs || type->polys || !token(args, '(') || !token(result, '('))
    {
        return 0;
    }
    for (const Decl *arg = type->ids; arg; arg = arg->next)
    {
        if (arg->implicit || !shape_type(args, arg->ty, 0))
        {
            return 0;
        }
    }
    return token(args, ')') &&
        (type->tof->kind == Tnone || shape_type(result, type->tof, 0)) && token(result, ')');
}


/* EN: Write the shared signature and counted type fields of one record.
 * RU: Записать общую сигнатуру и типы с длинами в одной записи. */
static void write_shape(Decl *entry, const Shape *args, const Shape *result)
{
    disword(sign(entry));
    if (Bputc(bout, args->size) < 0 || Bputc(bout, result->size) < 0 ||
        Bwrite(bout, args->text, args->size) != args->size ||
        Bwrite(bout, result->text, result->size) != result->size)
    {
        fatal("cannot write compiled Styx types");
    }
}


/* EN: Write the resolved exported types in the exact dismod order.
 * RU: Записать разрешённые типы экспортов в порядке dismod. */
static void write_exports(Decl *module)
{
    unsigned long index = 0;
    size_t bytes = 4; /* Reserve the final record terminator. */
    for (Decl *entry = module->ty->tof->ids; entry; entry = entry->next, index++)
    {
        Shape args = {0}, result = {0};
        if (entry->store != Dfn || !shape_function(entry->ty, &args, &result))
        {
            continue;
        }
        size_t record = 10 + args.size + result.size;
        if (index >= 0xffffffffUL || record > TABLE_MAX - bytes)
        {
            break;
        }
        bytes += record;
        disword(index);
        write_shape(entry, &args, &result);
    }
    disword(0xffffffffUL);
}


/* EN: Follow disldt exactly, including the positions of omitted entries.
 * RU: Следовать порядку disldt, учитывая позиции пропущенных записей. */
static void write_imports(Decl *ldts)
{
    size_t bytes = 4; /* Reserve the final group terminator. */
    unsigned long group = 0;
    for (Decl *table = ldts; table; table = table->next)
    {
        if (table->store != Dglobal || !table->init)
        {
            continue;
        }
        unsigned long index = 0;
        for (Decl *entry = table->init->decl->ty->ids; entry; entry = entry->next, index++)
        {
            Shape args = {0}, result = {0};
            if (!shape_function(entry->ty, &args, &result))
            {
                continue;
            }
            size_t record = 14 + args.size + result.size;
            if (group >= 0xffffffffUL || index >= 0xffffffffUL || record > TABLE_MAX - bytes)
            {
                disword(0xffffffffUL);
                return;
            }
            bytes += record;
            disword(group);
            disword(index);
            write_shape(entry, &args, &result);
        }
        group++;
    }
    disword(0xffffffffUL);
}


/* EN: Append maps for the exact compiled exports covered by the shape table.
 * RU: Добавить карты для экспортов, представленных в таблице схем. */
static void write_names(Decl *module)
{
    size_t shapes_size = 4;
    size_t names_size = sizeof(REF_NAMES_MARKER) - 1;
    for (Decl *entry = module->ty->tof->ids; entry; entry = entry->next)
    {
        RefNames names = {0};
        Shape args = {{0}, 0, &names, 0};
        Shape result = {{0}, 0, &names, REF_NAMES_RESULT};
        if (entry->store != Dfn || !shape_function(entry->ty, &args, &result))
        {
            continue;
        }
        size_t shape_record = 10 + args.size + result.size;
        if (shape_record > TABLE_MAX - shapes_size)
        {
            break;
        }
        shapes_size += shape_record;
        const char *name = entry->sym->name;
        size_t length = strlen(name);
        if (!names.size || names.unavailable || !length || length > EXPORT_NAME_LIMIT ||
            6 + length + 1 + names.size > REF_NAMES_LIMIT - names_size)
        {
            continue;
        }
        if (names_size == sizeof(REF_NAMES_MARKER) - 1 &&
            Bwrite(bout, REF_NAMES_MARKER, names_size) != names_size)
        {
            fatal("cannot write Styx field names marker");
        }
        disword(sign(entry));
        if (Bputc(bout, names.size >> 8) < 0 || Bputc(bout, names.size & 255U) < 0 ||
            Bwrite(bout, name, length + 1) != length + 1 ||
            Bwrite(bout, names.bytes, names.size) != names.size)
        {
            fatal("cannot write compiled Styx field names");
        }
        names_size += 6 + length + 1 + names.size;
    }
}


/* EN/RU: See styx_export.h. / См. styx_export.h. */
void limbo_styx_export(Decl *module, Decl *ldts)
{
    if (IBY2WD != 8)
    {
        return;
    }
    int named = !debug['L'] || debug['N'];
    const char *marker = named ? "STYXCS3!" : ldts ? "STYXCS2!" : "STYXCS1!";
    if (Bwrite(bout, marker, 8) != 8)
    {
        fatal("cannot write Styx type table");
    }
    write_exports(module);
    if (ldts)
    {
        write_imports(ldts);
    }
    else if (named)
    {
        disword(0xffffffffUL);
    }
    if (named)
    {
        write_names(module);
    }
    if (!debug['L'])
    {
        limbo_interface_write(module);
    }
}
