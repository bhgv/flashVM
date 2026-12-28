/* Copyright (c) 2026 bhgv
 * EN: Lower native public member operations and E4X expression operands.
 * RU: Понижать нативные открытые обращения и операнды выражений E4X.
 */


#include "abc_e4x.inc"


/* EN: Create the named nested task launcher over the capture Array in its only added scope.
 * RU: Создать именованное вложенное замыкание задачи над массивом захватов в добавленной области. */
static int task_closure(FirAbcProgram *program, const FirInstruction *ins)
{
    if (!program->document || !program->closure_factory)
    {
        return 0;
    }
    for (size_t i = 0; i < program->document->count; ++i)
    {
        const FirAbcClassMember *member = &program->document->members[i];
        if (member->closure_member && !strcmp(member->name, ins->text))
        {
            local(program, ABC_LOAD, ins->a);
            fir_abc_byte(&program->code, ABC_PUSH_SCOPE);
            fir_abc_operand(&program->code, ABC_NEW_FUNCTION, program->members[i].index);
            fir_abc_byte(&program->code, ABC_POP_SCOPE);
            return 1;
        }
    }
    return 0;
}


/* EN: Emit literal values in source order, converting object keys to String
 * and clearing the slots created for array elisions.
 * RU: Выпустить значения в исходном порядке, привести ключи объекта к String
 * и удалить слоты пропущенных элементов массива. */
static int lower_literal(FirAbcProgram *program, const FirModule *module, const FirInstruction *ins)
{
    int values[FIR_LIMIT];
    unsigned count = 0;
    const int array = ins->op == O_ABC_ARRAY_LITERAL;
    FirAbcBuffer *code = &program->code;
    for (int value = ins->a; value >= 0;)
    {
        const FirInstruction *entry = &module->instructions[module->values[value].definition];
        values[count++] = entry->a;
        value = entry->b;
    }
    const unsigned stack = ins->b >= 0 && count < 3 ? 3 : count;
    if (program->stack < stack)
    {
        program->stack = stack;
    }
    for (unsigned i = 0; i < count; ++i)
    {
        const int value = values[count - 1 - i];
        local(program, ABC_LOAD, value);
        if (!array && i % 2 == 0 && module->values[value].type != T_STRING)
        {
            fir_abc_byte(code, ABC_TO_STRING);
        }
    }
    fir_abc_operand(code, array ? ABC_NEW_ARRAY : ABC_NEW_OBJECT, array ? count : count / 2);
    for (int hole = ins->b; hole >= 0;)
    {
        const FirInstruction *entry = &module->instructions[module->values[hole].definition];
        fir_abc_byte(code, ABC_DUP);
        local(program, ABC_LOAD, entry->a);
        fir_abc_operand(code, ABC_DELETE_PROPERTY, fir_abc_public_late(program));
        fir_abc_byte(code, ABC_POP);
        hole = entry->b;
    }
    return 1;
}


/* EN: Lower one dynamic operation with the verified FIR module and active ABC stack.
 * RU: Понизить одну динамическую операцию по проверенному модулю FIR и стеку ABC. */
