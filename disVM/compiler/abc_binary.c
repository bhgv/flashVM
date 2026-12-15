/* Copyright (c) 2026 bhgv
 * EN: Adapt binary superclass signatures to the native AS3 class linker.
 * RU: Передавать сигнатуры базовых классов SWC нативному линкеру AS3.
 */
#include "abc_libraries.h"
#include "fir_abc_names.h"
#include <stdlib.h>

#define DVM_BINARY_TRAITS 256U /* Maximum copied public members per class. / Предел открытых членов. */

typedef struct DvmAbcBinary
{
    struct DvmAbcBinary *next;      /* Next owned cached signature. / Следующая сигнатура. */
    FirAbcClassSource declaration;  /* Owned metadata with no FIR streams. / Метаданные без тел FIR. */
    DvmAbcContract contract;        /* Resolved edges of a binary interface. / Базы интерфейса. */
    FirAbcDisplayBase base;          /* Resolved player base. / Разрешённый класс плеера. */
    char name[FIR_TEXT];             /* Stable name borrowed by declaration. / Стабильное полное имя. */
    char protected_uri[FIR_TEXT];    /* Stable protected namespace spelling. / Имя пространства protected. */
} DvmAbcBinary;


/* EN: Borrow an exact already-resolved declaration, independent of its kind.
 * RU: Заимствовать точное разрешённое объявление независимо от его вида. */
static const DvmAbcBinary *cached(const DvmAbcLibraries *set, const char *name)
{
    for (const DvmAbcBinary *node = set->binary; node; node = node->next)
    {
        if (!strcmp(node->name, name))
        {
            return node;
        }
    }
    return NULL;
}


/* EN: Copy counted ABC QName parts as a canonical FIR name.
 * RU: Скопировать части QName с длинами в каноническое имя FIR. */
static int qualified_name(const SwlSwcQName *name, char *output)
{
    const size_t prefix = name->package_size ? name->package_size + 1U : 0;
    if (!name->name || !name->name_size || prefix >= FIR_TEXT || name->name_size >= FIR_TEXT - prefix ||
        memchr(name->name, 0, name->name_size) ||
        (prefix && memchr(name->package, 0, name->package_size)))
    {
        return 0;
    }
    if (prefix)
    {
        memcpy(output, name->package, name->package_size);
        output[prefix - 1U] = '.';
    }
    memcpy(output + prefix, name->name, name->name_size);
    output[prefix + name->name_size] = 0;
    return fir_abc_name(output);
}


/* EN: Convert one exact signature type without evaluating any default values.
 * RU: Преобразовать точный тип сигнатуры без вычисления значений по умолчанию. */
static int binary_type(const SwlSwcQName *name, FirAbcType *target)
{
    if (!name->name)
    {
        target->kind = T_ANY;
        return 1;
    }
    char text[FIR_TEXT];
    if (!qualified_name(name, text))
    {
        return 0;
    }
    static const struct
    {
        const char *name; /* Package-free spelling. / Имя без пакета. */
        FirType type;    /* FIR primitive kind. / Примитив FIR. */
    } primitives[] = {
        {"Number", T_F64}, {"int", T_I32}, {"uint", T_ABC_UINT},
        {"Boolean", T_BOOL}, {"String", T_STRING}, {"void", T_VOID}
    }; /* Primitive ABC signature mapping. / Типы примитивных сигнатур. */
    for (size_t i = 0; i < sizeof(primitives) / sizeof(*primitives); ++i)
    {
        if (!strcmp(text, primitives[i].name))
        {
            target->kind = primitives[i].type;
            return 1;
        }
    }
    target->kind = T_ABC_CLASS;
    strcpy(target->name, text);
    return 1;
}


/* EN: Require valid accessor signatures and no conflicting public declarations.
 * RU: Проверить сигнатуры аксессоров и отсутствие конфликтующих открытых объявлений. */
