/* Copyright (c) 2026 bhgv
 * EN: Encode class-qualified property and method operations in verified FIR order.
 * RU: Записать обращение к свойству или методу класса в проверенном порядке FIR.
 */


/* EN: Lower a class operation. Use the declaring class's private QName for
 * its own traits and the verified public or custom name for other classes.
 * RU: Выпустить обращение к члену класса. Использовать закрытое имя для
 * своего члена либо проверенное открытое или пользовательское имя для чужого. */
static void class_operation(FirAbcProgram *program, const FirModule *module, const FirInstruction *ins)
{
    const FirAbcClassSource *source = program->document;
    const char *owner = module->instructions[module->values[ins->a].definition].text;
    const int write = ins->op == O_ABC_STATIC_SET;
    unsigned name = 0;
    if (source && !strcmp(owner, source->qualified_name))
    {
        const FirAbcClassMember *member = fir_abc_class_member(source, ins->text, write, 0, 1);
        if (member)
        {
            name = program->members[member - source->members].name;
        }
    }
    if (!name)
    {
        name = fir_abc_authored_name(program, ins->text);
    }
    local(program, ABC_LOAD, ins->a);
    if (write)
    {
        local(program, ABC_LOAD, ins->b);
        fir_abc_operand(&program->code, ABC_SET_PROPERTY, name);
    }
    else if (ins->op == O_ABC_STATIC_GET)
    {
        fir_abc_operand(&program->code, ABC_GET_PROPERTY, name);
    }
    else
    {
        call_arguments(program, module, ins->b,
            ins->op == O_ABC_STATIC_VOID ? ABC_CALL_VOID : ABC_CALL_PROPERTY, name);
    }
}
