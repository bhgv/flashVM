/* Copyright (c) 2026 bhgv
 * EN: Emit ABC for scalar FIR SSA values and verified control flow.
 * RU: Генерировать ABC для скалярных SSA-значений и проверенного потока FIR.
 */
#include "abc_internal.h"
#include "abc_opcodes.h"
#include "fir_abc_display.h"
#include "fir_abc_e4x.h"
#include "fir_abc_names.h"
#include "abc_class_lookup.h"
#include "source_line.h"
#include <string.h>
#include "abc_debug_local.inc"

/* EN: Map an SSA identity to its slot after the receiver and arguments.
 * RU: Сопоставить SSA-значение регистру после получателя и аргументов. */
static void local(FirAbcProgram *program, unsigned op, int index)
{
    fir_abc_operand(&program->code, op, fir_abc_local_start(program) + (unsigned)index);
}


/* EN: Add a signed pool constant and emit its read.
 * RU: Добавить знаковую константу в пул и прочитать её. */
static void integer(FirAbcProgram *program, int32_t value)
{
    fir_abc_uint(&program->ints, (uint32_t)value);
    fir_abc_operand(&program->code, ABC_INT, ++program->int_count);
}


/* EN: Add a binary64 constant in little-endian order and emit its read.
 * RU: Добавить константу binary64 в порядке little-endian и прочитать её. */
static void real(FirAbcProgram *program, double value)
{
    fir_abc_operand(&program->code, ABC_DOUBLE, fir_abc_double(program, value));
}


/* EN: Reserve a relative s24 operand whose target is the verified block index.
 * RU: Зарезервировать операнд s24 с целью в указанном блоке. */
static void branch(FirAbcProgram *program, unsigned op, int target)
{
    const unsigned char placeholder[3] = {0};
    fir_abc_byte(&program->code, op);
    FirAbcBranch *item = &program->branches[program->branch_count++];
    item->at = program->code.size;
    item->block = target;
    fir_abc_bytes(&program->code, placeholder, sizeof(placeholder));
}


/* EN: Return the compatible binary opcode, or zero for other FIR instructions.
 * RU: Вернуть совместимую бинарную операцию или ноль для остальных инструкций. */
static unsigned binary(FirOp op)
{
    switch (op)
    {
    case O_ADD: return ABC_INT_ADD;
    case O_SUB: return ABC_INT_SUB;
    case O_MUL: return ABC_INT_MUL;
    case O_FADD:
    case O_ASADD:
    case O_STRING_CONCAT: return ABC_ADD;
    case O_FSUB: return ABC_SUB;
    case O_FMUL: return ABC_MUL;
    case O_FDIV: return ABC_DIV;
    case O_AS_MOD: return ABC_REMAINDER;
    case O_AS_SHL: return ABC_SHIFT_LEFT;
    case O_AS_SHR: return ABC_SHIFT_RIGHT;
    case O_AS_USHR: return ABC_SHIFT_UNSIGNED;
    case O_I32_AND:
    case O_AS_BITAND: return ABC_AND;
    case O_I32_OR:
    case O_AS_BITOR: return ABC_OR;
    case O_I32_XOR:
    case O_AS_BITXOR: return ABC_XOR;
    case O_LT:
    case O_F64_LT:
    case O_AS_LT: return ABC_LESS;
    case O_F64_LE:
    case O_AS_LE: return ABC_LESS_EQUAL;
    case O_AS_GT: return ABC_GREATER;
    case O_AS_GE: return ABC_GREATER_EQUAL;
    case O_AS_EQ: return ABC_LOOSE_EQUAL;
    case O_EQ:
    case O_BOOL_EQ:
    case O_F64_EQ:
    case O_STRING_EQ:
    case O_AS_STRICT_EQ: return ABC_EQUAL;
    case O_ABC_IN: return ABC_IN;
    case O_ABC_INSTANCE_OF: return ABC_INSTANCE_OF;
    case O_ABC_IS_TYPE_LATE: return ABC_IS_TYPE_LATE;
    case O_ABC_AS_TYPE_LATE: return ABC_AS_TYPE_LATE;
    default: return 0;
    }
}


/* EN: Arrange the evaluated FIR arguments and lexical receiver on the ABC stack.
 * RU: Разместить вычисленные аргументы FIR и лексического получателя в стеке ABC. */
static void call_arguments(FirAbcProgram *program, const FirModule *module, int head,
    unsigned opcode, unsigned name)
{
    int arguments[FIR_AS_ARGUMENTS];
    const unsigned count = fir_abc_arguments(module, head, arguments);
    for (unsigned i = 0; i < count; ++i)
    {
        local(program, ABC_LOAD, arguments[i]);
    }
    fir_abc_operand(&program->code, opcode, name);
    fir_abc_uint(&program->code, count);
    if (program->stack < count + 1)
    {
        program->stack = count + 1;
    }
}


