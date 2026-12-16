/* Copyright (c) 2026 bhgv
 * EN: Encode E4X lexical sets, runtime selectors and computed writes in ABC.
 * RU: Кодировать наборы E4X, вычисляемые выборки и запись в ABC.
 */


/* EN: Lower an E4X property operand with its checked arguments; return zero on invalid FIR.
 * RU: Выпустить операнд свойства E4X с проверенными аргументами, вернуть ноль при ошибке FIR. */
static int lower_xml_property(FirAbcProgram *program, const FirModule *module, const FirInstruction *ins,
                              unsigned flags, FirAbcXmlOperation operation)
{
    int arguments[FIR_ABC_CALL_ARGUMENTS];
    const unsigned count = fir_abc_arguments(module, ins->b, arguments);
    const int write = operation == FIR_ABC_XML_WRITE;
    const int qualified = (flags & FIR_ABC_XML_QUALIFIED) != 0;
    const int wildcard = (flags & FIR_ABC_XML_ANY_NAMESPACE) != 0;
    const unsigned first_uri = write ? 2 : 1;
    if (count > FIR_AS_ARGUMENTS || count < first_uri || (qualified && (wildcard || count != first_uri + 1U)) ||
        (wildcard && count != first_uri) || (operation != FIR_ABC_XML_READ && (flags & FIR_ABC_XML_DESCENDANTS)))
    {
        return 0;
    }
    const char *uris[FIR_AS_ARGUMENTS] = {0};
    unsigned uri_count = 0;
    if (!qualified)
    {
        for (unsigned i = first_uri; i < count; ++i)
        {
            const FirInstruction *operand = &module->instructions[module->values[arguments[i]].definition];
            if (operand->op != O_STRING)
            {
                return 0;
            }
            unsigned previous = 0;
            while (previous < uri_count && strcmp(uris[previous], operand->text))
            {
                ++previous;
            }
            if (previous == uri_count)
            {
                uris[uri_count++] = operand->text;
            }
        }
    }
    const unsigned name = fir_abc_xml_late(program, uris, uri_count, flags);
    local(program, ABC_LOAD, ins->a);
    if (qualified)
    {
        local(program, ABC_LOAD, arguments[first_uri]);
    }
    local(program, ABC_LOAD, arguments[0]);
    if (write)
    {
        local(program, ABC_LOAD, arguments[1]);
        fir_abc_operand(&program->code, ABC_SET_PROPERTY, name);
        fir_abc_byte(&program->code, ABC_UNDEFINED);
    }
    else
    {
        const unsigned opcode = operation == FIR_ABC_XML_DELETE ? ABC_DELETE_PROPERTY :
            flags & FIR_ABC_XML_DESCENDANTS ? ABC_GET_DESCENDANTS : ABC_GET_PROPERTY;
        fir_abc_operand(&program->code, opcode, name);
    }
    const unsigned depth = (unsigned)qualified + (write ? 3U : 2U);
    if (program->stack < depth)
    {
        program->stack = depth;
    }
    return 1;
}


/* EN: Decode the operand suffix. An empty suffix is retained for existing unqualified writes.
 * RU: Декодировать суффикс операнда, сохранив прежнюю запись без квалификатора. */
static int xml_operand_flags(const char *text, const char *prefix, int allow_plain)
{
    const size_t size = strlen(prefix);
    if (strncmp(text, prefix, size))
    {
        return -1;
    }
    if (!text[size])
    {
        return allow_plain ? 0 : -1;
    }
    const char digits[] = FIR_ABC_XML_FLAG_DIGITS;
    const char *digit = strchr(digits, text[size]);
    return digit && !text[size + 1] ? (int)(digit - digits) : -1;
}
