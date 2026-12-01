/* Copyright (c) 2026 bhgv
 * EN: Lower calls, qualified constants, subscripts and increments from Coco/R spans.
 * RU: Трансляция вызовов, констант модулей, индексов и инкрементов из дерева Coco/R. */
#include "internal.h"


/* EN: Lower a string or array index or slice with default left/right bounds.
 * RU: Транслировать индекс или срез строки/массива с границами по умолчанию. */
static Value subscript(Compiler *c, Site site, Value receiver)
{
    Cursor input = cursor(site);
    Site left = child(site);
    Site right = next(left);
    Token separator;
    Value index;
    Value slot;
    if (!receiver.type || (receiver.type->kind != T_ARRAY && receiver.type->kind != T_STRING))
    {
        compiler_error(c, site, "subscripting requires an array or string");
        return (Value){0};
    }
    read_token(&input); /* '[' is checked by the grammar. */
    separator = read_token(&input);
    if (token_is(separator, ":"))
    {
        index = integer(c, site, 0);
        right = left;
    }
    else
    {
        index = expression(c, left);
        input.at = left.node.end;
        separator = read_token(&input);
    }
    if (index.type != primitive(T_INT))
    {
        compiler_error(c, site, "subscript must have type int");
        return (Value){0};
    }
    if (token_is(separator, ":"))
    {
        Value end = right.node.kind ? expression(c, right) : length_of(c, site, receiver);
        if (end.type != primitive(T_INT))
        {
            compiler_error(c, site, "slice end must have type int");
            return (Value){0};
        }
        slot = temporary(c, receiver.type, site);
        move(c, site, receiver, slot);
        emit(c, site, receiver.type->kind == T_ARRAY ? SLICEA : SLICEC,
            index, middle_value(c, site, end), slot);
        return slot;
    }
    if (!token_is(separator, "]"))
    {
        compiler_error(c, site, "unsupported subscript");
        return (Value){0};
    }
    if (receiver.type->kind == T_STRING)
    {
        slot = temporary(c, primitive(T_INT), site);
        emit(c, site, INDC, receiver, middle_value(c, site, index), slot);
    }
    else
    {
        Value address = array_index(c, site, receiver, index);
        slot = temporary(c, address.type, site);
        move(c, site, address, slot);
    }
    return slot;
}


/* EN: Recognize the optional argument node immediately after an opening parenthesis.
 * RU: Найти необязательный узел аргументов сразу после открывающей скобки. */
static Site call_arguments(Compiler *c, Site site, Cursor *input, Site *suffix)
{
    Site args = {0};
    Cursor look = *input;
    Token head = read_token(&look);
    if (is_site(*suffix, "Expression") && head.text == first_token(*suffix).text)
    {
        args = *suffix;
        *suffix = next(*suffix);
        input->at = args.node.end;
    }
    if (!token_is(read_token(input), ")"))
    {
        compiler_error(c, site, "invalid function argument span");
    }
    return args;
}


/* EN: Decode the head of a postfix chain and apply grammar-checked suffixes in order.
 * RU: Разрешить основание и обработать проверенные грамматикой суффиксы по порядку. */
Value postfix(Compiler *c, Site site, int spawn)
{
    Site primary = child(site);
    Site suffix = next(primary);
    Cursor input = cursor(site);
    Token head = first_token(primary);
    Token op;
    Value value = {0};
    Value local_slot = {0};
    Function *fn = NULL;
    Module *owner = NULL;
    Import *import = NULL;
    const Type *record = NULL;
    input.at = primary.node.end;
    if (child(primary).node.kind)
    {
        value = expression(c, child(primary));
    }
    else if (token_name(head) && !token_is(head, "nil"))
    {
        local_slot = variable(c, head);
        if (local_slot.type)
        {
            value = temporary(c, local_slot.type, site);
            move(c, site, local_slot, value);
        }
        else
        {
            fn = find_function(c, head);
            owner = find_module(c, head);
            if (!fn && !owner)
            {
                unsigned ordinal;
                Site member = own_member(c, head, &ordinal);
                if (token_is(first_token(member), "adt"))
                {
                    record = record_type(c, c->implemented, head, site);
                }
                else if (token_is(first_token(member), "con"))
                {
                    value = constant(c, site, c->implemented, head);
                }
                else
                {
                    compiler_error(c, primary, "unknown identifier %.*s", (int)head.size, head.text);
                    return value;
                }
            }
        }
    }
    else
    {
        value = literal(c, primary, head);
    }
    for (op = read_token(&input); op.size && !c->error[0]; op = read_token(&input))
    {
        if (token_is(op, "[") && is_site(suffix, "Subscript") && value.type && !import)
        {
            value = subscript(c, suffix, value);
            input.at = suffix.node.end;
            suffix = next(suffix);
            local_slot.type = NULL;
        }
        else if (token_is(op, ".") && value.type && !import)
        {
            value = record_field(c, site, value, read_token(&input));
            local_slot.type = NULL;
        }
        else if (token_is(op, "->") && !import)
        {
            Token name = read_token(&input);
            if (owner)
            {
                unsigned ordinal;
                Site member = find_member(owner, name, &ordinal);
                if (token_is(first_token(member), "adt"))
                {
                    record = record_type(c, owner, name, site);
                }
                else
                {
                    value = constant(c, site, owner, name);
                }
                owner = NULL;
                fn = NULL;
            }
            else if (value.type && value.type->kind == T_MODULE)
            {
                import = import_function(c, value.type->module, name, site);
            }
            else
            {
                compiler_error(c, site, "module member selection requires a module");
            }
            local_slot.type = NULL;
        }
        else if (token_is(op, "(") && record && !spawn)
        {
            Site args = call_arguments(c, site, &input, &suffix);
            value = record_literal(c, site, record, args);
            record = NULL;
        }
        else if (token_is(op, "(") && (fn || import))
        {
            Site args = call_arguments(c, site, &input, &suffix);
            if (spawn && read_token(&input).size)
            {
                compiler_error(c, site, "spawn requires a single direct call");
                return (Value){0};
            }
            value = call(c, site, fn, value, import, args, spawn);
            if (spawn)
            {
                return value;
            }
            fn = NULL;
            owner = NULL;
            import = NULL;
            local_slot.type = NULL;
        }
        else if ((token_is(op, "++") || token_is(op, "--")) && local_slot.type)
        {
            Token operation = token_is(op, "++") ? (Token){"+", 1} : (Token){"-", 1};
            Value one = convert(c, site, local_slot.type, integer(c, site, 1));
            Value updated = binary(c, site, operation, value, one);
            move(c, site, updated, local_slot);
            local_slot.type = NULL;
        }
        else
        {
            compiler_error(c, site, "unsupported postfix operation %.*s", (int)op.size, op.text);
        }
    }
    if (spawn || !value.type || fn || owner || import || record)
    {
        compiler_error(c, site, "expected a value or a complete function call");
        return (Value){0};
    }
    return value;
}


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
        if (!value.node.kind || next(value).node.kind || token_is(first_token(item), "*") ||
            count == FORMAL_LIMIT)
        {
            compiler_error(c, item, "array initializer requires up to %u consecutive elements", FORMAL_LIMIT);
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
        address = array_index(c, site, result, integer(c, site, index));
        move(c, site, value, address);
    }
    return result;
}
