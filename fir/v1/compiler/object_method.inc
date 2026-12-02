/* Copyright (c) 2026 bhgv
 * EN: Encode the root method installed by a SWO initializer.
 * RU: Записать метод корня, устанавливаемый инициализатором SWO.
 * EN/RU: Included by object.c after the AVM1 byte helpers. / Включается из object.c после функций записи.
 */

/* EN: Stage module's anonymous method in b with the bank for FIR values.
 * Keep formal arguments and implicit bindings named. Return the header offset
 * and set body to the byte position of the first action.
 * RU: Записать в b анонимный метод module с банком для значений FIR.
 * Сохранить имена аргументов и неявных привязок. Вернуть позицию заголовка,
 * а в body записать позицию первой команды. */
static size_t define_begin(Bytes *b, const FirModule *module, size_t *body)
{
    size_t offset = b->n;
    unsigned registers = register_count(module);
    byte(b, registers ? FIR_AVM1_DEFINE_FUNCTION2 : 0x9b); /* DefineFunction for an empty bank. */
    word(b, 0); /* Patched payload size. */
    byte(b, 0); /* Empty function name. */
    word(b, module->avm1_parameter_count);
    if (registers)
    {
        byte(b, registers);
        word(b, 0); /* Keep named this, arguments and super. */
    }
    for (unsigned p = 0; p < module->avm1_parameter_count; ++p)
    {
        if (registers)
        {
            byte(b, 0); /* Bind the argument by name. */
        }
        const char *name = module->avm1_parameters[p] + 1;
        do
        {
            byte(b, (unsigned char)*name);
        } while (*name++);
    }
    word(b, 0); /* Patched body size. */
    *body = b->n;
    return offset;
}


/* EN: Complete the nested action length and install the handler on the root.
 * RU: Записать длину вложенного блока и установить обработчик на корневом клипе. */
static int define_end(Bytes *b, size_t offset, size_t body_begin)
{
    if (b->failed)
    {
        return 0;
    }
    size_t length = b->n - offset - 3;
    size_t body = b->n - body_begin;
    if (length > 65535u)
    {
        return 0;
    }
    b->data[offset + 1] = (unsigned char)length;
    b->data[offset + 2] = (unsigned char)(length >> 8);
    b->data[body_begin - 2] = (unsigned char)body;
    b->data[body_begin - 1] = (unsigned char)(body >> 8);
    return 1;
}


/* EN: Stage capture names below the first actual argument on the AVM1 stack.
 * RU: Поместить имена захватов под первым параметром на стеке AVM1. */
static void capture_names(Bytes *b, const FirModule *module)
{
    char names[FIR_AVM1_CAPTURES * FIR_TEXT];
    size_t position = 0;
    for (unsigned i = 0; i < module->avm1_capture_count; ++i)
    {
        const char *name = module->avm1_captures[i] + 1;
        size_t length = strlen(name);
        if (i)
        {
            names[position++] = ' ';
        }
        memcpy(names + position, name, length);
        position += length;
    }
    names[position] = 0;
    text(b, names);
}

/* EN: Attach free binding names to a normal function without changing its call behavior.
 * RU: Сохранить свободные имена обычной функции, оставив способ её вызова прежним. */
static void annotate_function(Bytes *b, const FirModule *module)
{
    byte(b, 0x4c); /* PushDuplicate */
    text(b, "__asincCaptures");
    capture_names(b, module);
    byte(b, 0x4f); /* SetMember */
}

/* EN: Wrap or start the function that was just defined in the current scope.
 * RU: Обернуть или запустить функцию, определённую в текущем окружении. */
static void dispatch_worker(Bytes *b, const FirModule *module, int block)
{
    integer(b, module->avm1_capture_count ? 2 : 1);
    text(b, "Async");
    byte(b, 0x1c); /* GetVariable */
    text(b, block ? "block" : "wrap");
    byte(b, 0x52); /* CallMethod */
}