/* EN: Lower an admitted operation on this or on the previously captured Graphics.
 * RU: Выпустить допустимую операцию с this либо ранее сохранённым Graphics. */
static int display(FirAbcProgram *program, const FirModule *module, const FirInstruction *ins)
{
    if (ins->op == O_ABC_INVOKE && !strcmp(ins->text, FIR_ABC_SUPER_OPERAND))
    {
        if (!program->constructor || !program->explicit_super)
        {
            return 0;
        }
        int arguments[FIR_AS_ARGUMENTS];
        const unsigned count = fir_abc_arguments(module, ins->b, arguments);
        fir_abc_byte(&program->code, ABC_THIS);
        for (unsigned i = 0; i < count; ++i)
        {
            local(program, ABC_LOAD, arguments[i]);
        }
        fir_abc_operand(&program->code, ABC_CONSTRUCT_SUPER, count);
        if (program->stack < count + 1U)
        {
            program->stack = count + 1U;
        }
        return 1;
    }
    const FirAbcMember *member = fir_abc_member(ins->text);
    const unsigned operation = (ins->op == O_ABC_INVOKE || ins->op == O_ABC_METHOD) ? FIR_ABC_INVOKE :
        ins->op == O_ABC_SET ? FIR_ABC_WRITE : FIR_ABC_READ;
    const char *operand = fir_abc_reference_name(ins->text, NULL);
    if (!operand)
    {
        return 0;
    }
    const char *separator = strrchr(operand, '.');
    const char *local_name = separator ? separator + 1 : operand;
    if (member && *local_name == FIR_ABC_NATIVE_PREFIX)
    {
        ++local_name; /* Strip the private FIR operand prefix. */
    }
    const unsigned name = member ?
        (fir_abc_allows(member, program->base, operation) ? fir_abc_qname(program, local_name) : 0) :
        fir_abc_member_index(program, ins->text, operation == FIR_ABC_WRITE);
    if (!name)
    {
        return 0;
    }
    FirAbcBuffer *code = &program->code;
    if (ins->op == O_ABC_INVOKE && ins->a >= 0)
    {
        local(program, ABC_LOAD, ins->a);
    }
    else
    {
        fir_abc_byte(code, ABC_THIS);
    }
    if (ins->op == O_ABC_SET)
    {
        local(program, ABC_LOAD, ins->a);
        fir_abc_operand(code, ABC_SET_PROPERTY, name);
    }
    else if (ins->op == O_ABC_INVOKE)
    {
        call_arguments(program, module, ins->b, ABC_CALL_VOID, name);
    }
    else if (ins->op == O_ABC_METHOD)
    {
        call_arguments(program, module, ins->a, ABC_CALL_PROPERTY, name);
    }
    else
    {
        fir_abc_operand(code, ABC_GET_PROPERTY, name);
    }
    return 1;
}


/* EN: Lower a resolved authored method call or bound callback with the same receiver.
 * RU: Выпустить вызов авторского метода или связанный обработчик с тем же получателем. */
static int authored_method(FirAbcProgram *program, const FirModule *module, const FirInstruction *ins)
{
    const unsigned name = fir_abc_member_index(program, ins->text, 0);
    if (!name)
    {
        return 0;
    }
    fir_abc_byte(&program->code, ABC_THIS);
    if (ins->op == O_ABC_BOUND)
    {
        fir_abc_operand(&program->code, ABC_GET_PROPERTY, name);
    }
    else
    {
        call_arguments(program, module, ins->a, ABC_CALL_PROPERTY, name);
    }
    return 1;
}


#include "abc_dynamic.inc"
#include "abc_static.inc"


/* EN: Emit one FIR instruction with an isolated operand stack and locally stored result.
 * RU: Записать инструкцию FIR с отдельным использованием стека и результатом в локальной ячейке. */
