/* Copyright (c) 2026 bhgv
 * EN: Lower binding reads, assignments and capture of variable references to FIR.
 * RU: Понижать чтение, присваивание и захват ссылок на переменные в FIR.
 */

#define VIEW_ASINC_LOCALS 64U /* Declared worker-local names in a detached unit. */
#define VIEW_ASINC_CAPTURES 16U /* Free bindings admitted by the runtime. */

static char asinc_locals[VIEW_ASINC_LOCALS][256]; /* Name table for the currently parsed detached body. */
static unsigned asinc_locals_count; /* Number of initialized detached names. */
static char captures[VIEW_ASINC_CAPTURES][256]; /* Free lexical names discovered in this body. */
static unsigned capture_count; /* Valid prefix of captures. */
static int inline_body;    /* Track free names for a nested ordinary closure as well. */

/* EN: Recognize a previously declared detached-body binding.
 * RU: Найти ранее объявленное имя отделённого тела. */
static int asinc_local(const char *key)
{
    if (is_parameter(key))
    {
        return 1;
    }
    for (unsigned i = 0; i < asinc_locals_count; ++i)
    {
        if (!strcmp(asinc_locals[i], key))
        {
            return 1;
        }
    }
    return 0;
}


/* EN: Reject an untransferable or out-of-range capture.
 * RU: Отклонить непередаваемый захват либо превышение размеров. */
static void asinc_binding_error(void)
{
    failed = 1;
    if (active && !active->code)
    {
        active->code = AVM1_VIEW_ASINC_BINDING;
        active->line = S_Line;
        active->column = S_Col;
        active->offset = S_Pos;
    }
}


/* EN: Record one free identifier unless it is supplied independently by the worker.
 * RU: Запомнить свободное имя, если поток сам его не предоставляет. */
static void capture_name(const char *key)
{
    if (!inline_body || asinc_local(key))
    {
        return;
    }
    static const char *const builtins[] = {
        "Math", "vfs", "os", "fs", "_limbo", "Channel", "Mutex", "Table", "Re", "Async", "ProgramEditor", "_global", "arguments", "this"
    };
    for (unsigned i = 0; i < sizeof(builtins) / sizeof(*builtins); ++i)
    {
        if (!strcmp(key, builtins[i]))
        {
            return;
        }
    }
    for (unsigned i = 0; i < capture_count; ++i)
    {
        if (!strcmp(key, captures[i]))
        {
            return;
        }
    }
    if (capture_count == VIEW_ASINC_CAPTURES)
    {
        asinc_binding_error();
        return;
    }
    strcpy(captures[capture_count++], key);
}


/* EN: Read one named binding and return its SSA identity.
 * RU: Прочитать именованную переменную и вернуть её идентификатор SSA. */
static int binding_read(const char *key)
{
    capture_name(key);
    int value = values++;
    append("    %%v%d: any = as.global_get \"%s\"\n", value, key);
    return value;
}


/* EN: Emit an already validated identifier as a FIR string and push its identity.
 * RU: Выдать проверенный идентификатор как строку FIR и поместить его на стек. */
static void key_literal(const char *key)
{
    int value = values++;
    append("    %%v%d: string = const.string \"%s\"\n", value, key);
    push(value);
}


/* EN: Capture LHS spelling and source position without evaluating a binding.
 * RU: Сохранить имя и позицию левой части без вычисления переменной. */
void emit_target(As2Target *target, int local)
{
    if (!name(target->name))
    {
        return;
    }
    target->kind = AS2_TARGET_GLOBAL;
    target->local = local && inline_body;
    if (local && inline_body && !asinc_local(target->name))
    {
        if (asinc_locals_count == VIEW_ASINC_LOCALS)
        {
            asinc_binding_error();
            return;
        }
        strcpy(asinc_locals[asinc_locals_count++], target->name);
    }
    if (!local)
    {
        capture_name(target->name);
    }
    append("    // %s assignment line %d column %d byte %ld\n",
           source_as1 ? "AS1" : "AS2", S_Line, S_Col, S_Pos);
}


/* EN: Make the previous reference the owner of the next suffix.
 * RU: Сделать предыдущую ссылку владельцем следующего суффикса. */
void emit_target_receiver(As2Target *target)
{
    target->receiver = emit_target_read(target);
}


/* EN: Save the final suffix's key independently of other expressions.
 * RU: Сохранить ключ последнего суффикса независимо от других выражений. */
void emit_target_key(As2Target *target, int computed)
{
    if (computed)
    {
        target->kind = AS2_TARGET_KEY;
        target->key = pop();
    }
    else
    {
        target->kind = AS2_TARGET_NAMED;
        name(target->name);
    }
}