static int member_shape(const FirAbcClassSource *source, const FirAbcClassMember *member)
{
    if ((member->accessor == FIR_ABC_ACCESSOR_GET &&
            (member->parameters || member->type.kind == T_VOID || member->binary_variadic)) ||
        (member->accessor == FIR_ABC_ACCESSOR_SET &&
            (member->parameters != 1 || member->type.kind != T_VOID || member->defaults.count ||
                member->binary_variadic)) ||
        (!member->binary_method && member->type.kind == T_VOID))
    {
        return 0;
    }
    for (size_t i = 0; i < source->count; ++i)
    {
        const FirAbcClassMember *prior = &source->members[i];
        if (!strcmp(member->name, prior->name))
        {
            if (member->accessor == FIR_ABC_ACCESSOR_NONE || prior->accessor == FIR_ABC_ACCESSOR_NONE ||
                member->accessor == prior->accessor)
            {
                return 0;
            }
            const FirAbcClassMember *get = member->accessor == FIR_ABC_ACCESSOR_GET ? member : prior;
            const FirAbcClassMember *set = get == member ? prior : member;
            return fir_abc_same_type(&get->type, &set->parameter_types[0]);
        }
    }
    return 1;
}


/* EN: Copy a borrowed instance member into the owned signature table.
 * RU: Скопировать заимствованный член в собственную таблицу сигнатур. */
static int append_member(void *user, const SwlSwcMember *input)
{
    FirAbcClassSource *source = user;
    if (source->count == DVM_BINARY_TRAITS || input->parameters > FIR_AS_ARGUMENTS ||
        input->optional_parameters > input->parameters)
    {
        return 0;
    }
    if (source->count == source->capacity)
    {
        const size_t capacity = source->capacity ? 2U * source->capacity : 4U;
        FirAbcClassMember *members = realloc(source->members, capacity * sizeof(*members));
        if (!members)
        {
            return 0;
        }
        source->members = members;
        source->capacity = capacity;
    }
    FirAbcClassMember *member = &source->members[source->count];
    memset(member, 0, sizeof(*member));
    if (!qualified_name(&input->name, member->name) || !binary_type(&input->type, &member->type))
    {
        return 0;
    }
    if (input->kind == SWL_SWC_GET || input->kind == SWL_SWC_SET)
    {
        member->accessor = input->kind == SWL_SWC_GET ? FIR_ABC_ACCESSOR_GET : FIR_ABC_ACCESSOR_SET;
    }
    member->parameters = input->parameters;
    member->visibility = input->protected_member ? FIR_ABC_PROTECTED : FIR_ABC_VISIBLE;
    member->defaults.count = input->optional_parameters;
    member->constant_member = input->kind == SWL_SWC_CONST;
    member->binary_method = input->kind != SWL_SWC_SLOT && input->kind != SWL_SWC_CONST;
    member->final_member = input->final_member;
    member->binary_variadic = input->variadic;
    for (unsigned i = 0; i < input->parameters; ++i)
    {
        if (!binary_type(&input->formals[i], &member->parameter_types[i]) ||
            member->parameter_types[i].kind == T_VOID)
        {
            return 0;
        }
    }
    if (!member_shape(source, member))
    {
        return 0;
    }
    ++source->count;
    return 1;
}


/* EN/RU: See abc_libraries.h. / См. abc_libraries.h. */
int dvm_abc_binary_base_name(const DvmAbcLibraries *set, const char *name, char *base)
{
    const SwlSwcDefinition *definition = NULL;
    const SwlSwc *library = NULL;
    SwlSwcClass metadata;
    return dvm_abc_find_library(set, name, &definition, &library) == 1 && definition->class_definition &&
        swl_swc_class(library, definition, &metadata, NULL, NULL) && !metadata.interface_type &&
        !metadata.final_class && qualified_name(&metadata.base, base);
}


/* EN: Borrow an existing superclass view, or resolve and publish it once its chain is complete.
 * RU: Заимствовать готовые сведения о предке либо сохранить их после разрешения всей цепочки. */
