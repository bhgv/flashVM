/* Copyright (c) 2026 bhgv
 * EN: Bind lexical locals and lower function bodies, scopes and control flow.
 * RU: Связывание локальных имён и трансляция тел функций, блоков и переходов. */
#include "internal.h"

static int statement(Compiler *c, Site site);


/* EN: Return the innermost active declaration of name, or NULL.
 * RU: Найти самое внутреннее активное объявление name либо вернуть NULL. */
Local *find_local(Compiler *c, Token name)
{
    Function *fn = c->current;
    unsigned index;
    for (index = fn ? fn->local_count : 0; index; index--)
    {
        Local *local = &fn->locals[index - 1];
        if (local->visible && token_equal(local->name, name))
        {
            return local;
        }
    }
    return NULL;
}


/* EN: Bind name to an allocated typed slot for this scope, rejecting duplicates.
 * RU: Связать имя с выделенным слотом данного блока, проверив дубликаты. */
static void bind(Compiler *c, Token name, Site site, Value value)
{
    Function *fn = c->current;
    Local *old = find_local(c, name);
    if (!token_name(name) || (old && old->scope == c->scope) || fn->local_count == LOCAL_LIMIT)
    {
        compiler_error(c, site, "duplicate, invalid or excessive local declaration: %.*s",
            (int)name.size, name.text);
        return;
    }
    fn->locals[fn->local_count++] = (Local){name, site, value, c->scope, 1};
    if (value.mode != ABSENT)
    {
        name_frame_slot(c, value);
    }
}


/* EN: Resolve a scoped imported type name without reading a runtime slot.
 * RU: Разрешить импортированное имя типа без чтения ячейки времени выполнения. */
const Type *local_type(Compiler *c, Token name)
{
    Local *local = find_local(c, name);
    return local && local->value.mode == ABSENT ? local->value.type : NULL;
}


/* EN: Reserve and bind one inferred local slot.
 * RU: Выделить локальный слот и связать его с именем по вычисленному типу. */
Value declare_local(Compiler *c, Token name, Site site, const Type *type)
{
    Value value;
    if (!type || type->kind == T_VOID || type->kind == T_NIL)
    {
        compiler_error(c, site, "local declaration needs a definite value type");
        return (Value){0};
    }
    value = temporary(c, type, site);
    if (value.type)
    {
        bind(c, name, site, value);
    }
    return value;
}


/* EN: Start a lexical block and return its enclosing block ID.
 * RU: Войти в лексический блок и вернуть идентификатор внешнего блока. */
unsigned enter_scope(Compiler *c)
{
    unsigned enclosing = c->scope;
    c->scope = c->next_scope++;
    return enclosing;
}


/* EN: Retire visible names declared in this scope and restore its enclosing ID.
 * RU: Закрыть видимость имён данного блока и восстановить внешний блок. */
void leave_scope(Compiler *c, Site site, unsigned enclosing, int ends)
{
    unsigned i;
    for (i = c->current->local_count; i; i--)
    {
        Local *local = &c->current->locals[i - 1];
        if (local->scope == c->scope)
        {
            if (local->value.mode != ABSENT)
            {
                if (!ends)
                {
                    release_value(c, site, local->value);
                }
                retire_frame_slot(c, local->value);
            }
            local->visible = 0;
        }
    }
    c->scope = enclosing;
}


/* EN: Translate a statement list in the current lexical scope.
 * Returns whether control cannot fall through its end.
 * RU: Транслировать список операторов. Результат сообщает, возможен ли выход через конец. */
int lower_block(Compiler *c, Site site)
{
    Site item;
    int ends = 0;
    for (item = child(site); item.node.kind && !c->error[0]; item = next(item))
    {
        ends |= statement(c, item);
    }
    return ends;
}


/* EN: Lower one branch or loop body with its own local scope.
 * RU: Транслировать ветвь или тело цикла в отдельной области видимости. */
static int scoped_statement(Compiler *c, Site site)
{
    unsigned enclosing = enter_scope(c);
    int ends = statement(c, site);
    leave_scope(c, site, enclosing, ends);
    return ends;
}


/* EN: Lower a condition and branch on zero or nonzero. Empty loop tests are absent.
 * RU: Транслировать условие и переход по нулю или ненулю; пустое условие пропускается. */
static int condition(Compiler *c, Site site, int when_true)
{
    if (site.node.kind)
    {
        unsigned previous = c->frame_generation;
        Value value = expression(c, site);
        Token op = when_true ? (Token){"!=", 2} : (Token){"==", 2};
        int branch;
        clear_temporaries(c, site, previous, c->frame_generation);
        branch = compare(c, site, op, value, integer(c, site, 0));
        retire_temporaries(c, previous);
        return branch;
    }
    return -1;
}


/* EN: Evaluate a discarded expression and retire its unnamed pointer slots.
 * RU: Вычислить выражение и очистить созданные ссылочные временные ячейки. */
