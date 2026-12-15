/* Copyright (c) 2026 bhgv
 * EN: Decode the ABC pools and report conservative named script dependencies.
 * RU: Читать пулы ABC и сообщать возможные именные зависимости скриптов.
 */
#include "swc_pool.h"
#include <stdlib.h>
#include <string.h>


/* EN: Advance only across bytes owned by this ABC record.
 * RU: Читать только в пределах этой записи ABC. */
const unsigned char *swl_abc_take(Reader *reader, size_t count)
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
unsigned swl_abc_byte(Reader *reader)
{
    const unsigned char *at = swl_abc_take(reader, 1);
    return at ? *at : 0;
}

/* EN: Read an ABC variable-width 32-bit pool integer.
 * RU: Прочитать 32-битное целое пула переменной длины. */
static uint32_t varuint(Reader *reader)
{
    uint32_t value = 0;
    for (unsigned shift = 0; shift <= 28; shift += 7)
    {
        const unsigned part = swl_abc_byte(reader);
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
uint32_t swl_abc_u30(Reader *reader)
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
size_t swl_abc_records(Reader *reader, size_t width, int pool)
{
    const uint32_t count = swl_abc_u30(reader);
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
void swl_abc_skip_indices(Reader *reader, size_t count)
{
    while (count-- && !reader->failed)
    {
        swl_abc_u30(reader);
    }
}

/* EN: Visit one exact package candidate. Both indices refer to reader's pools.
 * RU: Передать точное имя пакета. Оба индекса относятся к пулам reader. */
static void package_reference(Reader *reader, uint32_t scope, uint32_t local)
{
    if (!reader->reference || reader->opaque || !local)
    {
        return;
    }
    if (!reader->reference_budget)
    {
        reader->opaque = 1;
        return;
    }
    --reader->reference_budget;
    const uint32_t package = reader->reference_packages[scope];
    if (package)
    {
        reader->reference(reader->user, reader->strings[package - 1U], reader->strings[local]);
    }
}


/* EN: Visit all fixed candidate namespaces of the given local name.
 * RU: Перебрать фиксированные пространства указанного локального имени. */
static int set_references(Reader *reader, uint32_t set, uint32_t local)
{
    if (!reader->reference || reader->opaque)
    {
        return 1;
    }
    if (!set || set >= reader->set_count || local >= reader->string_count)
    {
        return 0;
    }
    const Slice indices = reader->namespace_sets[set];
    Reader cursor = {0};
    cursor.at = indices.data;
    cursor.end = indices.data + indices.size;
    while (cursor.at < cursor.end && !reader->opaque)
    {
        const uint32_t scope = swl_abc_u30(&cursor);
        if (cursor.failed || !scope || scope >= reader->package_count)
        {
            return 0;
        }
        package_reference(reader, scope, local);
    }
    return 1;
}


/* EN: Record public QNames and report fixed package candidates.
 * RU: Сохранить открытые QName и передать фиксированные имена пакетов. */
static int read_names(Reader *reader)
{
    /* Multiname tags from the ABC 46.16 constant pool. */
    reader->name_count = swl_abc_records(reader, 1, 1) + 1U;
    reader->names = calloc(reader->name_count, sizeof(*reader->names));
    if (!reader->names)
    {
        return 0;
    }
    for (size_t i = 1; i < reader->name_count && !reader->failed; ++i)
    {
        const unsigned kind = swl_abc_byte(reader);
        switch (kind)
        {
        case 0x07: case 0x0d: /* QName, QNameA */
        {
            const uint32_t scope = swl_abc_u30(reader);
            const uint32_t local = swl_abc_u30(reader);
            if ((kind == 0x07 || reader->reference) &&
                (!scope || scope >= reader->package_count || local >= reader->string_count))
            {
                return 0;
            }
            if (kind == 0x07)
            {
                reader->names[i].scope = reader->packages[scope];
                reader->names[i].local = local;
                reader->names[i].namespace_index = scope;
                if (reader->contract_names)
                {
                    reader->names[i].contract = reader->contract_names[scope];
                }
            }
            package_reference(reader, scope, local);
            break;
        }
        case 0x09: case 0x0e: /* Multiname(A) */
        {
            const uint32_t local = swl_abc_u30(reader);
            const uint32_t set = swl_abc_u30(reader);
            if (!set_references(reader, set, local))
            {
                return 0;
            }
            if (kind == 0x09 && reader->class_scan && set && set < reader->set_count && local < reader->string_count)
            {
                const Slice names = reader->namespace_sets[set];
                if (names.size)
                {
                    Reader cursor = {0};
                    cursor.at = names.data;
                    cursor.end = names.data + names.size;
                    const uint32_t scope = swl_abc_u30(&cursor);
                    if (!cursor.failed && cursor.at == cursor.end && scope && scope < reader->package_count)
                    {
                        reader->names[i].type_scope = reader->packages[scope];
                        reader->names[i].local = local;
                    }
                }
            }
            break;
        }
        case 0x0f: case 0x10: case 0x1b: case 0x1c:
            swl_abc_skip_indices(reader, 1); /* RTQName(A), MultinameL(A) */
            reader->opaque = 1;
            break;
        case 0x11: case 0x12:
            reader->opaque = 1; /* RTQNameL(A) */
            break;
        case 0x1d:
            swl_abc_u30(reader); /* TypeName base. */
            swl_abc_skip_indices(reader, swl_abc_records(reader, 1, 0));
            break;
        default: return 0;
        }
    }
    return !reader->failed;
}


/* EN: Locate known reflective entry points without interpreting their code.
 * RU: Распознать известные точки рефлексии без исполнения кода. */
static int reflective_name(Slice text)
{
    static const char *const names[] = {
        "ApplicationDomain", "Loader", "getDefinition", "hasDefinition", "getDefinitionByName"
    }; /* SWF 9 domain lookups. / Поиск в домене SWF 9. */
    for (size_t i = 0; i < sizeof(names) / sizeof(*names); ++i)
    {
        const size_t length = strlen(names[i]);
        if (text.size == length && !memcmp(text.data, names[i], length))
        {
            return 1;
        }
    }
    return 0;
}


/* EN: Borrow string slices and allocate the public name tables.
 * RU: Заимствовать строки и выделить таблицы публичных имён. */
int swl_abc_read_pools(Reader *reader)
{
    for (unsigned pool = 0; pool < 2; ++pool)
    {
        const size_t count = swl_abc_records(reader, 1, 1);
        for (size_t i = 0; i < count && !reader->failed; ++i)
        {
            varuint(reader);
        }
    }
    swl_abc_take(reader, swl_abc_records(reader, 8, 1) * 8U);
    reader->string_count = swl_abc_records(reader, 1, 1) + 1U;
    reader->strings = calloc(reader->string_count, sizeof(*reader->strings));
    if (!reader->strings)
    {
        return 0;
    }
    reader->strings[0].data = reader->at; /* Empty namespace sentinel. */
    for (size_t i = 1; i < reader->string_count && !reader->failed; ++i)
    {
        const size_t length = swl_abc_u30(reader);
        reader->strings[i].data = swl_abc_take(reader, length);
        reader->strings[i].size = length;
        if (reader->reference && !reader->failed && reflective_name(reader->strings[i]))
        {
            reader->opaque = 1;
        }
    }
    reader->package_count = swl_abc_records(reader, 2, 1) + 1U;
    reader->packages = calloc(reader->package_count, sizeof(*reader->packages));
    if (!reader->packages)
    {
        return 0;
    }
    if (reader->reference)
    {
        reader->reference_packages = calloc(reader->package_count, sizeof(*reader->reference_packages));
        if (!reader->reference_packages)
        {
            return 0;
        }
    }
    if (reader->member)
    {
        reader->contract_names = calloc(reader->package_count, sizeof(*reader->contract_names));
        if (!reader->contract_names)
        {
            return 0;
        }
    }
    if (reader->class_scan)
    {
        reader->protected_names = calloc(reader->package_count, sizeof(*reader->protected_names));
        if (!reader->protected_names)
        {
            return 0;
        }
    }
    for (size_t i = 1; i < reader->package_count && !reader->failed; ++i)
    {
        const unsigned kind = swl_abc_byte(reader);
        const uint32_t uri = swl_abc_u30(reader);
        if (uri >= reader->string_count)
        {
            return 0;
        }
        if (kind == 0x16) /* PackageNamespace */
        {
            reader->packages[i] = uri + 1U;
        }
        if (reader->contract_names && kind == 0x08) /* Namespace */
        {
            reader->contract_names[i] = uri + 1U;
        }
        if (reader->protected_names && kind == 0x18) /* ProtectedNamespace */
        {
            reader->protected_names[i] = uri + 1U;
        }
        if (reader->reference && (kind == 0x16 || kind == 0x17)) /* PackageInternalNs */
        {
            reader->reference_packages[i] = uri + 1U;
        }
    }
    reader->set_count = swl_abc_records(reader, 1, 1) + 1U;
    if (reader->reference || reader->class_scan)
    {
        reader->namespace_sets = calloc(reader->set_count, sizeof(*reader->namespace_sets));
        if (!reader->namespace_sets)
        {
            return 0;
        }
    }
    for (size_t i = 1; i < reader->set_count && !reader->failed; ++i)
    {
        const size_t count = swl_abc_records(reader, 1, 0);
        const unsigned char *start = reader->at;
        swl_abc_skip_indices(reader, count);
        if (reader->namespace_sets)
        {
            const Slice indices = {start, (size_t)(reader->at - start)};
            reader->namespace_sets[i] = indices;
        }
    }
    return read_names(reader);
}

/* EN/RU: See swc_pool.h. / См. swc_pool.h. */
void swl_abc_dispose_pools(Reader *reader)
{
    free(reader->names);
    free(reader->contract_names);
    free(reader->protected_names);
    free(reader->namespace_sets);
    free(reader->reference_packages);
    free(reader->packages);
    free(reader->strings);
}


/* EN/RU: See swc_pool.h. / См. swc_pool.h. */
int swl_abc_qname(const Reader *reader, uint32_t index, SwlSwcQName *result)
{
    if (!index)
    {
        memset(result, 0, sizeof(*result));
        return 1;
    }
    if (index >= reader->name_count)
    {
        return 0;
    }
    const Name *name = &reader->names[index];
    const uint32_t scope = name->scope ? name->scope : name->type_scope;
    if (!scope)
    {
        return 0;
    }
    const Slice package = reader->strings[scope - 1U];
    const Slice local = reader->strings[name->local];
    const SwlSwcQName qualified = {package.data, local.data, package.size, local.size};
    *result = qualified;
    return local.size != 0;
}


/* EN/RU: See swc_pool.h. / См. swc_pool.h. */
int swl_abc_interfaces(Reader *reader, SwlSwcClass *output)
{
    const size_t count = swl_abc_records(reader, 1, 0);
    if (!output)
    {
        swl_abc_skip_indices(reader, count);
        return !reader->failed;
    }
    if (count > SWL_SWC_INTERFACE_LIMIT)
    {
        return 0;
    }
    for (size_t i = 0; i < count && !reader->failed; ++i)
    {
        const uint32_t name = swl_abc_u30(reader);
        if (!name || !swl_abc_qname(reader, name, &output->interfaces[i]))
        {
            return 0;
        }
    }
    output->interface_count = (unsigned)count;
    return !reader->failed;
}


/* EN/RU: See swc_pool.h. / См. swc_pool.h. */
int swl_abc_references(const SwlAbcBlock *block, SwlAbcReference reference, void *user)
{
    static const unsigned char version[] = {16, 0, 46, 0}; /* ABC 46.16. */
    if (!block->data || block->size < sizeof(version) || block->size > SWL_LIMIT ||
        memcmp(block->data, version, sizeof(version)))
    {
        return 0;
    }
    Reader reader = {0};
    reader.at = block->data + sizeof(version);
    reader.end = block->data + block->size;
    reader.reference = reference;
    reader.user = user;
    reader.reference_budget = block->size;
    const int selected = swl_abc_read_pools(&reader) && !reader.opaque;
    swl_abc_dispose_pools(&reader);
    return selected;
}
