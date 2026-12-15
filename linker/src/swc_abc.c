/* Copyright (c) 2026 bhgv
 * EN: Index public script traits in ABC 46.16 for the native source linker.
 * RU: Индексировать публичные свойства скриптов ABC 46.16 для компоновщика.
 */
#include "swc_internal.h"
#include <stdlib.h>
#include <string.h>

typedef struct
{
    const unsigned char *data; /* Borrowed constant bytes. / Байты константы. */
    size_t size;              /* Exact slice length. / Длина среза. */
} Slice;

typedef struct
{
    uint32_t scope; /* Package URI string index plus one, or zero. */
    uint32_t local; /* Constant-pool local name index. / Индекс имени. */
} Name;

typedef struct
{
    unsigned parameters; /* Positional parameter count. / Число параметров. */
    unsigned optional;   /* Trailing defaults. / Параметры со значениями по умолчанию. */
    int variadic;        /* Rest array. / Остальные аргументы в массиве. */
    int number_function; /* Number formals and result. / Сигнатура Number. */
} Signature;

typedef struct
{
    const unsigned char *at, *end;
    int failed;
    Slice *strings;
    uint32_t *packages; /* Package URI string index plus one, or zero. */
    Name *names;
    Signature *methods;
    unsigned char *excluded; /* ExcludeClass metadata markers. */
    size_t string_count, package_count, name_count, method_count, metadata_count; /* Table lengths. */
    const char *root;        /* Optional exact qualified SWF root name. */
    int wrapper;
} Reader;

/* EN: Advance only across bytes owned by this ABC record.
 * RU: Читать только в пределах этой записи ABC. */
static const unsigned char *take(Reader *reader, size_t count)
{
    if (reader->failed || count > (size_t)(reader->end - reader->at))
    {
        reader->failed = 1;
        return NULL;
    }
    const unsigned char *at = reader->at;
    reader->at += count;
    return at;
}

/* EN: Read one byte and latch an exhausted cursor.
 * RU: Прочитать байт и запомнить конец входа. */
static unsigned byte(Reader *reader)
{
    const unsigned char *at = take(reader, 1);
    return at ? *at : 0;
}

/* EN: Read an ABC variable-width 32-bit pool integer.
 * RU: Прочитать 32-битное целое пула переменной длины. */
static uint32_t varuint(Reader *reader)
{
    uint32_t value = 0;
    for (unsigned shift = 0; shift <= 28; shift += 7)
    {
        const unsigned part = byte(reader);
        if (shift == 28 && part > 15)
        {
            reader->failed = 1;
            return 0;
        }
        value |= (uint32_t)(part & 127U) << shift;
        if (!(part & 128U))
        {
            return value;
        }
    }
    return 0;
}

/* EN: Read a counted ABC index or length, checking its range.
 * RU: Прочитать индекс или длину ABC с проверкой диапазона. */
static uint32_t u30(Reader *reader)
{
    const uint32_t value = varuint(reader);
    if (value > UINT32_C(0x3fffffff))
    {
        reader->failed = 1;
        return 0;
    }
    return value;
}

/* EN: Guard a record count by its minimum encoded byte width.
 * RU: Ограничить число записей их минимальным размером в байтах. */
static size_t records(Reader *reader, size_t width, int pool)
{
    const uint32_t count = u30(reader);
    const size_t entries = pool && count ? count - 1U : count;
    if (entries > (size_t)(reader->end - reader->at) / width)
    {
        reader->failed = 1;
        return 0;
    }
    return entries;
}

/* EN: Consume count variable-width fields from the borrowed input.
 * RU: Прочитать count полей переменной длины из входного блока. */
static void skip_indices(Reader *reader, size_t count)
{
    while (count-- && !reader->failed)
    {
        u30(reader);
    }
}

/* EN: Record public QNames and consume other multiname forms.
 * RU: Сохранить публичные QName и прочитать остальные формы имён. */
