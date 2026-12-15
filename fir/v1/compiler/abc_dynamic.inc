/* Copyright (c) 2026 bhgv
 * EN: Lower native public member operations and E4X expression operands.
 * RU: Понижать нативные открытые обращения и операнды выражений E4X.
 */


#include "abc_e4x.inc"


/* EN: Lower one dynamic operation with the verified FIR module and active ABC stack.
 * RU: Понизить одну динамическую операцию по проверенному модулю FIR и стеку ABC. */
static int lower_dynamic(FirAbcProgram *program, const FirModule *module, const FirInstruction *ins)
{
    FirAbcBuffer *code = &program->code;
    switch (ins->op)
    {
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
    case O_AS_CONSTRUCT:
    {
        int arguments[FIR_AS_ARGUMENTS];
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
        int arguments[FIR_AS_ARGUMENTS];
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
