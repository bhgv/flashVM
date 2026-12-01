/* Copyright (c) 2026 bhgv
 * EN: Lower calls, qualified constants, subscripts and increments from Coco/R spans.
 * RU: Трансляция вызовов, констант модулей, индексов и инкрементов из дерева Coco/R. */
#include "internal.h"


/* EN: Lower a string or array index or slice with default left/right bounds.
 * RU: Транслировать индекс или срез строки/массива с границами по умолчанию. */
static Value subscript(Compiler *c, Site site, Value receiver, Place *place)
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
    if (receiver.type->kind == T_ARRAY || !place)
    {
        receiver = snapshot(c, site, receiver);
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
        Value end;
        if (place)
        {
            if (receiver.type->kind != T_ARRAY || right.node.kind)
            {
                compiler_error(c, site, "slice assignment requires an array and an open upper bound");
                return (Value){0};
            }
            place->index = index;
            place->slice = 1;
            return receiver;
        }
        end = right.node.kind ? expression(c, right) : length_of(c, site, receiver);
        if (end.type != primitive(T_INT))
        {
            compiler_error(c, site, "slice end must have type int");
            return (Value){0};
        }
        emit(c, site, receiver.type->kind == T_ARRAY ? SLICEA : SLICEC,
            index, middle_value(c, site, end), receiver);
        return receiver;
    }
    if (!token_is(separator, "]"))
    {
        compiler_error(c, site, "unsupported subscript");
        return (Value){0};
    }
    if (receiver.type->kind == T_ARRAY)
    {
        return array_index(c, site, receiver, index);
    }
    if (place)
    {
        place->index = index;
        return receiver;
    }
    slot = temporary(c, primitive(T_INT), site);
    emit(c, site, INDC, receiver, middle_value(c, site, index), slot);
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
static Value lower_postfix(Compiler *c, Site site, int spawn, int tag_only, Place *place)
{
    Site primary = child(site);
    Site suffix = next(primary);
    Cursor input = cursor(site);
    Token head = first_token(primary);
    Token op;
    Value value = {0};
    int borrowed = 0;
    Function *fn = NULL;
    Module *owner = NULL;
    Import *import = NULL;
    const Type *record = NULL;
    int tag = -1;
    input.at = primary.node.end;
    if (child(primary).node.kind)
    {
        value = expression(c, child(primary));
    }
    else if (token_name(head) && !token_is(head, "nil"))
    {
        value = variable(c, head);
        if (value.type)
        {
            borrowed = 1;
        }
        else
        {
            record = local_type(c, head);
            fn = record ? NULL : find_function(c, head);
            owner = record ? NULL : find_module(c, head);
            if (!fn && !owner && !record)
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
    if (place && !borrowed)
    {
        compiler_error(c, site, "assignment requires addressable storage");
        return (Value){0};
    }
    for (op = read_token(&input); op.size && !c->error[0]; op = read_token(&input))
    {
        if (place && (place->index.type || (!token_is(op, ".") && !token_is(op, "["))))
        {
            compiler_error(c, site, "invalid assignment destination");
            break;
        }
        if (token_is(op, "[") && is_site(suffix, "Subscript") && value.type && !import)
        {
            value = subscript(c, suffix, value, place);
            input.at = suffix.node.end;
            suffix = next(suffix);
            borrowed = value.mode == INDIRECT_FP || value.mode == INDIRECT_MP;
        }
        else if (token_is(op, ".") && record && tag < 0)
        {
            tag = pick_index(record, read_token(&input));
            if (tag < 0)
            {
                compiler_error(c, site, "unknown pick variant");
                return (Value){0};
            }
            record = record->tags[tag].layout;
        }
        else if (token_is(op, ".") && value.type && !import)
        {
            if (place && value.type->kind == T_REF && (value.mode == FP || value.mode == MP))
            {
                value = snapshot(c, site, value);
            }
            value = record_field(c, site, value, read_token(&input));
            borrowed = 1;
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
                Module *module = value.type->module;
                unsigned ordinal;
                if (token_is(first_token(find_member(module, name, &ordinal)), "con"))
                {
                    value = constant(c, site, module, name);
                }
                else
                {
                    import = import_function(c, module, name, site);
                }
            }
            else
            {
                compiler_error(c, site, "module member selection requires a module");
            }
            if (borrowed && import)
            {
                value = snapshot(c, site, value);
            }
            borrowed = 0;
        }
        else if (token_is(op, "(") && record && !spawn)
        {
            Site args = call_arguments(c, site, &input, &suffix);
            value = record_literal(c, site, record, args, tag);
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
            borrowed = 0;
        }
        else if ((token_is(op, "++") || token_is(op, "--")) && borrowed)
        {
            Token operation = token_is(op, "++") ? (Token){"+", 1} : (Token){"-", 1};
            Value destination = value;
            Value one = convert(c, site, destination.type, integer(c, site, 1));
            value = snapshot(c, site, value);
            move(c, site, binary(c, site, operation, value, one), destination);
            borrowed = 0;
        }
        else
        {
            compiler_error(c, site, "unsupported postfix operation %.*s", (int)op.size, op.text);
        }
    }
    if (tag_only && record && tag >= 0 && !c->error[0])
    {
        return integer(c, site, tag);
    }
    if (spawn || !value.type || fn || owner || import || record)
    {
        compiler_error(c, site, "expected a value or a complete function call");
        return (Value){0};
    }
    if (place)
    {
        place->slot = value;
        return value;
    }
    if (tag_only)
    {
        return pick_tag_value(c, site, value);
    }
    return borrowed ? snapshot(c, site, value) : value;
}


/* EN: Lower an ordinary postfix expression or its direct spawn call.
 * RU: Транслировать постфиксное выражение или его прямой вызов spawn. */
Value postfix(Compiler *c, Site site, int spawn)
{
    return lower_postfix(c, site, spawn, 0, NULL);
}


/* EN: Resolve a destination once, keeping referenced containers alive through the write.
 * RU: Вычислить адрес один раз и удержать ссылки на контейнеры до записи. */
Place assignment_place(Compiler *c, Site site)
{
    Place result = {0};
    Site postfix_site = same_span(site, "Postfix");
    if (is_site(postfix_site, "Postfix"))
    {
        lower_postfix(c, postfix_site, 0, 0, &result);
    }
    else
    {
        compiler_error(c, site, "invalid assignment destination");
    }
    return result;
}


/* EN: Read a compound assignment's left operand before evaluating the right operand.
 * RU: Прочитать левый операнд составного присваивания до вычисления правого. */
Value place_read(Compiler *c, Site site, Place place)
{
    if (place.slice)
    {
        compiler_error(c, site, "compound assignment to an array slice is unsupported");
        return (Value){0};
    }
    if (place.index.type)
    {
        Value result = temporary(c, primitive(T_INT), site);
        emit(c, site, INDC, place.slot, middle_value(c, site, place.index), result);
        return result;
    }
    return snapshot(c, site, place.slot);
}


/* EN: Store a value or update the rune in the addressed string slot.
 * RU: Записать значение либо обновить руну в адресованной строковой ячейке. */
void place_write(Compiler *c, Site site, Place place, Value value)
{
    if (place.slice)
    {
        if (value.type != place.slot.type && value.type != primitive(T_NIL))
        {
            compiler_error(c, site, "slice assignment requires compatible array types");
        }
        emit(c, site, SLICELA, value, middle_value(c, site, place.index), place.slot);
        return;
    }
    if (place.index.type)
    {
        if (value.type != primitive(T_INT))
        {
            compiler_error(c, site, "string rune requires an int");
        }
        emit(c, site, INSC, value, middle_value(c, site, place.index), place.slot);
        return;
    }
    move(c, site, value, place.slot);
}


/* EN: Resolve tagof of a selected type or evaluate and read one runtime tag.
 * RU: Разрешить tagof для типа или вычислить выражение и прочитать его тег. */
Value tag_expression(Compiler *c, Site site)
{
    Site inner = site;
    while (inner.node.kind && !is_site(inner, "Postfix"))
    {
        Site nested = child(inner);
        if (!nested.node.kind || next(nested).node.kind || inner.node.begin != nested.node.begin ||
            inner.node.end != nested.node.end)
        {
            break;
        }
        inner = nested;
    }
    if (is_site(inner, "Postfix"))
    {
        return lower_postfix(c, inner, 0, 1, NULL);
    }
    return pick_tag_value(c, site, expression(c, site));
}
