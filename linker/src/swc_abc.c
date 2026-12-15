/* Copyright (c) 2026 bhgv
 * EN: Index public script traits in ABC 46.16 for the native source linker.
 * RU: Индексировать публичные свойства скриптов ABC 46.16 для компоновщика.
 */
#include "swc_pool.h"
#include <stdlib.h>
#include <string.h>

#define SWL_ABC_TRAIT_KIND 0x0fU      /* Trait kind bits. / Биты вида члена. */
#define SWL_ABC_TRAIT_FINAL 0x10U     /* Trait attribute Final. / Атрибут final. */
#define SWL_ABC_TRAIT_METADATA 0x40U  /* Trait has metadata indices. / Есть метаданные. */
#define SWL_ABC_CLASS_FINAL 0x02U     /* Class disallows subclasses. / Наследование запрещено. */
#define SWL_ABC_CLASS_INTERFACE 0x04U /* Instance entry is an interface. / Запись интерфейса. */
#define SWL_ABC_CLASS_PROTECTED 0x08U /* Class declares protected namespace. / Пространство protected. */

enum SwlTraitKind
{
    WireSlotTrait = 0,     /* Instance storage. / Поле экземпляра. */
    WireMethodTrait = 1,   /* Instance method. / Метод экземпляра. */
    WireGetterTrait = 2,   /* Getter. / Геттер. */
    WireSetterTrait = 3,   /* Setter. / Сеттер. */
    WireClassTrait = 4,    /* Class definition. / Объявление класса. */
    WireFunctionTrait = 5, /* Function definition. / Объявление функции. */
    WireConstTrait = 6     /* Constant storage. / Константа. */
};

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
    if (reader->member && reader->method_count)
    {
        if (reader->method_count > SWL_LIMIT / sizeof(*reader->method_types))
        {
            return 0;
        }
        reader->method_types = calloc(reader->method_count, sizeof(*reader->method_types));
        if (!reader->method_types)
        {
            return 0;
        }
    }
    reader->methods = calloc(reader->method_count ? reader->method_count : 1, sizeof(*reader->methods));
    if (!reader->methods)
    {
        return 0;
    }
    for (size_t i = 0; i < reader->method_count && !reader->failed; ++i)
    {
        const size_t parameters = swl_abc_records(reader, 1, 0);
        if (reader->method_types)
        {
            reader->method_types[i] = reader->at;
        }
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


/* EN: Match an ordinary namespace URI to the selected contract's package and name.
 * RU: Сопоставить URI обычного пространства с пакетом и именем выбранного интерфейса. */
static int contract_name(Slice uri, const SwlSwcQName *contract)
{
    const size_t prefix = contract->package_size ? contract->package_size + 1U : 0;
    return uri.size == prefix + contract->name_size &&
        (!prefix || (uri.data[prefix - 1U] == ':' && !memcmp(uri.data, contract->package, prefix - 1U))) &&
        !memcmp(uri.data + prefix, contract->name, contract->name_size);
}


/* EN: Lend one visible instance trait and its parsed signature to the visitor.
 * RU: Передать обходчику доступный член экземпляра и его сигнатуру. */
static int instance_member(Reader *reader, unsigned tag, uint32_t name, uint32_t value,
    const SwlSwcQName *contract, uint32_t protection)
{
    const unsigned kind = tag & SWL_ABC_TRAIT_KIND;
    const Name *entry = &reader->names[name];
    SwlSwcMember member = {0};
    member.protected_member = protection && entry->namespace_index == protection;
    if (member.protected_member ||
        (contract && entry->contract && contract_name(reader->strings[entry->contract - 1U], contract)))
    {
        const Slice local = reader->strings[entry->local];
        member.name.name = local.data;
        member.name.name_size = local.size;
        if (!local.size || (contract && (kind == WireSlotTrait || kind == WireConstTrait)))
        {
            return 0;
        }
    }
    else if (!entry->scope || reader->strings[entry->scope - 1U].size)
    {
        return 1;
    }
    else if (!swl_abc_qname(reader, name, &member.name))
    {
        return 0;
    }
    if (kind == WireSlotTrait || kind == WireConstTrait)
    {
        member.kind = kind == WireSlotTrait ? SWL_SWC_SLOT : SWL_SWC_CONST;
        return swl_abc_qname(reader, value, &member.type) && reader->member(reader->member_user, &member);
    }
    if ((kind != WireMethodTrait && kind != WireGetterTrait && kind != WireSetterTrait) ||
        value >= reader->method_count)
    {
        return 0;
    }
    const Signature *method = &reader->methods[value];
    member.kind = kind == WireMethodTrait ? SWL_SWC_METHOD : kind == WireGetterTrait ? SWL_SWC_GET : SWL_SWC_SET;
    member.parameters = method->parameters;
    member.optional_parameters = method->optional;
    member.variadic = method->variadic;
    member.final_member = (tag & SWL_ABC_TRAIT_FINAL) != 0;
    if (member.parameters > SWL_LIMIT / sizeof(SwlSwcQName))
    {
        return 0;
    }
    SwlSwcQName *formals = malloc((member.parameters ? member.parameters : 1U) * sizeof(*formals));
    if (!formals)
    {
        return 0;
    }
    member.formals = formals;
    Reader types = {0};
    types.at = reader->method_types[value];
    types.end = reader->end;
    int ok = swl_abc_qname(reader, swl_abc_u30(&types), &member.type);
    for (unsigned i = 0; ok && i < member.parameters; ++i)
    {
        ok = swl_abc_qname(reader, swl_abc_u30(&types), &formals[i]);
    }
    ok = ok && !types.failed && reader->member(reader->member_user, &member);
    free(formals);
    return ok;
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
static int traits(Reader *reader, SwlSwc *library, size_t *capacity, int instance,
    const SwlSwcQName *contract, uint32_t protection)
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
        const unsigned kind = tag & SWL_ABC_TRAIT_KIND;
        const Signature *signature = NULL;
        swl_abc_u30(reader); /* Slot or dispatch index. */
        const uint32_t value = swl_abc_u30(reader);
        switch (kind)
        {
        case WireSlotTrait: case WireConstTrait: /* value holds the type index. */
            if (swl_abc_u30(reader))
            {
                swl_abc_byte(reader); /* Explicit default value kind. */
            }
            break;
        case WireMethodTrait: case WireGetterTrait: case WireSetterTrait: case WireFunctionTrait:
            if (value >= reader->method_count)
            {
                return 0;
            }
            if (kind == WireMethodTrait || kind == WireFunctionTrait)
            {
                signature = &reader->methods[value];
            }
            break;
        case WireClassTrait: break;
        default: return 0;
        }
        int excluded = 0;
        if (tag & SWL_ABC_TRAIT_METADATA)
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
        if (library && count == 1 && kind == WireClassTrait && excluded && name->scope &&
            reader->root && root_name(reader, name))
        {
            reader->wrapper = 1;
        }
        if (library && name->scope && !definition(library, capacity, reader, name, signature, kind == WireClassTrait))
        {
            return 0;
        }
        if (library && !name->scope)
        {
            reader->keep_block = 1;
        }
        if (instance && reader->member && !instance_member(reader, tag, index, value, contract, protection))
        {
            return 0;
        }
    }
    return !reader->failed;
}

