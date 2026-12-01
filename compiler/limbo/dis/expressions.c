/* Copyright (c) 2026 bhgv
 * EN: Lower expression precedence, lexical assignment, tuples and short-circuit branches.
 * RU: Трансляция приоритетов выражений, присваивания, кортежей и коротких ветвей. */
#include "internal.h"


/* EN: Find an exactly spanned primary, stopping at operators and postfix suffixes.
 * RU: Найти первичный узел с тем же диапазоном, без операций и суффиксов. */
static Site plain_primary(Site site)
{
    while (site.node.kind && !is_site(site, "Primary"))
    {
        Site nested = child(site);
        if (!nested.node.kind || next(nested).node.kind || site.node.begin != nested.node.begin ||
            site.node.end != nested.node.end)
        {
            return (Site){0};
        }
        site = nested;
    }
    return site;
}


/* EN: Read the bare local name or nil placeholder at one lvalue position.
 * RU: Взять простое локальное имя либо заполнитель nil с позиции назначения. */
static Token assigned_name(Site site)
{
    Site primary = plain_primary(site);
    Token first = first_token(primary);
    return token_name(first) ? first : (Token){0};
}


/* EN: Distribute a captured tuple to locals named by the left-hand tuple.
 * RU: Разложить сохранённый кортеж по локальным именам слева. */
static Value unpack(Compiler *c, Site left, Site right, Token op)
{
    Value value;
    Site member;
    unsigned index = 0;
    int declaration = token_is(op, ":=");
    Site tuple = child(plain_primary(left));
    if ((!declaration && !token_is(op, "=")) || !is_site(tuple, "Expression"))
    {
        compiler_error(c, left, "expected a tuple assignment");
        return (Value){0};
    }
    value = expression(c, right);
    if (!value.type || value.type->kind != T_TUPLE)
    {
        compiler_error(c, right, "tuple assignment requires a tuple value");
        return (Value){0};
    }
    for (member = child(tuple); member.node.kind && !c->error[0]; member = next(member))
    {
        Token name = assigned_name(member);
        Value item;
        Value destination;
        if (!name.size || index >= value.type->count)
        {
            compiler_error(c, member, "invalid tuple destination or arity");
            return (Value){0};
        }
        item = field(value, index++);
        if (token_is(name, "nil"))
        {
            continue;
        }
        if (declaration)
        {
            destination = declare_local(c, name, member, item.type);
        }
        else
        {
            Local *local = find_local(c, name);
            if (!local || local->value.mode == ABSENT)
            {
                compiler_error(c, member, "unknown tuple destination %.*s", (int)name.size, name.text);
                return (Value){0};
            }
            destination = local->value;
        }
        move(c, member, item, destination);
    }
    if (index != value.type->count)
    {
        compiler_error(c, left, "tuple assignment arity mismatch");
    }
    return value;
}


/* EN: Handle assignment after the left syntax has established a plain local name.
 * RU: Выполнить присваивание, если левая часть задаёт локальное имя. */
static Value assignment(Compiler *c, Site site, Site left, Site right, Token op)
{
    Token name = assigned_name(left);
    Value destination;
    Value value;
    if (token_is(op, ":=") && (c->declaration_site.tree != site.tree ||
        c->declaration_site.node.begin != site.node.begin || c->declaration_site.node.end != site.node.end))
    {
        compiler_error(c, site, "inferred declaration requires a statement or for initializer");
        return (Value){0};
    }
    if (token_is(op, "<-="))
    {
        Value channel = expression(c, left);
        return channel_send(c, site, channel, expression(c, right));
    }
    if (token_is(first_token(left), "("))
    {
        return unpack(c, left, right, op);
    }
    if (!name.size || token_is(name, "nil"))
    {
        compiler_error(c, left, "assignment requires a local name");
        return (Value){0};
    }
    if (token_is(op, ":="))
    {
        value = expression(c, right);
        destination = declare_local(c, name, left, value.type);
    }
    else
    {
        destination = variable(c, name);
        if (!destination.type)
        {
            compiler_error(c, left, "unknown variable %.*s", (int)name.size, name.text);
            return (Value){0};
        }
        if (token_is(op, "="))
        {
            value = expression(c, right);
        }
        else if (op.size > 1 && op.text[op.size - 1] == '=' && !token_is(op, "<-="))
        {
            Value old = temporary(c, destination.type, left);
            move(c, left, destination, old);
            value = expression(c, right);
            value = binary(c, site, (Token){op.text, op.size - 1}, old, value);
        }
        else
        {
            compiler_error(c, site, "unsupported assignment operator");
            return (Value){0};
        }
    }
    move(c, site, value, destination);
    return value;
}