static int read_names(Reader *reader)
{
    /* Multiname tags from the ABC 46.16 constant pool. */
    reader->name_count = records(reader, 1, 1) + 1U;
    reader->names = calloc(reader->name_count, sizeof(*reader->names));
    if (!reader->names)
    {
        return 0;
    }
    for (size_t i = 1; i < reader->name_count && !reader->failed; ++i)
    {
        switch (byte(reader))
        {
        case 0x07: /* QName */
        {
            const uint32_t scope = u30(reader);
            const uint32_t local = u30(reader);
            if (!scope || scope >= reader->package_count || local >= reader->string_count)
            {
                return 0;
            }
            reader->names[i].scope = reader->packages[scope];
            reader->names[i].local = local;
            break;
        }
        case 0x0d: case 0x09: case 0x0e:
            skip_indices(reader, 2); break; /* QNameA, Multiname, MultinameA */
        case 0x0f: case 0x10: case 0x1b: case 0x1c:
            skip_indices(reader, 1); break; /* RTQName(A), MultinameL(A) */
        case 0x11: case 0x12:
            break; /* RTQNameL(A) */
        case 0x1d:
            u30(reader); /* TypeName base. */
            skip_indices(reader, records(reader, 1, 0));
            break;
        default: return 0;
        }
    }
    return !reader->failed;
}

/* EN: Borrow string slices and allocate the public name tables.
 * RU: Заимствовать строки и выделить таблицы публичных имён. */
static int read_pools(Reader *reader)
{
    for (unsigned pool = 0; pool < 2; ++pool)
    {
        const size_t count = records(reader, 1, 1);
        for (size_t i = 0; i < count && !reader->failed; ++i)
        {
            varuint(reader);
        }
    }
    take(reader, records(reader, 8, 1) * 8U);
    reader->string_count = records(reader, 1, 1) + 1U;
    reader->strings = calloc(reader->string_count, sizeof(*reader->strings));
    if (!reader->strings)
    {
        return 0;
    }
    reader->strings[0].data = reader->at; /* Empty namespace sentinel. */
    for (size_t i = 1; i < reader->string_count && !reader->failed; ++i)
    {
        const size_t length = u30(reader);
        reader->strings[i].data = take(reader, length);
        reader->strings[i].size = length;
    }
    reader->package_count = records(reader, 2, 1) + 1U;
    reader->packages = calloc(reader->package_count, sizeof(*reader->packages));
    if (!reader->packages)
    {
        return 0;
    }
    for (size_t i = 1; i < reader->package_count && !reader->failed; ++i)
    {
        const unsigned kind = byte(reader);
        const uint32_t uri = u30(reader);
        if (uri >= reader->string_count)
        {
            return 0;
        }
        if (kind == 0x16) /* PackageNamespace */
        {
            reader->packages[i] = uri + 1U;
        }
    }
    const size_t sets = records(reader, 1, 1);
    for (size_t i = 0; i < sets && !reader->failed; ++i)
    {
        skip_indices(reader, records(reader, 1, 0));
    }
    return read_names(reader);
}

/* EN: Recognize the built-in Number QName at the next type index.
 * RU: Узнать встроенный Number по очередному индексу типа. */
static int number_type(Reader *reader)
{
    const uint32_t index = u30(reader);
    if (index >= reader->name_count)
    {
        reader->failed = 1;
        return 0;
    }
    const Name *name = &reader->names[index];
    return name->scope && !reader->strings[name->scope - 1U].size &&
        reader->strings[name->local].size == 6 &&
        !memcmp(reader->strings[name->local].data, "Number", 6);
}

/* EN: Read signatures for script traits that reference these methods.
 * RU: Прочитать сигнатуры методов для свойств скриптов. */
