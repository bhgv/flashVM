/* Copyright (c) 2026 bhgv
 * EN: Compute concrete pick layouts and resolve their runtime tags.
 * RU: Построение раскладки вариантов pick и разрешение их тегов. */
#include "internal.h"


/* EN: Return the declared numeric tag, or -1 if the spelling is absent.
 * RU: Вернуть номер объявленного тега или -1, если имя отсутствует. */
int pick_index(const Type *base, Token tag)
{
    unsigned index;
    for (index = 0; index < base->tag_count; index++)
    {
        if (token_equal(base->tags[index].name, tag))
        {
            return (int)index;
        }
    }
    return -1;
}


/* EN: Lay out one alternative after the hidden tag and common fields.
 * RU: Разместить поля варианта после скрытого тега и общих полей. */
static Type *alternative(Compiler *c, Type *base, Site tags)
{
    Type *type = new_type(c, tags, T_VARIANT);
    unsigned index;
    if (!type)
    {
        return NULL;
    }
    type->parent = base;
    type->name = first_token(tags);
    type->module = base->module;
    type->align = base->align;
    type->size = base->size;
    type->count = base->count;
    for (index = 0; index < base->count; index++)
    {
        type->fields[index] = base->fields[index];
        type->offsets[index] = base->offsets[index];
        type->field_names[index] = base->field_names[index];
    }
    return type;
}


/* EN: Reuse an existing alternative with the same base and ordered field types.
 * RU: Переиспользовать вариант с тем же родителем и теми же полями по порядку. */
static const Type *shared_alternative(Compiler *c, Type *base, Type *type)
{
    unsigned tag;
    for (tag = 0; tag < base->tag_count; tag++)
    {
        const Type *prior = base->tags[tag].layout;
        unsigned field;
        if (prior->count != type->count)
        {
            continue;
        }
        for (field = base->count; field < type->count; field++)
        {
            if (prior->fields[field] != type->fields[field] ||
                !token_equal(prior->field_names[field], type->field_names[field]))
            {
                break;
            }
        }
        if (field == type->count)
        {
            /* The provisional type may precede types resolved in its fields. */
            if (&c->types[c->type_count - 1] == type)
            {
                *type = (Type){0};
                c->type_count--;
            }
            return prior;
        }
    }
    return type;
}


/* EN: Resolve one grammar pick member. Tag aliases share one concrete layout.
 * RU: Разрешить секцию pick из дерева. Теги одной ветви разделяют раскладку. */
int layout_pick(Compiler *c, Type *base, Site pick)
{
    Site group = child(pick);
    while (is_site(group, "Tags") && !c->error[0])
    {
        Site item = next(group);
        Cursor tokens = cursor(group);
        Token name;
        Type *layout = alternative(c, base, group);
        const Type *shared;
        if (!layout)
        {
            return 0;
        }
        while (is_site(item, "Names"))
        {
            Site decl = next(item);
            if (!adt_fields(c, layout, decl, item))
            {
                return 0;
            }
            item = next(decl);
        }
        layout->size = align_to(layout->size, layout->align);
        layout->complete = 1;
        shared = shared_alternative(c, base, layout);
        do
        {
            name = read_token(&tokens);
            if (!token_name(name) || base->tag_count == RECORD_LIMIT || pick_index(base, name) >= 0)
            {
                compiler_error(c, group, "invalid, duplicate or excessive pick tags");
                return 0;
            }
            base->tags[base->tag_count++] = (PickTag){name, group, shared};
        } while (token_is(read_token(&tokens), "or"));
        group = item;
    }
    if (group.node.kind || !base->tag_count)
    {
        compiler_error(c, pick, "invalid pick declaration");
        return 0;
    }
    return !c->error[0];
}


/* EN: Read a runtime tag while leaving the reference rooted in its existing slot.
 * RU: Прочитать тег, сохраняя исходную ссылку в защищённом слоте. */
Value pick_tag_value(Compiler *c, Site site, Value value)
{
    const Type *word = primitive(T_INT);
    Value out;
    if (!value.type || !((value.type->kind == T_REF &&
        (value.type->element->tag_count || value.type->element->parent)) ||
        value.type->kind == T_VARIANT))
    {
        compiler_error(c, site, "tagof requires a pick value or reference");
        return (Value){0};
    }
    if (value.type->kind == T_REF)
    {
        value = indirect(value, 0, word);
    }
    else
    {
        value.type = word;
    }
    out = temporary(c, word, site);
    move(c, site, value, out);
    return out;
}
