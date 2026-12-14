/* Copyright (c) 2026 bhgv
 * EN: Encode E4X lexical sets, runtime selectors and computed writes in ABC.
 * RU: Кодировать наборы E4X, вычисляемые выборки и запись в ABC.
 */


/* EN: Lower an E4X property operand with its checked arguments; return zero on invalid FIR.
 * RU: Выпустить операнд свойства E4X с проверенными аргументами, вернуть ноль при ошибке FIR. */
static int lower_xml_property(FirAbcProgram *program, const FirModule *module, const FirInstruction *ins,
                              unsigned flags, int write)
{
    int arguments[FIR_AS_ARGUMENTS];
    const unsigned count = fir_abc_arguments(module, ins->b, arguments);
    const int qualified = (flags & FIR_ABC_XML_QUALIFIED) != 0;
    const unsigned first_uri = write ? 2 : 1;
    if (count < first_uri || (qualified && (count != 2 || write)))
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
    const unsigned name = fir_abc_xml_late(program, uris, uri_count, (flags & FIR_ABC_XML_ATTRIBUTE) != 0, qualified);
    local(program, ABC_LOAD, ins->a);
    if (qualified)
    {
        local(program, ABC_LOAD, arguments[1]);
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
        const unsigned opcode = flags & FIR_ABC_XML_DESCENDANTS ? ABC_GET_DESCENDANTS : ABC_GET_PROPERTY;
        fir_abc_operand(&program->code, opcode, name);
    }
    if ((qualified || write) && program->stack < 3)
    {
        program->stack = 3;
    }
    return 1;
}