/* EN: Compute the expressions in a grouped value and copy them to its tuple slots.
 * RU: Вычислить члены выражения-кортежа и записать их в слоты кортежа. */
Value tuple_expression(Compiler *c, Site site)
{
    const Type *types[FORMAL_LIMIT];
    Value values[FORMAL_LIMIT];
    Value result;
    Site part;
    unsigned count = 0;
    unsigned index;
    for (part = child(site); part.node.kind && !c->error[0]; part = next(part))
    {
        if (count == FORMAL_LIMIT)
        {
            compiler_error(c, site, "tuple exceeds %u fields", FORMAL_LIMIT);
            return (Value){0};
        }
        values[count] = expression(c, part);
        types[count] = values[count].type;
        count++;
    }
    if (c->error[0])
    {
        return (Value){0};
    }
    if (count == 1)
    {
        return values[0];
    }
    result = temporary(c, tuple_type(c, types, count, site), site);
    if (result.type)
    {
        for (index = 0; index < count; index++)
        {
            move(c, site, values[index], field(result, index));
        }
    }
    return result;
}


/* EN: Fix a chain of unresolved branch PCs, previously linked via destination offsets.
 * RU: Заполнить цепочку переходов, связанную через временные адреса назначения. */
void patch_chain(Compiler *c, int branch, unsigned target)
{
    while (branch >= 0)
    {
        int previous = c->code[branch].dst.offset;
        patch(c, branch, target);
        branch = previous;
    }
}


/* EN: Lower a chain of && or || with evaluation of only the admitted operands.
 * RU: Транслировать цепочку && или || с вычислением только нужных операндов. */
static Value logical(Compiler *c, Site site, int disjunction)
{
    Token match = disjunction ? (Token){"!=", 2} : (Token){"==", 2};
    Site item;
    Value result = temporary(c, primitive(T_INT), site);
    int pending = -1;
    int completed;
    for (item = child(site); item.node.kind && !c->error[0]; item = next(item))
    {
        Value value = expression(c, item);
        int branch = compare(c, item, match, value, integer(c, item, 0));
        patch(c, branch, pending);
        pending = branch;
    }
    move(c, site, integer(c, site, !disjunction), result);
    completed = jump(c, site);
    patch_chain(c, pending, c->code_count);
    move(c, site, integer(c, site, disjunction), result);
    patch(c, completed, c->code_count);
    return result;
}


/* EN: Load the declared typed interface from the evaluated path.
 * RU: Загрузить модуль с объявленным интерфейсом из вычисленного пути. */
static Value load_expression(Compiler *c, Site site)
{
    Cursor input = cursor(site);
    Module *owner;
    Value path;
    Value loaded;
    read_token(&input);
    owner = find_module(c, read_token(&input));
    if (!owner)
    {
        compiler_error(c, site, "load refers to an unknown module");
        return (Value){0};
    }
    path = expression(c, child(site));
    if (path.type != primitive(T_STRING))
    {
        compiler_error(c, site, "load path must be a string");
        return (Value){0};
    }
    if (owner->import_index < 0)
    {
        owner->import_index = (int)c->load_count++;
    }
    loaded = temporary(c, module_type(c, owner, site), site);
    emit(c, site, LOAD, path, operand(IMMEDIATE, owner->import_index), loaded);
    return loaded;
}


/* EN: Lower a unary operation selected by the existing grammar.
 * RU: Транслировать унарную операцию, определённую грамматикой. */
