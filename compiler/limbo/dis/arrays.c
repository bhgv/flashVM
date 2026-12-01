/* Copyright (c) 2026 bhgv
 * EN: Lower native counted arrays, conversions and initializers.
 * RU: Трансляция нативных массивов, преобразований и начальных значений. */
#include "internal.h"


/* EN: Allocate or look up a descriptor for elements of a previously interned array type.
 * RU: Получить или выделить дескриптор элемента ранее созданного типа массива. */
static unsigned element_descriptor(Compiler *c, const Type *array)
{
    Type *owned = &c->types[array - c->types];
    if (!owned->descriptor)
    {
        Descriptor desc = {0};
        desc.size = array->element->size;
        map_type(desc.roots, array->element, 0);
        owned->descriptor = add_descriptor(c, (Site){0}, &desc);
    }
    return owned->descriptor;
}


/* EN: Fill the whole new array from one evaluated wildcard initializer.
 * RU: Заполнить весь новый массив одним вычисленным значением для *. */
static void fill_array(Compiler *c, Site site, Value array, Value value)
{
    const Value no = operand(ABSENT, 0);
    Value index;
    Value size;
    unsigned start;
    int done;
    if (value.mode == IMMEDIATE && value.offset == 0)
    {
        return; /* NEWAZ already stores zero in every scalar element. */
    }
    index = temporary(c, primitive(T_INT), site);
    size = length_of(c, site, array);
    move(c, site, integer(c, site, 0), index);
    start = c->code_count;
    done = compare(c, site, (Token){">=", 2}, index, size);
    move(c, site, value, array_index(c, site, array, index));
    emit(c, site, ADDW, integer(c, site, 1), no, index);
    patch(c, jump(c, site), (int)start);
    patch(c, done, (int)c->code_count);
}


/* EN: Build a counted array, storing initializers in their evaluation order.
 * RU: Создать массив, записывая начальные элементы по порядку вычисления. */
Value array_create(Compiler *c, Site site)
{
    Site items = find_child(site, "InitializerList");
    Site extent = find_child(site, "Expression");
    Site item;
    Value size;
    Value result = {0};
    Cursor input = cursor(site);
    const Value no = operand(ABSENT, 0);
    unsigned count = 0;
    int wildcard = token_is(first_token(child(items)), "*");
    unsigned index;
    int allocation;
    read_token(&input); /* array */
    if (token_is(read_token(&input), "of"))
    {
        const Type *element = scalar_type(read_token(&input));
        const Type *type = container_type(c, T_ARRAY, element, site);
        return convert(c, site, type, expression(c, find_child(site, "Unary")));
    }
    for (item = child(items); item.node.kind; item = next(item))
    {
        Site value = child(item);
        if (!value.node.kind || next(value).node.kind ||
            (wildcard ? (!extent.node.kind || next(item).node.kind) :
                (token_is(first_token(item), "*") || count == FORMAL_LIMIT)))
        {
            compiler_error(c, item, "expected a sized wildcard fill or up to %u consecutive elements", FORMAL_LIMIT);
            return result;
        }
        count++;
    }
    size = extent.node.kind ? expression(c, extent) : integer(c, site, count);
    if (size.type != primitive(T_INT))
    {
        compiler_error(c, site, "array size must be int");
        return result;
    }
    if (!items.node.kind)
    {
        const Type *type = container_type(c, T_ARRAY, read_type(c, c->implemented, find_child(site, "Type")), site);
        if (type)
        {
            result = temporary(c, type, site);
            emit(c, site, NEWAZ, size, operand(IMMEDIATE, (int)element_descriptor(c, type)), result);
        }
        return result;
    }

    /* Reserve allocation before executing any initializer. Its element type
     * is known when the first initializer has been lowered. */
    allocation = emit(c, site, NEWAZ, size, no, no);
    for (index = 0, item = child(items); item.node.kind && !c->error[0]; index++, item = next(item))
    {
        Value value = expression(c, child(item));
        Value address;
        if (!index)
        {
            const Type *type = container_type(c, T_ARRAY, value.type, site);
            if (!type || allocation < 0)
            {
                return result;
            }
            result = temporary(c, type, site);
            c->code[allocation].mid = operand(IMMEDIATE, (int)element_descriptor(c, type));
            c->code[allocation].dst = result;
        }
        if (wildcard)
        {
            fill_array(c, item, result, value);
            break;
        }
        address = array_index(c, site, result, integer(c, site, index));
        move(c, site, value, address);
    }
    return result;
}