/* EN: Read declarations and walk method bodies to the end of the ABC record.
 * RU: Прочитать объявления и пройти тела методов до конца записи ABC. */
static int read_tables(Reader *reader, SwlSwc *library, size_t *capacity,
    const SwlSwcDefinition *target, SwlSwcClass *class_info)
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
    int found = 0;
    for (size_t i = 0; i < classes && !reader->failed; ++i)
    {
        const uint32_t name = swl_abc_u30(reader);
        const uint32_t parent = swl_abc_u30(reader);
        const unsigned flags = swl_abc_byte(reader);
        const uint32_t protection = flags & SWL_ABC_CLASS_PROTECTED ? swl_abc_u30(reader) : 0;
        SwlSwcQName defined;
        const int chosen = target && name && swl_abc_qname(reader, name, &defined) &&
            defined.name_size == target->name_size && defined.package_size == target->package_size &&
            !memcmp(defined.name, target->name, defined.name_size) &&
            !memcmp(defined.package, target->package, defined.package_size);
        if (chosen && (flags & SWL_ABC_CLASS_PROTECTED))
        {
            if (!protection || protection >= reader->package_count || !reader->protected_names[protection])
            {
                return 0;
            }
            const Slice uri = reader->strings[reader->protected_names[protection] - 1U];
            class_info->protected_uri = uri.data;
            class_info->protected_size = uri.size;
        }
        if (!swl_abc_interfaces(reader, chosen ? class_info : NULL))
        {
            return 0;
        }
        const uint32_t constructor = swl_abc_u30(reader);
        const SwlSwcQName *contract = chosen && (flags & SWL_ABC_CLASS_INTERFACE) ? &defined : NULL;
        if (constructor >= reader->method_count || !traits(reader, NULL, NULL, chosen, contract, protection))
        {
            return 0;
        }
        if (chosen)
        {
            if (found || !swl_abc_qname(reader, parent, &class_info->base))
            {
                return 0;
            }
            found = 1;
            const Signature *signature = &reader->methods[constructor];
            class_info->parameters = signature->parameters;
            class_info->optional_parameters = signature->optional;
            class_info->variadic = signature->variadic;
            class_info->final_class = (flags & SWL_ABC_CLASS_FINAL) != 0;
            class_info->interface_type = (flags & SWL_ABC_CLASS_INTERFACE) != 0;
        }
    }
    for (size_t i = 0; i < classes; ++i)
    {
        if (swl_abc_u30(reader) >= reader->method_count || !traits(reader, NULL, NULL, 0, NULL, 0))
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
        if (swl_abc_u30(reader) >= reader->method_count || !traits(reader, library, capacity, 0, NULL, 0))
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
        if (!traits(reader, NULL, NULL, 0, NULL, 0))
        {
            return 0;
        }
    }
    return !reader->failed && reader->at == reader->end && (!target || found);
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
    const int ok = swl_abc_read_pools(&reader) && read_methods(&reader) &&
        read_tables(&reader, library, capacity, NULL, NULL);
    *wrapper = reader.wrapper;
    library->retained[block_index] = reader.keep_block != 0;
    free(reader.excluded);
    free(reader.method_types);
    free(reader.methods);
    swl_abc_dispose_pools(&reader);
    return ok;
}