static int read_methods(Reader *reader)
{
    reader->method_count = records(reader, 4, 0);
    reader->methods = calloc(reader->method_count ? reader->method_count : 1, sizeof(*reader->methods));
    if (!reader->methods)
    {
        return 0;
    }
    for (size_t i = 0; i < reader->method_count && !reader->failed; ++i)
    {
        const size_t parameters = records(reader, 1, 0);
        int numeric = number_type(reader);
        for (size_t j = 0; j < parameters && !reader->failed; ++j)
        {
            numeric &= number_type(reader);
        }
        u30(reader); /* Debug method name. */
        const unsigned flags = byte(reader);
        size_t optional = 0;
        if (flags & 0x08U) /* HAS_OPTIONAL */
        {
            optional = records(reader, 2, 0);
            if (optional > parameters)
            {
                return 0;
            }
            for (size_t j = 0; j < optional && !reader->failed; ++j)
            {
                u30(reader);
                byte(reader);
            }
        }
        if (flags & 0x80U) /* HAS_PARAM_NAMES */
        {
            skip_indices(reader, parameters);
        }
        reader->methods[i].parameters = (unsigned)parameters;
        reader->methods[i].optional = (unsigned)optional;
        reader->methods[i].variadic = (flags & 0x04U) != 0; /* NEED_REST */
        reader->methods[i].number_function = numeric;
    }
    return !reader->failed;
}

/* EN: Append one public name with its call signature when available.
 * RU: Добавить публичное имя с сигнатурой вызова, если она есть. */
static int definition(SwlSwc *library, size_t *capacity, const Reader *reader,
    const Name *name, const Signature *signature, int class_definition)
{
    const Slice package = reader->strings[name->scope - 1U];
    const Slice local = reader->strings[name->local];
    if (!local.size)
    {
        return 0;
    }
    if (library->definition_count == *capacity)
    {
        const size_t next = *capacity ? *capacity * 2U : 16U;
        if (next > SWL_LIMIT / sizeof(*library->definitions))
        {
            return 0;
        }
        SwlSwcDefinition *items = realloc(library->definitions, next * sizeof(*items));
        if (!items)
        {
            return 0;
        }
        library->definitions = items;
        *capacity = next;
    }
    SwlSwcDefinition item = {package.data, local.data, package.size, local.size, 0, 0, 0, 0, class_definition};
    if (signature)
    {
        item.parameters = signature->parameters;
        item.optional_parameters = signature->optional;
        item.variadic = signature->variadic;
        item.number_function = signature->number_function;
    }
    library->definitions[library->definition_count++] = item;
    return 1;
}

/* EN: Compare a public QName to the library movie's root name.
 * RU: Сравнить публичное QName с корневым именем фильма библиотеки. */
static int root_name(const Reader *reader, const Name *name)
{
    const Slice package = reader->strings[name->scope - 1U];
    const Slice local = reader->strings[name->local];
    const char *root = reader->root;
    const size_t prefix = package.size ? package.size + 1 : 0;
    return strlen(root) == prefix + local.size && !memcmp(root, package.data, package.size) &&
        (!prefix || root[package.size] == '.') && !memcmp(root + prefix, local.data, local.size);
}

/* EN: Skip all traits while collecting only public script definitions.
 * RU: Прочитать формы свойств и собрать только публичные объявления скриптов. */
static int traits(Reader *reader, SwlSwc *library, size_t *capacity)
{
    const size_t count = records(reader, 4, 0);
    for (size_t i = 0; i < count && !reader->failed; ++i)
    {
        const uint32_t index = u30(reader);
        if (!index || index >= reader->name_count)
        {
            return 0;
        }
        const unsigned tag = byte(reader);
        const unsigned kind = tag & 15U;
        const Signature *signature = NULL;
        u30(reader); /* Slot or dispatch index. */
        const uint32_t value = u30(reader);
        switch (kind)
        {
        case 0: case 6: /* Slot or Const: value holds the type index. */
            if (u30(reader))
            {
                byte(reader); /* Explicit default value kind. */
            }
            break;
        case 1: case 2: case 3: case 5: /* Method, Get, Set or Function. */
            if (value >= reader->method_count)
            {
                return 0;
            }
            if (kind == 1 || kind == 5)
            {
                signature = &reader->methods[value];
            }
            break;
        case 4: break; /* Class trait. */
        default: return 0;
        }
        int excluded = 0;
        if (tag & 0x40U)
        {
            const size_t metadata = records(reader, 1, 0);
            for (size_t j = 0; j < metadata; ++j)
            {
                const uint32_t item = u30(reader);
                if (item >= reader->metadata_count)
                {
                    return 0;
                }
                excluded |= reader->excluded[item];
            }
        }
        const Name *name = &reader->names[index];
        if (library && count == 1 && kind == 4 && excluded && name->scope &&
            reader->root && root_name(reader, name))
        {
            reader->wrapper = 1;
        }
        if (library && name->scope && !definition(library, capacity, reader, name, signature, kind == 4))
        {
            return 0;
        }
    }
    return !reader->failed;
}

