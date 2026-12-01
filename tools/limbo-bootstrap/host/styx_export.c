/* Copyright (c) 2026 bhgv
 * EN: Describe resolved export and import types using the compiler linkage order.
 * RU: Описание типов экспортов и импортов в порядке таблицы связей компилятора.
 */
#include "limbo.h"
#include "styx_export.h"
#include "interface_source.h"

#ifdef LIMBO_FIR_LINKER
#include "fir_dis.h"
/* Include the Styx footer in the same staged image as the module's code. */
#define Bputc limbo_fir_byte
#define Bwrite limbo_fir_write
#endif

#define SHAPE_MAX 48U /* Shape bytes excluding NUL, consistent with hosted Dis. */
#define TABLE_MAX 65536U /* Limit for each section, including its final marker. */
#define DEPTH_MAX 6U /* Per-value bound on nested compiler types. */
#define REF_NAMES_METHOD 8192U /* Upper bound for one argument and result name map. */
#define REF_NAMES_RESULT 128U /* Base offset for result sites. */
#define REF_NAMES_MARKER "RN1\n" /* Shared Styx metadata version. */
#define FIELD_LIMIT 8U /* Maximum direct fields at one named ADT site. */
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
static int collect_names(Shape *shape, const Type *type)
{
    RefNames *names = shape->names;
    if (!names || names->unavailable)
    {
        return 1;
    }
    if (sizeof(names->bytes) - names->size < 2)
    {
        return 0;
    }
    size_t start = names->size;
    names->bytes[names->size++] = shape->base + shape->size;
    size_t count_at = names->size++;
    unsigned count = 0;
    for (const Decl *field = type->ids; field; field = field->next)
    {
        if (field->store == Dfield)
        {
            const char *name = field->sym ? field->sym->name : nil;
            size_t size = name ? strlen(name) : 0;
            if (++count > FIELD_LIMIT || !size || size > FIELD_NAME_LIMIT || !strcmp(name, "__proto__") ||
                size + 1 > sizeof(names->bytes) - names->size)
            {
                names->size = start;
                return 0;
            }
            memcpy(names->bytes + names->size, name, size + 1);
            names->size += size + 1;
        }
    }
    names->bytes[count_at] = count;
    if (!count)
    {
        names->size = start;
    }
    return count != 0;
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
        return token(shape, 's');
    case Tarray:
        return token(shape, 'a') && token(shape, '[') &&
            shape_type(shape, type->tof, depth + 1) && token(shape, ']');
    case Tlist:
        return token(shape, 'l') && token(shape, '[') &&
            shape_type(shape, type->tof, depth + 1) && token(shape, ']');
    case Tchan:
        return token(shape, 'c') && token(shape, '[') &&
            shape_type(shape, type->tof, depth + 1) && token(shape, ']');
    case Tadt:
        if (type->tags || type->polys)
        {
            return 0;
        }
        collect_names(shape, type);
        /* EN: A plain value ADT uses the same field layout as a tuple.
         * RU: Обычный ADT-значение использует раскладку полей кортежа. */
        /* fall through */
    case Ttuple:
        if (!token(shape, '('))
        {
            return 0;
        }
        unsigned fields = 0;
        for (const Decl *field = type->ids; field; field = field->next)
        {
            if (type->kind == Ttuple || field->store == Dfield)
            {
                if (!shape_type(shape, field->ty, depth + 1))
                {
                    return 0;
                }
                ++fields;
            }
        }
        /* EN: The shared shape grammar requires at least two members within a tuple.
         * RU: Общая грамматика форм требует не менее двух членов внутри кортежа. */
        return fields >= 2 && token(shape, ')');
    case Tref:
        type = type->tof;
        if (table_handle(type))
        {
            return token(shape, 'h');
        }
        if (!type || type->kind != Tadt || type->tags || type->polys)
        {
            return 0;
        }
        if (!collect_names(shape, type) && shape->names)
        {
            shape->names->unavailable = 1;
        }
        if (!token(shape, 'r') || !token(shape, '['))
        {
            return 0;
        }
        for (const Decl *field = type->ids; field; field = field->next)
        {
            if (field->store == Dfield &&
                !shape_type(shape, field->ty, depth + 1))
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


/* EN: Build owned name maps for the same ordered exports as the type table.
 * RU: Собрать собственные карты имён для экспортов из таблицы типов. */
static StyxRpcDisBytes build_names(Decl *module)
{
    size_t shapes_size = 4;
    size_t names_size = sizeof(REF_NAMES_MARKER) - 1;
    unsigned char *bytes = malloc(STYXRPC_DIS_NAMES_LIMIT);
    if (!bytes)
    {
        fatal("cannot allocate Styx field-name maps");
    }
    memcpy(bytes, REF_NAMES_MARKER, names_size);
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
            6 + length + 1 + names.size > STYXRPC_DIS_NAMES_LIMIT - names_size)
        {
            continue;
        }
        unsigned long signature = sign(entry);
        unsigned char *record = bytes + names_size;
        record[0] = signature >> 24;
        record[1] = signature >> 16;
        record[2] = signature >> 8;
        record[3] = signature;
        record[4] = names.size >> 8;
        record[5] = names.size;
        memcpy(record + 6, name, length + 1);
        memcpy(record + 6 + length + 1, names.bytes, names.size);
        names_size += 6 + length + 1 + names.size;
    }
    if (names_size != sizeof(REF_NAMES_MARKER) - 1)
    {
        return (StyxRpcDisBytes){bytes, names_size};
    }
    free(bytes);
    return (StyxRpcDisBytes){0};
}


/* EN: Pack and write the optional metadata after the checked shape tables.
 * RU: Сжать и записать необязательные метаданные за таблицами форм. */
static void write_metadata(Decl *module)
{
    StyxRpcDisBytes names = build_names(module);
    StyxRpcDisBytes info = limbo_interface_build(module);
    if (names.size || info.size)
    {
        StyxRpcDisBytes packed;
        if (!styxrpc_dis_metadata_pack(names, info, &packed) ||
            Bwrite(bout, (void *)packed.data, packed.size) != packed.size)
        {
            fatal("cannot write compressed Dis metadata");
        }
        disword(packed.size);
        if (Bwrite(bout, STYXRPC_DIS_INFO_FOOTER, STYXRPC_DIS_INFO_TAIL - 4) != STYXRPC_DIS_INFO_TAIL - 4)
        {
            fatal("cannot write Dis metadata footer");
        }
        free((void *)packed.data);
    }
    free((void *)names.data);
    free((void *)info.data);
}


/* EN/RU: See styx_export.h. / См. styx_export.h. */
void limbo_styx_export(Decl *module, Decl *ldts)
{
    if (IBY2WD != 8)
    {
        return;
    }
    if (Bwrite(bout, STYXRPC_DIS_TABLE_MAGIC, STYXRPC_DIS_TABLE_MAGIC_SIZE) != STYXRPC_DIS_TABLE_MAGIC_SIZE)
    {
        fatal("cannot write Styx type table");
    }
    write_exports(module);
    write_imports(ldts);
    write_metadata(module);
}