static const char *resolve_base(DvmAbcLibraries *set, const char *name, const char **chain, unsigned depth,
    DvmAbcAuthoredBase authored, void *user, FirAbcDisplayBase *base, const FirAbcClassSource **parent)
{
    const DvmAbcBinary *existing = cached(set, name);
    if (existing)
    {
        if (existing->contract.source)
        {
            return "AS3 superclass must be a class";
        }
        *base = existing->base;
        *parent = &existing->declaration;
        return NULL;
    }
    if (depth == DVM_ABC_BINARY_LIMIT || set->binary_count == DVM_ABC_BINARY_LIMIT)
    {
        return "cyclic or excessive AS3 SWC superclass chain";
    }
    for (unsigned i = 0; i < depth; ++i)
    {
        if (!strcmp(chain[i], name))
        {
            return "cyclic or excessive AS3 SWC superclass chain";
        }
    }
    chain[depth] = name;
    const SwlSwcDefinition *definition = NULL;
    const SwlSwc *library = NULL;
    const size_t matches = dvm_abc_find_library(set, name, &definition, &library);
    if (!matches)
    {
        return depth ? "missing ancestor of AS3 SWC superclass" : "missing AS3 superclass source";
    }
    if (matches > 1)
    {
        return "duplicate AS3 SWC superclass";
    }
    SwlSwcClass metadata;
    if (!definition->class_definition || !swl_swc_class(library, definition, &metadata, NULL, NULL))
    {
        return "AS3 SWC superclass requires a supported class signature";
    }
    if (metadata.interface_type || metadata.final_class)
    {
        return metadata.final_class ? "cannot extend final AS3 class" : "AS3 superclass must be a class";
    }
    char ancestor[FIR_TEXT];
    if (!qualified_name(&metadata.base, ancestor))
    {
        return "unsupported AS3 SWC superclass ancestry";
    }
    FirAbcDisplayBase root = fir_abc_display_base(ancestor);
    const FirAbcClassSource *linked = NULL;
    if (!root)
    {
        const char *failure = authored(user, ancestor, &root, &linked);
        if (!failure && !linked)
        {
            failure = resolve_base(set, ancestor, chain, depth + 1U, authored, user, &root, &linked);
        }
        if (failure)
        {
            return failure;
        }
    }
    if (set->binary_count == DVM_ABC_BINARY_LIMIT)
    {
        return "cyclic or excessive AS3 SWC superclass chain";
    }
    DvmAbcBinary *node = calloc(1, sizeof(*node));
    if (!node)
    {
        return "cannot allocate AS3 SWC superclass metadata";
    }
    FirAbcClassSource *source = &node->declaration;
    if (!swl_swc_class(library, definition, &metadata, append_member, source))
    {
        fir_abc_class_dispose(source);
        free(node);
        return "unsupported accessible trait on AS3 SWC superclass";
    }
    if (metadata.protected_uri)
    {
        if (metadata.protected_size >= sizeof(node->protected_uri) ||
            memchr(metadata.protected_uri, 0, metadata.protected_size))
        {
            fir_abc_class_dispose(source);
            free(node);
            return "unsupported AS3 SWC protected namespace";
        }
        memcpy(node->protected_uri, metadata.protected_uri, metadata.protected_size);
        source->binary_protected_uri = node->protected_uri;
    }
    strcpy(node->name, name);
    node->base = root;
    node->next = set->binary;
    source->qualified_name = node->name;
    source->parent = linked;
    source->constructor_parameters = metadata.parameters;
    source->constructor_defaults.count = metadata.optional_parameters;
    source->constructor_variadic = metadata.variadic;
    set->binary = node;
    ++set->binary_count;
    *base = root;
    *parent = source;
    return NULL;
}


/* EN: Visit binary interface parents before publishing a complete contract.
 * RU: Обойти базы двоичного интерфейса перед публикацией полного контракта. */