/* EN: Read declarations and walk method bodies to the end of the ABC record.
 * RU: Прочитать объявления и пройти тела методов до конца записи ABC. */
static int read_tables(Reader *reader, SwlSwc *library, size_t *capacity)
{
    reader->metadata_count = records(reader, 2, 0);
    if (reader->metadata_count)
    {
        reader->excluded = calloc(reader->metadata_count, sizeof(*reader->excluded));
        if (!reader->excluded)
        {
            return 0;
        }
    }
    for (size_t i = 0; i < reader->metadata_count && !reader->failed; ++i)
    {
        const uint32_t name = u30(reader);
        if (name >= reader->string_count)
        {
            return 0;
        }
        const Slice text = reader->strings[name];
        reader->excluded[i] = text.size == sizeof("ExcludeClass") - 1U &&
            !memcmp(text.data, "ExcludeClass", text.size);
        skip_indices(reader, records(reader, 2, 0) * 2U);
    }
    const size_t classes = records(reader, 8, 0);
    for (size_t i = 0; i < classes && !reader->failed; ++i)
    {
        skip_indices(reader, 2); /* Name and super. */
        if (byte(reader) & 8U)
        {
            u30(reader); /* Protected namespace. */
        }
        skip_indices(reader, records(reader, 1, 0)); /* Interfaces. */
        if (u30(reader) >= reader->method_count || !traits(reader, NULL, NULL))
        {
            return 0;
        }
    }
    for (size_t i = 0; i < classes; ++i)
    {
        if (u30(reader) >= reader->method_count || !traits(reader, NULL, NULL))
        {
            return 0;
        }
    }
    const size_t scripts = records(reader, 2, 0);
    if (scripts != 1 || classes != 1)
    {
        reader->root = NULL;
    }
    for (size_t i = 0; i < scripts; ++i)
    {
        if (u30(reader) >= reader->method_count || !traits(reader, library, capacity))
        {
            return 0;
        }
    }
    const size_t bodies = records(reader, 8, 0);
    for (size_t i = 0; i < bodies; ++i)
    {
        if (u30(reader) >= reader->method_count)
        {
            return 0;
        }
        skip_indices(reader, 4); /* Stack/register and scope bounds. */
        take(reader, u30(reader));
        skip_indices(reader, records(reader, 5, 0) * 5U); /* Exception table. */
        if (!traits(reader, NULL, NULL))
        {
            return 0;
        }
    }
    return !reader->failed && reader->at == reader->end;
}

/* EN/RU: See swc_internal.h. / См. swc_internal.h. */
int swl_swc_index(SwlSwc *library, size_t *capacity, const SwlAbcBlock *block,
    const char *root, int *wrapper)
{
    static const unsigned char version[] = {16, 0, 46, 0};
    if (block->size < sizeof(version) || memcmp(block->data, version, sizeof(version)))
    {
        return 0;
    }
    Reader reader = {0};
    reader.at = block->data + sizeof(version);
    reader.end = block->data + block->size;
    reader.root = root;
    const int ok = read_pools(&reader) && read_methods(&reader) && read_tables(&reader, library, capacity);
    *wrapper = reader.wrapper;
    free(reader.excluded);
    free(reader.methods);
    free(reader.names);
    free(reader.packages);
    free(reader.strings);
    return ok;
}
