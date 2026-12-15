/* Copyright (c) 2026 bhgv
 * EN: Index public script traits in ABC 46.16 for the native source linker.
 * RU: Индексировать публичные свойства скриптов ABC 46.16 для компоновщика.
 */
#include "swc_pool.h"
#include <stdlib.h>
#include <string.h>

/* EN: Recognize the built-in Number QName at the next type index.
 * RU: Узнать встроенный Number по очередному индексу типа. */
static int number_type(Reader *reader)
{
    const uint32_t index = swl_abc_u30(reader);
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
    reader->method_count = swl_abc_records(reader, 4, 0);
    reader->methods = calloc(reader->method_count ? reader->method_count : 1, sizeof(*reader->methods));
    if (!reader->methods)
    {
        return 0;
    }
    for (size_t i = 0; i < reader->method_count && !reader->failed; ++i)
    {
        const size_t parameters = swl_abc_records(reader, 1, 0);
        int numeric = number_type(reader);
        for (size_t j = 0; j < parameters && !reader->failed; ++j)
        {
            numeric &= number_type(reader);
        }
        swl_abc_u30(reader); /* Debug method name. */
        const unsigned flags = swl_abc_byte(reader);
        size_t optional = 0;
        if (flags & 0x08U) /* HAS_OPTIONAL */
        {
            optional = swl_abc_records(reader, 2, 0);
            if (optional > parameters)
            {
                return 0;
            }
            for (size_t j = 0; j < optional && !reader->failed; ++j)
            {
                swl_abc_u30(reader);
                swl_abc_byte(reader);
            }
        }
        if (flags & 0x80U) /* HAS_PARAM_NAMES */
        {
            swl_abc_skip_indices(reader, parameters);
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
    SwlSwcDefinition item = {package.data, local.data, package.size, local.size, 0, 0, 0, 0,
        class_definition, reader->block_index};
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
    const size_t count = swl_abc_records(reader, 4, 0);
    for (size_t i = 0; i < count && !reader->failed; ++i)
    {
        const uint32_t index = swl_abc_u30(reader);
        if (!index || index >= reader->name_count)
        {
            return 0;
        }
        const unsigned tag = swl_abc_byte(reader);
        const unsigned kind = tag & 15U;
        const Signature *signature = NULL;
        swl_abc_u30(reader); /* Slot or dispatch index. */
        const uint32_t value = swl_abc_u30(reader);
        switch (kind)
        {
        case 0: case 6: /* Slot or Const: value holds the type index. */
            if (swl_abc_u30(reader))
            {
                swl_abc_byte(reader); /* Explicit default value kind. */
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
            const size_t metadata = swl_abc_records(reader, 1, 0);
            for (size_t j = 0; j < metadata; ++j)
            {
                const uint32_t item = swl_abc_u30(reader);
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
        if (library && !name->scope)
        {
            reader->keep_block = 1;
        }
    }
    return !reader->failed;
}

/* EN: Read declarations and walk method bodies to the end of the ABC record.
 * RU: Прочитать объявления и пройти тела методов до конца записи ABC. */
static int read_tables(Reader *reader, SwlSwc *library, size_t *capacity)
{
    reader->metadata_count = swl_abc_records(reader, 2, 0);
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
        const uint32_t name = swl_abc_u30(reader);
        if (name >= reader->string_count)
        {
            return 0;
        }
        const Slice text = reader->strings[name];
        reader->excluded[i] = text.size == sizeof("ExcludeClass") - 1U &&
            !memcmp(text.data, "ExcludeClass", text.size);
        swl_abc_skip_indices(reader, swl_abc_records(reader, 2, 0) * 2U);
    }
    const size_t classes = swl_abc_records(reader, 8, 0);
    for (size_t i = 0; i < classes && !reader->failed; ++i)
    {
        swl_abc_skip_indices(reader, 2); /* Name and super. */
        if (swl_abc_byte(reader) & 8U)
        {
            swl_abc_u30(reader); /* Protected namespace. */
        }
        swl_abc_skip_indices(reader, swl_abc_records(reader, 1, 0)); /* Interfaces. */
        if (swl_abc_u30(reader) >= reader->method_count || !traits(reader, NULL, NULL))
        {
            return 0;
        }
    }
    for (size_t i = 0; i < classes; ++i)
    {
        if (swl_abc_u30(reader) >= reader->method_count || !traits(reader, NULL, NULL))
        {
            return 0;
        }
    }
    const size_t scripts = swl_abc_records(reader, 2, 0);
    if (scripts != 1 || classes != 1)
    {
        reader->root = NULL;
    }
    for (size_t i = 0; i < scripts; ++i)
    {
        if (swl_abc_u30(reader) >= reader->method_count || !traits(reader, library, capacity))
        {
            return 0;
        }
    }
    const size_t bodies = swl_abc_records(reader, 8, 0);
    for (size_t i = 0; i < bodies; ++i)
    {
        if (swl_abc_u30(reader) >= reader->method_count)
        {
            return 0;
        }
        swl_abc_skip_indices(reader, 4); /* Stack/register and scope bounds. */
        swl_abc_take(reader, swl_abc_u30(reader));
        swl_abc_skip_indices(reader, swl_abc_records(reader, 5, 0) * 5U); /* Exception table. */
        if (!traits(reader, NULL, NULL))
        {
            return 0;
        }
    }
    return !reader->failed && reader->at == reader->end;
}

/* EN/RU: See swc_internal.h. / См. swc_internal.h. */
int swl_swc_index(SwlSwc *library, size_t *capacity, const SwlAbcBlock *block,
    size_t block_index, const char *root, int *wrapper)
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
    reader.block_index = block_index;
    const int ok = swl_abc_read_pools(&reader) && read_methods(&reader) && read_tables(&reader, library, capacity);
    *wrapper = reader.wrapper;
    library->retained[block_index] = reader.keep_block != 0;
    free(reader.excluded);
    free(reader.methods);
    swl_abc_dispose_pools(&reader);
    return ok;
}