static const char *resolve_contract(DvmAbcLibraries *set, const char *name, const char **chain, unsigned depth,
    const DvmAbcContract **contract)
{
    const DvmAbcBinary *existing = cached(set, name);
    if (existing)
    {
        if (!existing->contract.source)
        {
            return "AS3 interface expected";
        }
        *contract = &existing->contract;
        return NULL;
    }
    if (depth == DVM_ABC_BINARY_LIMIT || set->binary_count == DVM_ABC_BINARY_LIMIT)
    {
        return "excessive AS3 SWC interface graph";
    }
    for (unsigned i = 0; i < depth; ++i)
    {
        if (!strcmp(chain[i], name))
        {
            return "cyclic AS3 SWC interface inheritance";
        }
    }
    chain[depth] = name;
    const SwlSwcDefinition *definition = NULL;
    const SwlSwc *library = NULL;
    const size_t matches = dvm_abc_find_library(set, name, &definition, &library);
    if (matches != 1)
    {
        return matches ? "duplicate AS3 SWC interface" : (depth ?
            "missing ancestor of AS3 SWC interface" : "missing AS3 interface source or SWC definition");
    }
    SwlSwcClass metadata;
    if (!definition->class_definition || !swl_swc_class(library, definition, &metadata, NULL, NULL) ||
        !metadata.interface_type)
    {
        return "AS3 interface expected";
    }
    DvmAbcContract resolved = {0};
    for (unsigned i = 0; i < metadata.interface_count; ++i)
    {
        char ancestor[FIR_TEXT];
        if (!qualified_name(&metadata.interfaces[i], ancestor))
        {
            return "invalid AS3 SWC interface name";
        }
        const char *error = resolve_contract(set, ancestor, chain, depth + 1U, &resolved.parents[i]);
        if (error)
        {
            return error;
        }
    }
    if (set->binary_count == DVM_ABC_BINARY_LIMIT)
    {
        return "excessive AS3 SWC interface graph";
    }
    DvmAbcBinary *node = calloc(1, sizeof(*node));
    if (!node)
    {
        return "cannot allocate AS3 SWC interface metadata";
    }
    if (!swl_swc_class(library, definition, &metadata, append_member, &node->declaration))
    {
        fir_abc_class_dispose(&node->declaration);
        free(node);
        return "unsupported public trait on AS3 SWC interface";
    }
    strcpy(node->name, name);
    node->declaration.qualified_name = node->name;
    resolved.source = &node->declaration;
    resolved.count = metadata.interface_count;
    node->contract = resolved;
    node->next = set->binary;
    set->binary = node;
    ++set->binary_count;
    *contract = &node->contract;
    return NULL;
}


/* EN/RU: See abc_libraries.h. / См. abc_libraries.h. */
const char *dvm_abc_binary_parent(DvmAbcLibraries *set, const char *name, DvmAbcAuthoredBase authored, void *user,
    FirAbcDisplayBase *base, const FirAbcClassSource **parent)
{
    const char *chain[DVM_ABC_BINARY_LIMIT];
    return resolve_base(set, name, chain, 0, authored, user, base, parent);
}


/* EN/RU: See abc_libraries.h. / См. abc_libraries.h. */
const char *dvm_abc_binary_contract(DvmAbcLibraries *set, const char *name, const DvmAbcContract **contract)
{
    const char *chain[DVM_ABC_BINARY_LIMIT];
    return resolve_contract(set, name, chain, 0, contract);
}


/* EN/RU: See abc_libraries.h. / См. abc_libraries.h. */
int dvm_abc_is_binary_contract(const DvmAbcLibraries *set, const char *name)
{
    const DvmAbcBinary *existing = cached(set, name);
    return existing && existing->contract.source;
}


/* EN/RU: See abc_libraries.h. / См. abc_libraries.h. */
void dvm_abc_dispose_binary(DvmAbcLibraries *set)
{
    while (set->binary)
    {
        DvmAbcBinary *node = set->binary;
        set->binary = node->next;
        fir_abc_class_dispose(&node->declaration);
        free(node);
    }
    set->binary_count = 0;
}