static int lower(FirAbcProgram *program, const FirModule *module, const FirInstruction *ins)
{
    FirAbcBuffer *code = &program->code;
    const unsigned arithmetic = binary(ins->op);
    if (arithmetic)
    {
        local(program, ABC_LOAD, ins->a);
        local(program, ABC_LOAD, ins->b);
        fir_abc_byte(code, arithmetic);
    }
    else
    {
        switch (ins->op)
        {
        case O_I32:
        case O_I32_LOCAL:
            integer(program, ins->op == O_I32 ? ins->integer : 0);
            break;
        case O_F64:
        case O_F64_LOCAL:
            real(program, ins->op == O_F64 ? ins->real : 0);
            break;
        case O_BOOL:
        case O_BOOL_LOCAL:
            fir_abc_byte(code, ins->op == O_BOOL && ins->integer ? ABC_TRUE : ABC_FALSE);
            break;
        case O_AS_LOCAL:
            local(program, ABC_LOAD, ins->a);
            break;
        case O_STRING:
            fir_abc_operand(code, ABC_STRING, fir_abc_string(program, ins->text));
            break;
        case O_AS_GLOBAL_GET:
        case O_ABC_ARRAY_LITERAL:
        case O_ABC_OBJECT_LITERAL:
        case O_ABC_HASNEXT2:
        case O_ABC_NEXTNAME:
        case O_ABC_NEXTVALUE:
        case O_AS_CONSTRUCT:
        case O_AS_MEMBER_GET:
        case O_AS_MEMBER_CALL:
        case O_AS_MEMBER_ARGS:
        case O_AS_MEMBER_PUT:
        case O_VALUE_TYPE:
            if (!lower_dynamic(program, module, ins))
            {
                return 0;
            }
            break;
        case O_I32_LOAD:
        case O_F64_LOAD:
        case O_BOOL_LOAD:
        case O_AS_LOAD:
            local(program, ABC_LOAD, ins->a);
            break;
        case O_I32_STORE:
        case O_F64_STORE:
        case O_BOOL_STORE:
        case O_AS_STORE:
            local(program, ABC_LOAD, ins->b);
            local(program, ABC_STORE, ins->a);
            break;
        case O_NUMBER:
        case O_TO_INT:
        case O_BOOL_NOT:
        case O_AS_TO_BOOLEAN:
            local(program, ABC_LOAD, ins->a);
            fir_abc_byte(code, ins->op == O_NUMBER ? ABC_NUMBER : ins->op == O_TO_INT ? ABC_TO_INT :
                         ins->op == O_BOOL_NOT ? ABC_NOT : ABC_BOOL);
            break;
        case O_TRACE:
            fir_abc_operand(code, ABC_FIND_STRICT, FIR_ABC_TRACE_INDEX);
            local(program, ABC_LOAD, ins->a);
            fir_abc_operand(code, ABC_CALL_VOID, FIR_ABC_TRACE_INDEX);
            fir_abc_byte(code, 1);
            break;
        case O_IF:
            local(program, ABC_LOAD, ins->a);
            branch(program, ABC_IF_TRUE, ins->yes);
            branch(program, ABC_JUMP, ins->no);
            break;
        case O_JUMP:
            branch(program, ABC_JUMP, ins->yes);
            break;
        case O_ABC_PARAM:
            if (ins->type != fir_abc_incoming_type(program, (unsigned)ins->integer))
            {
                return 0;
            }
            fir_abc_operand(code, ABC_LOAD, (unsigned)ins->integer);
            break;
        case O_ABC_NULLISH:
            fir_abc_byte(code, !strcmp(ins->text, "null") ? ABC_PUSH_NULL : ABC_UNDEFINED);
            break;
        case O_ABC_AS_TYPE:
        case O_ABC_IS_TYPE:
            local(program, ABC_LOAD, ins->a);
            fir_abc_operand(code, ins->op == O_ABC_IS_TYPE ? ABC_IS_TYPE : ABC_AS_TYPE,
                fir_abc_qname(program, ins->text));
            break;
        case O_ABC_COERCE:
            local(program, ABC_LOAD, ins->a);
            if (!strcmp(ins->text, "String"))
            {
                fir_abc_byte(code, ABC_COERCE_STRING);
            }
            else if (!strcmp(ins->text, "int") || !strcmp(ins->text, "uint"))
            {
                fir_abc_byte(code, *ins->text == 'i' ? ABC_TO_INT : ABC_TO_UINT);
            }
            else
            {
                fir_abc_operand(code, ABC_COERCE, fir_abc_qname(program, ins->text));
            }
            break;
        case O_ABC_CALL:
        case O_ABC_CALL_VOID:
        {
            const unsigned name = fir_abc_qname(program, ins->text);
            fir_abc_operand(code, ABC_FIND_STRICT, name);
            call_arguments(program, module, ins->a, ABC_CALL_LEX, name);
            if (ins->op == O_ABC_CALL_VOID)
            {
                fir_abc_byte(code, ABC_POP);
            }
            break;
        }
        case O_ABC_GET:
        case O_ABC_SET:
        case O_ABC_INVOKE:
            if (!display(program, module, ins))
            {
                return 0;
            }
            break;
        case O_ABC_FUNCTION:
            if (!program->base)
            {
                return 0;
            }
            fir_abc_operand(code, ABC_GET_LEX, fir_abc_qname(program, ins->text));
            break;
        case O_ABC_METHOD:
        case O_ABC_BOUND:
            if (!(ins->op == O_ABC_METHOD && fir_abc_array_result(fir_abc_member(ins->text)) ?
                display(program, module, ins) : authored_method(program, module, ins)))
            {
                return 0;
            }
            break;
        case O_ABC_STATIC_GET:
        case O_ABC_STATIC_SET:
        case O_ABC_STATIC_CALL:
        case O_ABC_STATIC_VOID:
            class_operation(program, module, ins);
            break;
        case O_AS_ARG:
            return 1; /* Compile-time sequence. / Последовательность компилятора. */
        case O_ABC_DEBUG_LOCAL:
            debug_local(program, ins);
            return 1;
        case O_ABC_THROW:
            local(program, ABC_LOAD, ins->a);
            fir_abc_byte(code, ABC_THROW);
            break;
        case O_RETURN:
            if (program->initializing_slot)
            {
                if (ins->a < 0)
                {
                    return 0;
                }
                fir_abc_byte(code, ABC_THIS);
                local(program, ABC_LOAD, ins->a);
                fir_abc_operand(code, ABC_INIT_PROPERTY, program->initializing_slot);
            }
            else if (program->value_result)
            {
                if (ins->a < 0)
                {
                    return 0;
                }
                local(program, ABC_LOAD, ins->a);
                fir_abc_byte(code, ABC_RETURN_VALUE);
            }
            else
            {
                if (ins->a >= 0)
                {
                    return 0;
                }
                fir_abc_byte(code, ABC_RETURN);
            }
            break;
        default:
            return 0;
        }
    }
    if (ins->result >= 0)
    {
        local(program, ABC_STORE, ins->result);
    }
    return 1;
}


