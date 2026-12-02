/* Copyright (c) 2026 bhgv
 * EN: Compile lexical function expressions without changing the enclosing SSA body.
 * RU: Компилировать лексические функции независимо от SSA-кода внешнего тела.
 */
#define VIEW_INLINE_DEPTH 4U /* Nested definitions allowed by SWO emission. */
#define VIEW_INLINE_COUNT 8U /* Child definitions per FIR unit. */


/* EN: Suspend the parser's enclosing emission state while compiling one body.
 * RU: Сохранить контекст генерации внешнего тела при компиляции вложенного. */
typedef struct
{
    size_t start;          /* Start of the child in the shared text buffer. */
    size_t head;           /* Enclosing entry's metadata insertion point. */
    size_t workers;        /* Start of the child's worker declarations. */
    unsigned worker_count; /* Enclosing count of worker declarations. */
    unsigned serial;       /* Unique synthetic worker name in the source unit. */
    unsigned formals;      /* Saved count of enclosing formal names. */
    unsigned locals;       /* Saved count of enclosing local declarations. */
    unsigned free_names;   /* Saved count of enclosing free uses. */
    int mode;              /* Emit a wrapper, a running task, or a regular Function. */
    int lexical;           /* Enclosing free-variable analysis is active. */
    int detached;          /* Enclosing body executes outside its launching context. */
    int next_value;        /* First unused enclosing SSA index. */
    int next_label;        /* First unused enclosing branch label. */
    int operands;          /* Enclosing live operand count. */
    int assignment_owner;  /* Enclosing member assignment receiver. */
    int declaration;       /* Enclosing assignment is a declaration. */
    int stack[4096];       /* Enclosing expression operands. */
    char method[256];      /* Enclosing method or empty initializer marker. */
    char parameters[VIEW_PARAMETERS][256]; /* Enclosing formal names. */
    char local_names[VIEW_ASINC_LOCALS][256]; /* Enclosing local names. */
    char captures[VIEW_ASINC_CAPTURES][256];  /* Enclosing free names. */
    char assignment[256]; /* Enclosing variable assignment target. */
    char property[256];   /* Enclosing literal member assignment target. */
} InlineFrame;

static InlineFrame inline_frames[VIEW_INLINE_DEPTH]; /* No pointers to parser tokens. */
static unsigned inline_depth; /* Valid enclosing states for the current compilation. */
static unsigned next_worker;  /* Unique inline symbol counter for the source unit. */
static unsigned worker_count; /* Number of declarations in the current body. */
static size_t worker_used;     /* Length of staged declarations across active bodies. */
static char worker_text[65536]; /* Quoted child source for FIR metadata insertion. */


/* EN: Inspect contextual asinc without consuming an ordinary identifier.
 * RU: Проверить контекстное asinc без чтения обычного идентификатора. */
int emit_asinc_ahead(void)
{
    if (!emit_word_ahead("asinc"))
    {
        return 0;
    }
    long at = next_word_offset(S_NextPos + S_NextLen);
    if (S_CurrentCh(at) == '{')
    {
        return 1;
    }
    const char keyword[] = "function";
    int function = 1;
    long end;
    for (end = at;; ++end)
    {
        int c = S_CurrentCh(end);
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_' ||
              (end > at && c >= '0' && c <= '9')))
        {
            break;
        }
        if (end - at >= (long)sizeof(keyword) - 1 || c != keyword[end - at])
        {
            function = 0;
        }
    }
    long next = next_word_offset(end);
    if (function && end - at == (long)sizeof(keyword) - 1)
    {
        return S_CurrentCh(next) == '(' ? 3 : next != end ? 2 : 0;
    }
    return end != at && S_CurrentCh(next) == '(' ? 4 : 0;
}

/* EN: Save the launch receiver and ordinary callable before evaluating the arguments.
 * RU: Сохранить получателя запуска и обычную функцию до вычисления аргументов. */
void emit_asinc_call_begin(const char *key)
{
    push(binding_read("Async"));
    push(binding_read(key));
}

/* EN: Look past dot-named receivers for a call without consuming tokens.
 * RU: Проверить вызов после цепочки имён через точку, не снимая токены. */
int emit_call_ahead(void)
{
    long at = next_word_offset(S_NextPos + S_NextLen);
    while (S_CurrentCh(at) == '.')
    {
        long start = next_word_offset(at + 1);
        at = start;
        for (;; ++at)
        {
            int c = S_CurrentCh(at);
            if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_' ||
                (at > start && c >= '0' && c <= '9')))
            {
                break;
            }
        }
        if (at == start)
        {
            return 0;
        }
        at = next_word_offset(at);
    }
    return S_CurrentCh(at) == '(';
}
/* EN: Keep separately compiled named entries linkable beside each other and a frame callback.
 * RU: Сохранить возможность линковки именованных модулей друг с другом и с кадром. */