static int lower_dynamic(FirAbcProgram *program, const FirModule *module, const FirInstruction *ins)
{
    FirAbcBuffer *code = &program->code;
    switch (ins->op)
    {
    case O_ABC_ARRAY_LITERAL:
    case O_ABC_OBJECT_LITERAL:
        return lower_literal(program, module, ins);
    case O_ABC_HASNEXT2:
        fir_abc_operand(code, ABC_HASNEXT2, fir_abc_local_start(program) + (unsigned)ins->a);
        fir_abc_uint(code, fir_abc_local_start(program) + (unsigned)ins->b);
        return 1;
    case O_ABC_NEXTNAME:
    case O_ABC_NEXTVALUE:
        if (program->stack < 2)
        {
            program->stack = 2;
        }
        local(program, ABC_LOAD, ins->a);
        local(program, ABC_LOAD, ins->b);
        fir_abc_byte(code, ins->op == O_ABC_NEXTNAME ? ABC_NEXTNAME : ABC_NEXTVALUE);
        return 1;
    case O_VALUE_TYPE:
        if (module->source_semantics != FIR_ABC_PROJECT)
        {
            return 0;
        }
        local(program, ABC_LOAD, ins->a);
        fir_abc_byte(code, ABC_TYPE_OF);
        break;
    case O_AS_GLOBAL_GET:
        if (!fir_abc_name(ins->text))
        {
            return 0;
        }
        fir_abc_operand(code, ABC_GET_LEX, fir_abc_qname(program, ins->text));
        break;
    case O_ABC_APPLY_TYPE:
        local(program, ABC_LOAD, ins->a);
        local(program, ABC_LOAD, ins->b);
        fir_abc_operand(code, ABC_APPLY_TYPE, 1);
        if (program->stack < 2)
        {
            program->stack = 2;
        }
        break;
    case O_AS_CONSTRUCT:
    {
        int arguments[FIR_ABC_CALL_ARGUMENTS];
        const unsigned count = fir_abc_arguments(module, ins->b, arguments);
        local(program, ABC_LOAD, ins->a);
        for (unsigned i = 0; i < count; ++i)
        {
            local(program, ABC_LOAD, arguments[i]);
        }
        fir_abc_operand(code, ABC_CONSTRUCT, count);
        if (program->stack < count + 1U)
        {
            program->stack = count + 1U;
        }
        break;
    }
    case O_AS_MEMBER_GET:
        local(program, ABC_LOAD, ins->a);
        local(program, ABC_LOAD, ins->b);
        fir_abc_operand(code, ABC_GET_PROPERTY, fir_abc_public_late(program));
        break;
    case O_AS_MEMBER_CALL:
    case O_AS_MEMBER_ARGS:
    {
        if (ins->op == O_AS_MEMBER_CALL && ins->b >= 0 && !strcmp(ins->text, FIR_ABC_XML_DEFAULT_OPERAND))
        {
            local(program, ABC_LOAD, ins->b);
            fir_abc_byte(code, ABC_DEFAULT_XML_LATE);
            fir_abc_byte(code, ABC_UNDEFINED);
            program->body_flags |= ABC_METHOD_SETS_DXNS;
            break;
        }
        if (ins->op == O_AS_MEMBER_CALL && ins->b >= 0 &&
            (!strcmp(ins->text, FIR_ABC_XML_ATTRIBUTE_OPERAND) || !strcmp(ins->text, FIR_ABC_XML_CONTENT_OPERAND)))
        {
            local(program, ABC_LOAD, ins->b);
            fir_abc_byte(code, !strcmp(ins->text, FIR_ABC_XML_ATTRIBUTE_OPERAND) ?
                         ABC_ESCAPE_XML_ATTRIBUTE : ABC_ESCAPE_XML_TEXT);
            break;
        }
        if (ins->op == O_AS_MEMBER_ARGS)
        {
            const int select = xml_operand_flags(ins->text, FIR_ABC_XML_SELECT_OPERAND, 0);
            const int put = xml_operand_flags(ins->text, FIR_ABC_XML_PUT_OPERAND, 1);
            const int remove = xml_operand_flags(ins->text, FIR_ABC_XML_DELETE_OPERAND, 0);
            if (select >= 0 || put >= 0 || remove >= 0)
            {
                const FirAbcXmlOperation operation = put >= 0 ? FIR_ABC_XML_WRITE :
                    remove >= 0 ? FIR_ABC_XML_DELETE : FIR_ABC_XML_READ;
                const unsigned flags = (unsigned)(put >= 0 ? put : remove >= 0 ? remove : select);
                return lower_xml_property(program, module, ins, flags, operation);
            }
        }
        if (!fir_abc_name(ins->text) || strchr(ins->text, '.'))
        {
            return 0;
        }
        const unsigned name = fir_abc_qname(program, ins->text);
        const unsigned count = ins->op == O_AS_MEMBER_ARGS ? fir_abc_arguments(module, ins->b, NULL) : ins->b >= 0;
        local(program, ABC_LOAD, ins->a);
        if (ins->op == O_AS_MEMBER_ARGS)
        {
            call_arguments(program, module, ins->b, ABC_CALL_PROPERTY, name);
        }
        else
        {
            if (count)
            {
                local(program, ABC_LOAD, ins->b);
            }
            fir_abc_operand(code, ABC_CALL_PROPERTY, name);
            fir_abc_uint(code, count);
        }
        if (program->stack < count + 1U)
        {
            program->stack = count + 1U;
        }
        break;
    }
    case O_AS_MEMBER_PUT:
    {
        int arguments[FIR_ABC_CALL_ARGUMENTS];
        if (fir_abc_arguments(module, ins->b, arguments) != 2)
        {
            return 0;
        }
        local(program, ABC_LOAD, ins->a);
        local(program, ABC_LOAD, arguments[1]);
        local(program, ABC_LOAD, arguments[0]);
        fir_abc_operand(code, ABC_SET_PROPERTY, fir_abc_public_late(program));
        if (program->stack < 3)
        {
            program->stack = 3;
        }
        break;
    }
    case O_COPY:
    default:
        return 0;
    }
    return 1;
}