/* EN: Resolve the staged displacements. Code size is bounded below the s24 range.
 * RU: Разрешить отложенные переходы. Размер кода ограничен диапазоном s24. */
static void resolve(FirAbcProgram *program)
{
    for (size_t i = 0; i < program->branch_count; ++i)
    {
        const FirAbcBranch *item = &program->branches[i];
        const uint32_t delta = (uint32_t)program->offsets[item->block] - (uint32_t)(item->at + 3);
        for (unsigned byte = 0; byte < 3; ++byte)
        {
            program->code.data[item->at + byte] = (unsigned char)(delta >> (byte * 8));
        }
    }
}


/* EN/RU: See abc_internal.h. / См. abc_internal.h. */
int fir_abc_lower(FirAbcProgram *program, const FirModule *module, char *error, size_t capacity)
{
    program->body_flags = program->rest_parameter ? ABC_METHOD_NEED_REST : 0U;
    if (!program->initializing_slot && (!program->exported || program->class_scope_count))
    {
        if (!program->constructor)
        {
            fir_abc_byte(&program->code, ABC_THIS);
            fir_abc_byte(&program->code, ABC_PUSH_SCOPE);
        }
        else if (!program->explicit_super)
        {
            fir_abc_byte(&program->code, ABC_THIS);
            fir_abc_operand(&program->code, ABC_CONSTRUCT_SUPER, 0);
        }
    }
    if (program->source_file)
    {
        fir_abc_operand(&program->code, ABC_DEBUG_FILE, program->source_file);
    }
    int previous = -1;
    for (int i = 0; i < module->count; ++i)
    {
        const FirInstruction *ins = &module->instructions[i];
        if (ins->removed)
        {
            continue;
        }
        if (ins->block != previous)
        {
            program->offsets[ins->block] = program->code.size;
            previous = ins->block;
        }
        unsigned line = 0;
        const int marked = fir_source_line(module, ins, &line);
        if (marked > 0)
        {
            if (program->source_file)
            {
                fir_abc_operand(&program->code, ABC_DEBUG_LINE, line);
            }
        }
        else if (marked < 0 || !lower(program, module, ins))
        {
            if (error && capacity)
            {
                snprintf(error, capacity, "FIR line %d: operation %u is outside the scalar ABC profile",
                         ins->line, (unsigned)ins->op);
            }
            return 0;
        }
    }
    if (program->code.failed || program->ints.failed || program->doubles.failed ||
        program->strings.failed || program->names.failed || program->spaces.failed)
    {
        if (error && capacity)
        {
            snprintf(error, capacity, "ABC code or constant pools exceed available storage");
        }
        return 0;
    }
    resolve(program);
    return 1;
}