static Value unary(Compiler *c, Site site, Site arg, Token op)
{
    Value value;
    const Type *type;
    if (token_is(op, "tagof"))
    {
        return tag_expression(c, arg);
    }
    value = expression(c, arg);
    if (!value.type)
    {
        return value;
    }
    if (token_is(op, "ref"))
    {
        return record_reference(c, site, value);
    }
    if (token_is(op, "<-"))
    {
        return channel_recv(c, site, value);
    }
    if (token_is(op, "len"))
    {
        return length_of(c, site, value);
    }
    if (token_is(op, "!"))
    {
        return binary(c, site, (Token){"==", 2}, value, integer(c, site, 0));
    }
    if (token_is(op, "-") || token_is(op, "+") || token_is(op, "~"))
    {
        if (value.type->kind != T_INT && value.type->kind != T_BIG && value.type->kind != T_REAL)
        {
            compiler_error(c, site, "unsupported unary operand type");
            return (Value){0};
        }
        if (token_is(op, "+"))
        {
            return value;
        }
        if (token_is(op, "~"))
        {
            Value mask = convert(c, site, value.type, integer(c, site, -1));
            return binary(c, site, (Token){"^", 1}, mask, value);
        }
        type = value.type;
        if (type->kind == T_REAL)
        {
            Value result = temporary(c, type, site);
            emit(c, site, NEGF, value, operand(ABSENT, 0), result);
            return result;
        }
        return binary(c, site, op, convert(c, site, type, integer(c, site, 0)), value);
    }
    type = scalar_type(op);
    if (type)
    {
        return convert(c, site, type, value);
    }
    compiler_error(c, site, "unsupported unary operator %.*s", (int)op.size, op.text);
    return (Value){0};
}


/* EN: Lower one grammar-selected expression, returning a typed, stable value.
 * RU: Транслировать выражение в устойчивое типизированное значение. */
Value expression(Compiler *c, Site site)
{
    Site left = child(site);
    Site right = next(left);
    Token head = first_token(site);
    Value value;
    if (c->error[0])
    {
        return (Value){0};
    }
    if (is_site(site, "Expression"))
    {
        return tuple_expression(c, site);
    }
    if (is_site(site, "Postfix"))
    {
        return postfix(c, site, 0);
    }
    if (is_site(site, "ArrayCreation"))
    {
        return array_create(c, site);
    }
    if (is_site(site, "LoadExpression") && token_is(head, "load"))
    {
        return load_expression(c, site);
    }
    if (is_site(site, "Unary") && token_is(head, "chan"))
    {
        return channel_create(c, site);
    }
    if (is_site(site, "Unary") && !is_site(left, "Power") && !is_site(left, "ArrayCreation"))
    {
        return unary(c, site, left, head);
    }
    if (is_site(site, "Assignment") && right.node.kind)
    {
        Cursor gap = between(left, right);
        return assignment(c, site, left, right, read_token(&gap));
    }
    if (right.node.kind && (is_site(site, "LogicalOr") || is_site(site, "LogicalAnd")))
    {
        return logical(c, site, is_site(site, "LogicalOr"));
    }
    if (!left.node.kind)
    {
        compiler_error(c, site, "unsupported expression production %s", site.node.kind ? site.node.kind : "(empty)");
        return (Value){0};
    }
    if (is_site(site, "Export") && head.text != first_token(left).text)
    {
        compiler_error(c, site, "type export is unsupported in this expression");
        return (Value){0};
    }
    value = expression(c, left);
    for (; right.node.kind && !c->error[0]; left = right, right = next(right))
    {
        Cursor gap = between(left, right);
        Token op = read_token(&gap);
        Value rhs = expression(c, right);
        value = binary(c, site, op, value, rhs);
    }
    return value;
}



/* EN: Lower a direct spawn call and retire the parent's borrowed argument temporaries.
 * RU: Сгенерировать прямой spawn и очистить временные слоты аргументов родителя. */
void spawn_statement(Compiler *c, Site site)
{
    unsigned extent = c->current->extent;
    while (site.node.kind && !is_site(site, "Postfix"))
    {
        Site nested = child(site);
        if (!nested.node.kind || next(nested).node.kind || site.node.begin != nested.node.begin ||
            site.node.end != nested.node.end)
        {
            break;
        }
        site = nested;
    }
    if (!is_site(site, "Postfix"))
    {
        compiler_error(c, site, "spawn requires a direct function call");
        return;
    }
    postfix(c, site, 1);
    release_temporaries(c, site, extent);
}