static void expression_statement(Compiler *c, Site site, int declarations)
{
    unsigned previous = c->frame_generation;
    Site candidate = child(site);
    if (declarations && is_site(candidate, "Assignment") && !next(candidate).node.kind)
    {
        c->declaration_site = candidate;
    }
    expression(c, site);
    c->declaration_site = (Site){0};
    release_temporaries(c, site, previous);
}


/* EN: Emit an if/else and report whether both arms terminate.
 * RU: Транслировать if/else и определить, завершаются ли обе ветви. */
static int conditional(Compiler *c, Site site)
{
    Site test = child(site);
    Site yes = next(test);
    Site no = next(yes);
    int skip = condition(c, test, 0);
    int terminated = scoped_statement(c, yes);
    int done = no.node.kind && !terminated ? jump(c, site) : -1;
    patch(c, skip, (int)c->code_count);
    if (no.node.kind)
    {
        int alternate = scoped_statement(c, no);
        patch(c, done, (int)c->code_count);
        return terminated && alternate;
    }
    return 0;
}


/* EN: Take one grammar-selected optional for clause and its required delimiter.
 * RU: Взять необязательную часть for и проверенный грамматикой разделитель. */
static Site for_clause(Compiler *c, Site site, Site *node, Cursor *input, const char *delimiter)
{
    Token head = read_token(input);
    Site part = {0};
    if (!token_is(head, delimiter))
    {
        if (is_site(*node, "Expression") && head.text == first_token(*node).text)
        {
            part = *node;
            *node = next(*node);
            input->at = part.node.end;
            head = read_token(input);
        }
        if (!token_is(head, delimiter))
        {
            compiler_error(c, site, "invalid for clause source span");
        }
    }
    return part;
}


/* EN: Emit for/while/do loops and resolve the nearest break and continue targets.
 * RU: Транслировать for/while/do и разрешить адреса ближайших break и continue. */
static void loop_statement(Compiler *c, Site site)
{
    Site body = child(site);
    Site test = {0};
    Site step = {0};
    int after = token_is(first_token(site), "do");
    Loop loop = {c->loop, -1, -1, 0, 0};
    unsigned start;
    int done = -1;
    int again;
    if (is_site(site, "ForStatement"))
    {
        Cursor input = cursor(site);
        Site init;
        read_token(&input); /* for */
        read_token(&input); /* ( */
        init = for_clause(c, site, &body, &input, ";");
        test = for_clause(c, site, &body, &input, ";");
        step = for_clause(c, site, &body, &input, ")");
        if (init.node.kind)
        {
            expression_statement(c, init, 1);
        }
    }
    else if (after)
    {
        test = next(body);
    }
    else if (is_site(body, "Expression"))
    {
        test = body;
        body = next(body);
    }
    start = c->code_count;
    if (!after)
    {
        done = condition(c, test, 0);
    }
    loop.body_locals = c->current->local_count;
    c->loop = &loop;
    scoped_statement(c, body);
    c->loop = loop.outer;
    patch_chain(c, loop.continues, c->code_count);
    if (step.node.kind)
    {
        expression_statement(c, step, 0);
    }
    again = after && test.node.kind ? condition(c, test, 1) : jump(c, site);
    patch(c, again, (int)start);
    patch(c, done, (int)c->code_count);
    patch_chain(c, loop.breaks, c->code_count);
}


/* EN: Copy a checked return value to the caller's address and emit a return.
 * RU: Скопировать проверенное значение по адресу вызывающего и завершить функцию. */
static void return_statement(Compiler *c, Site site, Site arg)
{
    const Type *type = c->current->prototype.result;
    const Value no = operand(ABSENT, 0);
    if ((type->kind == T_VOID) == !!arg.node.kind)
    {
        compiler_error(c, site, "return value does not match the function result");
    }
    else if (arg.node.kind)
    {
        Value value = expression(c, arg);
        move(c, site, value, indirect(operand(FP, RETURN_SLOT), 0, type));
    }
    emit(c, site, RET, no, no, no);
}


/* EN: Bind explicitly typed local names, then initialize their frame slots.
 * RU: Связать локальные имена с указанным типом и инициализировать ячейки. */
static void typed_locals(Compiler *c, Site site, Site names, Site decl)
{
    Site type_site = find_child(decl, "Type");
    const Type *type = NULL;
    Module *owner = NULL;
    Site item;
    if (token_is(first_token(decl), "import"))
    {
        Cursor target = cursor(child(decl));
        Value module = variable(c, read_token(&target));
        if (!module.type || module.type->kind != T_MODULE || read_token(&target).size)
        {
            compiler_error(c, decl, "type import requires a named module instance");
            return;
        }
        owner = module.type->module;
    }
    else if (!type_site.node.kind || next(type_site).node.kind ||
        first_token(type_site).text != first_token(decl).text)
    {
        compiler_error(c, decl, "unsupported local declaration or initializer");
        return;
    }
    else
    {
        type = read_type(c, c->implemented, type_site);
    }
    for (item = child(names); item.node.kind && !c->error[0]; item = next(item))
    {
        Cursor input = cursor(item);
        Token name = read_token(&input);
        if (!token_name(name) || token_is(name, "nil") || read_token(&input).size)
        {
            compiler_error(c, site, "expected plain names in a local declaration");
            return;
        }
        if (owner)
        {
            const Type *record = record_type(c, owner, name, item);
            if (record)
            {
                bind(c, name, item, (Value){record, ABSENT, 0, 0});
            }
        }
        else
        {
            initialize_value(c, item, declare_local(c, name, item, type));
        }
    }
}


