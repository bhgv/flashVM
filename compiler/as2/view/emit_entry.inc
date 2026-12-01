/* Copyright (c) 2026 bhgv
 * EN: Encode a bounded initializer or one root method and its formal names.
 * RU: Записать ограниченный инициализатор или метод корня с параметрами.
 */
#define VIEW_PARAMETERS 8 /* Maximum number of formal parameters in one root callback. */

static char method[256];                          /* Root callback name for this unit. */
static char parameters[VIEW_PARAMETERS][256];     /* Bounded formal names in call order. */
static int detached_method;                      /* Install a deferred OS-thread dispatch wrapper. */
static unsigned parameter_count;                  /* Initialized prefix of parameters. */
static size_t function_head;                      /* Insert source metadata before this offset. */
static void initializer_suffix(char suffix[256]);


/* EN: Test a binding against the copied formals of the current method.
 * RU: Сверить имя с сохранёнными параметрами текущего метода. */
static int is_parameter(const char *key)
{
    for (unsigned i = 0; i < parameter_count; ++i)
    {
        if (!strcmp(key, parameters[i]))
        {
            return 1;
        }
    }
    return 0;
}


/* EN: Write source provenance and one unique module name.
 * RU: Записать происхождение исходника и уникальное имя модуля. */
static void header(const char *suffix)
{
    append("FIR 1.0\nmodule @ide_view%s\nsource_language %s\nsource_semantics avm1_numeric\n",
           suffix, source_as1 ? "as1" : "as2");
}


/* EN: Begin the FIR entry block for an initializer.
 * RU: Открыть входной блок FIR для инициализатора. */
void emit_initializer(void)
{
    char suffix[256] = {0};
    initializer_suffix(suffix);
    header(suffix);
    function_head = used;
    method[0] = 0;
    parameter_count = 0;
    append("func @main() -> void {\n^entry:\n");
}


/* EN: Encode the root method's exact name separately from its unique module spelling.
 * RU: Записать точное имя метода корня отдельно от уникального имени модуля. */
void emit_frame_handler(void)
{
    detached_method = 0;
    parameter_count = 0;
    if (!name(method) || strlen(method) > 244)
    {
        failed = 1;
    }
}


/* EN: Copy one distinct formal name from the consumed token.
 * RU: Скопировать одно уникальное имя формального параметра из токена. */
void emit_parameter(void)
{
    char key[256];
    if (parameter_count == VIEW_PARAMETERS || !name(key) || is_parameter(key))
    {
        failed = 1;
        return;
    }
    strcpy(parameters[parameter_count++], key);
}


/* EN: Describe the root installation and its ordered formal names to the AVM1 backend.
 * RU: Передать бэкенду AVM1 имя метода корня и порядок формальных параметров. */
void emit_frame_body(void)
{
    char suffix[256] = {0};
    if (strcmp(method, "onEnterFrame"))
    {
        snprintf(suffix, sizeof(suffix), "_%s", method);
    }
    header(suffix);
    if (!detached_method && !*suffix && !parameter_count)
    {
        append("source_entry avm1_frame\n");
    }
    else
    {
        append("source_entry %s @%s", detached_method ? "avm1_asinc" : "avm1_method", method);
        for (unsigned i = 0; i < parameter_count; ++i)
        {
            append(" @%s", parameters[i]);
        }
        append("\n");
    }
    function_head = used;
    append("func @main() -> void {\n^entry:\n");
}


/* EN: Return the evaluated expression from the method to its AVM1 caller.
 * RU: Вернуть вычисленное выражение вызывающему методу AVM1. */
void emit_value_return(void)
{
    append("    return %%v%d\n", pop());
}


/* EN: End the body without an explicit result.
 * RU: Завершить тело без явного результата. */
void emit_void_return(void)
{
    append("    return\n");
}