/* EN/RU: See swl_swc.h. / См. swl_swc.h. */
int swl_swc_class(const SwlSwc *library, const SwlSwcDefinition *definition, SwlSwcClass *output,
    SwlSwcMemberVisitor visitor, void *user)
{
    if (!library || !definition || !output || !definition->class_definition ||
        !definition->name || !definition->package || !library->blocks || definition->block_index >= library->block_count)
    {
        return 0;
    }
    const SwlAbcBlock *block = &library->blocks[definition->block_index];
    static const unsigned char version[] = {16, 0, 46, 0}; /* ABC 46.16. */
    if (!block->data || block->size < sizeof(version) || block->size > SWL_LIMIT ||
        memcmp(block->data, version, sizeof(version)))
    {
        return 0;
    }
    Reader reader = {0};
    reader.at = block->data + sizeof(version);
    reader.end = block->data + block->size;
    reader.member = visitor;
    reader.member_user = user;
    reader.class_scan = 1;
    SwlSwcClass parsed = {0};
    const int ok = swl_abc_read_pools(&reader) && read_methods(&reader) &&
        read_tables(&reader, NULL, NULL, definition, &parsed);
    free(reader.excluded);
    free(reader.method_types);
    free(reader.methods);
    swl_abc_dispose_pools(&reader);
    if (ok)
    {
        *output = parsed;
    }
    return ok;
}
