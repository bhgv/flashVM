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

static char target[256];   /* Current assignment binding copied from the source token. */
static char property[256]; /* Literal member name when the assignment uses dot syntax. */
static int owner;          /* LHS owner SSA identity set before the key or RHS is parsed. */
static int target_local;   /* A var declaration introduces a binding in the activation. */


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
        "Math", "vfs", "os", "_limbo", "channel", "Async", "_global", "arguments", "this"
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
void emit_target(int local)
{
    if (!name(target))
    {
        return;
    }
    target_local = local && inline_body;
    if (local && inline_body && !asinc_local(target))
    {
        if (asinc_locals_count == VIEW_ASINC_LOCALS)
        {
            asinc_binding_error();
            return;
        }
        strcpy(asinc_locals[asinc_locals_count++], target);
    }
    if (!local)
    {
        capture_name(target);
    }
    append("    // %s assignment line %d column %d byte %ld\n",
           source_as1 ? "AS1" : "AS2", S_Line, S_Col, S_Pos);
}


/* EN: Evaluate the LHS owner before any key expression or RHS.
 * RU: Вычислить владельца левой части до ключа и правой части. */
void emit_owner(void)
{
    owner = binding_read(target);
}


/* EN: Capture the literal LHS member key. Its owner was already evaluated.
 * RU: Сохранить имя поля левой части. Владелец уже вычислен. */
void emit_property(void)
{
    name(property);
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
    push(binding_read("channel"));
}


/* EN: Push the evaluated channel namespace and source owner before evaluating a key.
 * RU: Поместить на стек пространство каналов и владельца до вычисления ключа. */
void emit_ref_owner(const char *binding)
{
    if (detached_method)
    {
        asinc_binding_error();
        return;
    }
    push(binding_read("channel"));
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


/* EN: Read the preceding member with its captured kind. Use the result as owner.
 * RU: Прочитать предыдущий член согласно kind. Результат становится владельцем. */
void emit_target_member(int kind)
{
    if (kind == AS2_TARGET_KEY)
    {
        int key = pop();
        push(owner);
        push(key);
        emit_member_read();
    }
    else
    {
        push(owner);
        emit_named_read(property);
    }
    owner = pop();
}


/* EN: Store the RHS once to the captured target selected by kind. Require a balanced stack.
 * RU: Один раз записать правую часть в захваченную цель вида kind. Проверить баланс стека. */
void emit_assign(int kind)
{
    int value = pop();
    switch (kind)
    {
    case AS2_TARGET_KEY:
    {
        int key = emit_arg(-1, pop());
        int operands = emit_arg(key, value);
        append("    as.member_put %%v%d, %%v%d\n", owner, operands);
        break;
    }
    case AS2_TARGET_NAMED:
        append("    as.member_set %%v%d, \"%s\", %%v%d\n", owner, property, value);
        break;
    case AS2_TARGET_GLOBAL:
        append("    as.%s_set \"%s\", %%v%d\n", target_local ? "local" : "global", target, value);
        break;
    default:
        failed = 1;
        break;
    }
    if (depth)
    {
        failed = 1;
    }
}
