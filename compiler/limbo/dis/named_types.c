/* Copyright (c) 2026 bhgv
 * EN: Resolve named module types and finite ADT layouts from their declarations.
 * RU: Разрешение имён модулей и конечных раскладок ADT по их объявлениям. */
#include "internal.h"


/* EN: Add the data fields from one ADT member, expanding grouped names.
 * RU: Добавить поля одного члена ADT, разворачивая группу имён. */
static int adt_fields(Compiler *c, Type *type, Site member)
{
    Site decl = find_child(member, "DeclType");
    Site names = find_child(member, "Names");
    Site child_type = find_child(decl, "Type");
    Site item;
    const Type *field_type;
    if (!names.node.kind || !child_type.node.kind || first_token(decl).text != first_token(child_type).text ||
        token_is(first_token(child_type), "fn") || next(child_type).node.kind)
    {
        compiler_error(c, member, "expected ordinary, nonrecursive ADT fields");
        return 0;
    }
    field_type = read_type(c, type->module, child_type);
    for (item = child(names); item.node.kind && !c->error[0]; item = next(item))
    {
        Token name = first_token(item);
        unsigned index;
        for (index = 0; index < type->count; index++)
        {
            if (token_equal(type->field_names[index], name))
            {
                compiler_error(c, item, "duplicate ADT field");
                return 0;
            }
        }
        if (!add_field(c, type, field_type, name, item))
        {
            return 0;
        }
    }
    return !c->error[0];
}


/* EN: Resolve an ADT by name in owner, refusing cycles and unsupported declarations.
 * RU: Разрешить имя ADT в модуле owner, проверяя циклы и формы объявления. */
static const Type *record(Compiler *c, Module *owner, Token name, Site site)
{
    unsigned index;
    unsigned ordinal;
    Site member = find_member(owner, name, &ordinal);
    Site field_site;
    Type *type;
    if (!token_is(first_token(member), "adt") || first_token(find_child(member, "PolyParameters")).size ||
        first_token(find_child(member, "ForPoly")).size)
    {
        compiler_error(c, site, "%.*s is not a supported ADT type", (int)name.size, name.text);
        return NULL;
    }
    for (index = 0; index < c->type_count; index++)
    {
        type = &c->types[index];
        if (type->kind == T_ADT && type->module == owner && token_equal(type->name, name))
        {
            if (!type->complete)
            {
                compiler_error(c, site, "recursive ADT layout is unsupported");
                return NULL;
            }
            return type;
        }
    }
    type = new_type(c, site, T_ADT);
    if (!type)
    {
        return NULL;
    }
    type->name = name;
    type->module = owner;
    type->align = 1;
    for (field_site = child(member); field_site.node.kind; field_site = next(field_site))
    {
        if (is_site(field_site, "AdtMember") && !adt_fields(c, type, field_site))
        {
            return NULL;
        }
    }
    if (!type->count)
    {
        compiler_error(c, site, "empty ADT layout is unsupported");
        return NULL;
    }
    type->size = align_to(type->size, type->align);
    type->complete = 1;
    return type;
}


/* EN: Resolve an unqualified module/ADT or a Module->ADT name in the current interface.
 * RU: Разрешить имя модуля, локального ADT либо квалифицированное имя Module->ADT. */
const Type *named_type(Compiler *c, Module *owner, Site site)
{
    Cursor input = cursor(site);
    Token name = read_token(&input);
    Token separator = read_token(&input);
    Module *module = find_module(c, name);
    if (!separator.size && module)
    {
        return module_type(c, module, site);
    }
    if (token_is(separator, "->") && module)
    {
        owner = module;
        name = read_token(&input);
        separator = read_token(&input);
    }
    if (separator.size || !owner)
    {
        compiler_error(c, site, "unsupported named type");
        return NULL;
    }
    return record(c, owner, name, site);
}


/* EN: Select a typed ADT field from a captured value or reference.
 * RU: Выбрать типизированное поле из сохранённого значения ADT или ссылки. */
Value record_field(Compiler *c, Site site, Value record_value, Token name)
{
    unsigned index;
    if (record_value.type && record_value.type->kind == T_REF)
    {
        record_value = indirect(record_value, 0, record_value.type->element);
    }
    if (record_value.type && record_value.type->kind == T_ADT)
    {
        for (index = 0; index < record_value.type->count; index++)
        {
            if (token_equal(record_value.type->field_names[index], name))
            {
                Value source = field(record_value, index);
                Value result = temporary(c, source.type, site);
                move(c, site, source, result);
                return result;
            }
        }
    }
    compiler_error(c, site, "unknown ADT field %.*s", (int)name.size, name.text);
    return (Value){0};
}