/* EN: Push a captured identifier after distinguishing an ADT constructor.
 * RU: Поместить захваченный идентификатор после выбора между чтением и конструктором. */
void emit_read_binding(const char *key)
{
    push(binding_read(key));
}


/* EN: Recognize contextual ref before a profile variable name.
 * RU: Распознать контекстное ref перед именем переменной профиля. */
int emit_ref_ahead(void)
{
    long cursor = S_NextPos + S_NextLen;
    int ch;
    if (S_NextLen != 3 || S_CurrentCh(S_NextPos) != 'r' ||
        S_CurrentCh(S_NextPos + 1) != 'e' || S_CurrentCh(S_NextPos + 2) != 'f')
    {
        return 0;
    }
    while ((ch = S_CurrentCh(cursor)) == ' ' || ch == '\t' || ch == '\r' || ch == '\n' ||
        (ch == '/' && S_CurrentCh(cursor + 1) == '/'))
    {
        if (ch == '/')
        {
            do
            {
                ch = S_CurrentCh(++cursor);
            } while (ch > 0 && ch != '\r' && ch != '\n');
            if (ch <= 0)
            {
                return 0;
            }
        }
        ++cursor;
    }
    return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || ch == '_' ||
        (cursor > S_NextPos + S_NextLen && (ch == '[' || ch == '"' || (ch >= '0' && ch <= '9')));
}


/* EN: Prepare the namespace for a literal reference before its value is evaluated.
 * RU: Подготовить пространство имён для ссылки до вычисления литерала. */
void emit_ref_literal_begin(void)
{
    if (detached_method)
    {
        asinc_binding_error();
        return;
    }
    push(binding_read("_limbo"));
}


/* EN: Push the internal namespace and source owner before evaluating a key.
 * RU: Поместить на стек внутреннее пространство и владельца до вычисления ключа. */
void emit_ref_owner(const char *binding)
{
    if (detached_method)
    {
        asinc_binding_error();
        return;
    }
    push(binding_read("_limbo"));
    push(binding_read(binding));
}


/* EN: Stage the delete helper and evaluate the named receiver.
 * RU: Подготовить обработчик удаления и вычислить именованного владельца. */
void emit_delete_owner(const char *binding)
{
    push(binding_read("_limbo"));
    push(binding_read(binding));
}


/* EN: Capture the named root binding rather than reading its current value.
 * RU: Захватить именованную корневую привязку без чтения её значения. */
void emit_ref_named(const char *binding)
{
    emit_ref_owner("_root");
    key_literal(binding);
}


/* EN: Push the literal reference key following a dot.
 * RU: Поместить буквальный ключ ссылки после точки на стек. */
void emit_ref_key(void)
{
    char key[256];
    if (name(key))
    {
        key_literal(key);
    }
}


/* EN: Consume a captured key and owner, pushing the result of an ordinary member read.
 * RU: Снять захваченный ключ и владельца, поместить результат обычного чтения поля. */
void emit_member_read(void)
{
    int key = pop();
    int receiver = pop();
    int value = values++;
    append("    %%v%d: any = as.member_get %%v%d, %%v%d\n", value, receiver, key);
    push(value);
}


/* EN: Read a literal named member from the owner already on the stack.
 * RU: Прочитать именованное поле владельца на стеке. */
void emit_named_read(const char *key)
{
    key_literal(key);
    emit_member_read();
}


/* EN: Read the captured binding or member without reevaluating a receiver or key.
 * RU: Прочитать захваченную привязку или член без повторного вычисления владельца и ключа. */
int emit_target_read(const As2Target *target)
{
    if (target->kind == AS2_TARGET_GLOBAL)
    {
        return binding_read(target->name);
    }
    push(target->receiver);
    if (target->kind == AS2_TARGET_KEY)
    {
        push(target->key);
        emit_member_read();
    }
    else
    {
        emit_named_read(target->name);
    }
    return pop();
}


/* EN: Store an SSA value to the exact reference captured before the RHS.
 * RU: Записать SSA-значение по ссылке, захваченной перед вычислением правой части. */
static void store_target(const As2Target *target, int value)
{
    switch (target->kind)
    {
    case AS2_TARGET_KEY:
    {
        int key = emit_arg(-1, target->key);
        int operands = emit_arg(key, value);
        append("    as.member_put %%v%d, %%v%d\n", target->receiver, operands);
        break;
    }
    case AS2_TARGET_NAMED:
        append("    as.member_set %%v%d, \"%s\", %%v%d\n", target->receiver, target->name, value);
        break;
    case AS2_TARGET_GLOBAL:
        append("    as.%s_set \"%s\", %%v%d\n", target->local ? "local" : "global", target->name, value);
        break;
    default:
        failed = 1;
        break;
    }
}