static void initializer_suffix(char suffix[256])
{
    if (emit_asinc_ahead() != 2)
    {
        return;
    }
    long at = next_word_offset(next_word_offset(S_NextPos + S_NextLen) + 8);
    unsigned size = 1;
    suffix[0] = '_';
    for (;; ++at)
    {
        int c = S_CurrentCh(at);
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_'))
        {
            break;
        }
        if (size == 245)
        {
            failed = 1;
            break;
        }
        suffix[size++] = (char)c;
    }
    suffix[size] = 0;
}


/* EN: Recognize the binding observer intrinsic before regular member access.
 * RU: Распознать подписку на привязку перед обычным доступом к полю. */
int emit_observer_ahead(void)
{
    long at = next_word_offset(S_NextPos + S_NextLen);
    if (S_CurrentCh(at) != '.')
    {
        return 0;
    }
    at = next_word_offset(at + 1);
    const char name[] = "onChangeVarAsinc";
    for (unsigned i = 0; i < sizeof(name) - 1; ++i)
    {
        if (S_CurrentCh(at + i) != name[i])
        {
            return 0;
        }
    }
    return S_CurrentCh(next_word_offset(at + sizeof(name) - 1)) == '(';
}


/* EN: Stage the namespace and the name argument, keeping the binding lexical.
 * RU: Подготовить пространство имён и имя аргумента, сохраняя лексическую привязку. */
void emit_observer_begin(void)
{
    char key[256];
    if (name(key))
    {
        capture_name(key);
        push(binding_read("Async"));
        key_literal(key);
    }
}


/* EN: Save a lexical declaration or assignment target before compiling its child.
 * RU: Сохранить лексическую цель до компиляции её дочернего тела. */
void emit_inline_begin(int mode)
{
    if (failed || inline_depth == VIEW_INLINE_DEPTH)
    {
        failed = 1;
        return;
    }
    InlineFrame *frame = &inline_frames[inline_depth++];
    frame->start = used;
    frame->head = function_head;
    frame->workers = worker_used;
    frame->worker_count = worker_count;
    frame->serial = ++next_worker;
    frame->mode = mode;
    frame->lexical = inline_body;
    frame->detached = detached_method;
    frame->formals = parameter_count;
    frame->locals = asinc_locals_count;
    frame->free_names = capture_count;
    frame->next_value = values;
    frame->next_label = labels;
    frame->operands = depth;
    frame->assignment_owner = owner;
    frame->declaration = target_local;
    memcpy(frame->stack, stack, depth * sizeof(*stack));
    memcpy(frame->method, method, sizeof(method));
    memcpy(frame->parameters, parameters, parameter_count * sizeof(*parameters));
    memcpy(frame->local_names, asinc_locals, asinc_locals_count * sizeof(*asinc_locals));
    memcpy(frame->captures, captures, capture_count * sizeof(*captures));
    memcpy(frame->assignment, target, sizeof(target));
    memcpy(frame->property, property, sizeof(property));
    snprintf(method, sizeof(method), "_inline%u", frame->serial);
    inline_body = 1;
    detached_method = mode != AS2_INLINE_FUNCTION;
    values = labels = depth = 0;
    parameter_count = asinc_locals_count = capture_count = worker_count = 0;
}


/* EN: Insert analyzed lexical bindings and counted child source before the FIR body.
 * RU: Вставить захваты и исходники дочерних функций перед телом FIR. */
static void emit_inline_metadata(size_t first)
{
    char names[VIEW_ASINC_CAPTURES * 258 + 32];
    size_t size = 0;
    if (failed)
    {
        return;
    }
    for (unsigned i = 0; inline_body && i < capture_count; ++i)
    {
        if (!asinc_local(captures[i]))
        {
            if (!size)
            {
                memcpy(names, "source_captures", 15);
                size = 15;
            }
            size += (size_t)snprintf(names + size, sizeof(names) - size, " @%s", captures[i]);
        }
    }
    if (size)
    {
        names[size++] = '\n';
    }
    const size_t workers = worker_used - first;
    if (size + workers >= sizeof(fir_text) - used)
    {
        failed = 1;
        return;
    }
    memmove(fir_text + function_head + size + workers, fir_text + function_head, used - function_head);
    memcpy(fir_text + function_head, names, size);
    memcpy(fir_text + function_head + size, worker_text + first, workers);
    used += size + workers;
    worker_used = first;
}


/* EN: Stage a quoted, UTF-8-safe chunk of one child FIR program.
 * RU: Сохранить экранированный фрагмент FIR без разрыва UTF-8. */