/* EN: Lower one statement in the current function and report guaranteed transfer.
 * RU: Транслировать оператор и сообщить, передаёт ли он управление безусловно. */
static int statement(Compiler *c, Site site)
{
    Site nested = child(site);
    Token head = first_token(site);
    const Value no = operand(ABSENT, 0);
    if (c->error[0])
    {
        return 0;
    }
    if (is_site(nested, "Block") && !next(nested).node.kind)
    {
        unsigned enclosing = enter_scope(c);
        int ends = lower_block(c, nested);
        leave_scope(c, site, enclosing, ends);
        return ends;
    }
    if (is_site(nested, "IfStatement"))
    {
        return conditional(c, nested);
    }
    if (is_site(nested, "LabeledStatement") && head.text == first_token(nested).text)
    {
        Site loop = child(nested);
        if (is_site(loop, "AltStatement"))
        {
            return lower_alt(c, loop);
        }
        if (is_site(loop, "CaseStatement"))
        {
            return lower_case(c, loop);
        }
        if (is_site(loop, "PickStatement"))
        {
            return lower_pick(c, loop);
        }
        if (is_site(loop, "WhileStatement") || is_site(loop, "ForStatement"))
        {
            loop_statement(c, loop);
            return 0;
        }
    }
    if (token_is(head, "return"))
    {
        return_statement(c, site, nested);
        return 1;
    }
    if (token_is(head, "raise"))
    {
        Value message = nested.node.kind ? expression(c, nested) : (Value){0};
        if (message.type != primitive(T_STRING))
        {
            compiler_error(c, site, "raise requires an explicit string");
        }
        emit(c, site, RAISE, message, no, no);
        return 1;
    }
    if (token_is(head, "spawn"))
    {
        spawn_statement(c, nested);
        return 0;
    }
    if (token_is(head, "exit"))
    {
        emit(c, site, EXIT, no, no, no);
        return 1;
    }
    if (token_is(head, "break") || token_is(head, "continue"))
    {
        Cursor input = cursor(site);
        read_token(&input);
        int stop = token_is(head, "break");
        Loop *control = c->loop;
        while (control && !stop && control->selection)
        {
            control = control->outer;
        }
        if (control && token_is(read_token(&input), ";"))
        {
            int *chain = stop ? &control->breaks : &control->continues;
            unsigned index;
            int branch;
            for (index = c->current->local_count; index > control->body_locals; index--)
            {
                const Local *local = &c->current->locals[index - 1];
                if (local->visible && local->value.mode != ABSENT)
                {
                    release_value(c, site, local->value);
                }
            }
            branch = jump(c, site);
            patch(c, branch, *chain);
            *chain = branch;
        }
        else
        {
            compiler_error(c, site, "expected an unlabeled transfer inside a loop or selection");
        }
        return 1;
    }
    if (is_site(nested, "Expression") && is_site(next(nested), "DeclType"))
    {
        typed_locals(c, site, nested, next(nested));
        return 0;
    }
    if (is_site(nested, "Expression") && !next(nested).node.kind && head.text == first_token(nested).text)
    {
        expression_statement(c, nested, 1);
        return 0;
    }
    if (!token_is(head, ";"))
    {
        compiler_error(c, site, "unsupported statement beginning with %.*s", (int)head.size, head.text);
    }
    return 0;
}


/* EN: Lower each checked function, preserving its frame/PC and lexical debug bindings.
 * RU: Транслировать проверенные функции с кадрами, адресами и отладочными именами. */
int lower_module(Compiler *c)
{
    unsigned index;
    for (index = 0; index < c->function_count && !c->error[0]; index++)
    {
        Function *fn = &c->functions[index];
        unsigned argument;
        c->current = fn;
        c->scope = c->next_scope++;
        fn->scope = c->scope;
        fn->entry = c->code_count;
        fn->extent = fn->prototype.extent;
        c->frame_count = 0;
        c->frame_generation = 0;
        for (argument = 0; argument < fn->prototype.count; argument++)
        {
            Site site = fn->prototype.names[argument];
            Token name = first_token(site);
            unsigned offset = fn->prototype.offsets[argument];
            const Type *type = fn->prototype.formals[argument];
            map_type(fn->roots, type, offset);
            if (!token_is(name, "nil"))
            {
                bind(c, name, site, (Value){type, FP, (int)offset, 0});
            }
        }
        if (!lower_block(c, fn->body))
        {
            return_statement(c, fn->body, (Site){0});
        }
        fn->extent = align_to(fn->extent, CELL);
    }
    return !c->error[0];
}