static void emit_inline_chunk(const unsigned char *data, size_t size)
{
    if (2 * size + 3 > sizeof(worker_text) - worker_used)
    {
        failed = 1;
        return;
    }
    worker_text[worker_used++] = '"';
    for (size_t i = 0; i < size; ++i)
    {
        unsigned char c = data[i];
        if (c == '\\' || c == '"' || c == '\n' || c == '\r' || c == '\t')
        {
            worker_text[worker_used++] = '\\';
            c = c == '\n' ? 'n' : c == '\r' ? 'r' : c == '\t' ? 't' : c;
        }
        worker_text[worker_used++] = (char)c;
    }
    worker_text[worker_used++] = '"';
    worker_text[worker_used++] = '\n';
}


/* EN: Save one complete child and resume the parent at its Function expression.
 * RU: Сохранить дочернее тело и продолжить внешнее с выражения Function. */
void emit_inline_end(void)
{
    if (failed || !inline_depth)
    {
        return;
    }
    const InlineFrame *frame = &inline_frames[--inline_depth];
    append("}\n");
    emit_inline_metadata(frame->workers);
    if (failed || depth || frame->worker_count == VIEW_INLINE_COUNT)
    {
        failed = 1;
        return;
    }
    size_t room = sizeof(worker_text) - worker_used;
    int count = snprintf(worker_text + worker_used, room, "source_worker @%s\n", method);
    if (count < 0 || (size_t)count >= room)
    {
        failed = 1;
        return;
    }
    worker_used += (size_t)count;
    for (size_t at = frame->start; !failed && at < used;)
    {
        size_t size = 0;
        while (size < 120 && at + size < used)
        {
            if (fir_text[at + size++] == '\n')
            {
                break;
            }
        }
        while (at + size < used && (fir_text[at + size] & 0xc0) == 0x80)
        {
            ++size;
        }
        emit_inline_chunk(fir_text + at, size);
        at += size;
    }
    char child_names[VIEW_ASINC_CAPTURES][256];
    unsigned child_count = 0;
    for (unsigned i = 0; i < capture_count; ++i)
    {
        if (!asinc_local(captures[i]))
        {
            strcpy(child_names[child_count++], captures[i]);
        }
    }
    used = frame->start;
    function_head = frame->head;
    worker_count = frame->worker_count + 1;
    detached_method = frame->detached;
    inline_body = frame->lexical;
    parameter_count = frame->formals;
    asinc_locals_count = frame->locals;
    capture_count = frame->free_names;
    values = frame->next_value;
    labels = frame->next_label;
    depth = frame->operands;
    owner = frame->assignment_owner;
    target_local = frame->declaration;
    memcpy(stack, frame->stack, depth * sizeof(*stack));
    memcpy(method, frame->method, sizeof(method));
    memcpy(parameters, frame->parameters, parameter_count * sizeof(*parameters));
    memcpy(asinc_locals, frame->local_names, asinc_locals_count * sizeof(*asinc_locals));
    memcpy(captures, frame->captures, capture_count * sizeof(*captures));
    memcpy(target, frame->assignment, sizeof(target));
    memcpy(property, frame->property, sizeof(property));
    for (unsigned i = 0; i < child_count; ++i)
    {
        capture_name(child_names[i]);
    }
    int value = values++;
    static const char *const operations[] = {"worker", "block", "function"};
    append("    %%v%d: any = as.%s @_inline%u\n", value, operations[frame->mode], frame->serial);
    push(value);
}


/* EN: Bind the completed named definition in the active method or initializer.
 * RU: Сохранить готовое именованное определение в текущем методе или инициализаторе. */
void emit_inline_assign(const char *key)
{
    if (inline_body && !asinc_local(key))
    {
        if (asinc_locals_count == VIEW_ASINC_LOCALS)
        {
            asinc_binding_error();
            return;
        }
        strcpy(asinc_locals[asinc_locals_count++], key);
    }
    int value = pop();
    append("    as.%s_set \"%s\", %%v%d\n", method[0] ? "local" : "global", key, value);
}


/* EN: Drop an expression result while leaving its effect in the FIR.
 * RU: Снять результат выражения, сохранив его эффект в FIR. */
void emit_discard(void)
{
    pop();
}


/* EN: Resolve a regular callable before evaluating any actual arguments.
 * RU: Получить обычную функцию до вычисления её аргументов. */
int emit_call_begin(const char *key)
{
    if (adt_named(key))
    {
        return 0;
    }
    push(binding_read(key));
    return 1;
}


/* EN: Invoke a captured Function or construct the statically declared ADT.
 * RU: Вызвать захваченную функцию или построить объявленный ADT. */
void emit_call_end(const char *key, unsigned count, int callable)
{
    if (callable)
    {
        emit_method_call("", (int)count);
    }
    else
    {
        emit_adt_construct(key, count);
    }
}
