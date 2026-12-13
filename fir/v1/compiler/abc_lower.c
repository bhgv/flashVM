/* Copyright (c) 2026 bhgv
 * EN: Emit ABC for scalar FIR SSA values and verified control flow.
 * RU: Генерировать ABC для скалярных SSA-значений и проверенного потока FIR.
 */
#include "abc_internal.h"
#include "fir_abc_names.h"
#include "source_line.h"
#include <string.h>


/* EN: ABC 46.16 instructions used by the scalar lowering.
 * RU: Инструкции ABC 46.16 для скалярного понижения. */
enum
{
    ABC_JUMP = 0x10,         /* Relative branch. / Переход. */
    ABC_IF_TRUE = 0x11,      /* Branch on Boolean true. / Ветка при true. */
    ABC_UNDEFINED = 0x21,    /* Uninitialized dynamic value. / Значение undefined. */
    ABC_FALSE = 0x27,        /* Logical false. / Логическое false. */
    ABC_TRUE = 0x26,         /* Logical true. / Логическое true. */
    ABC_STRING = 0x2c,       /* Counted string pool entry. / Строка из пула. */
    ABC_INT = 0x2d,          /* Signed integer pool entry. / Целое из пула. */
    ABC_DOUBLE = 0x2f,       /* Double pool entry. / Вещественное из пула. */
    ABC_PUSH_SCOPE = 0x30,   /* Publish the script receiver scope. / Опубликовать область скрипта. */
    ABC_RETURN = 0x47,       /* Return from the script. / Выйти из скрипта. */
    ABC_RETURN_VALUE = 0x48,/* Return a stack value. / Вернуть значение. */
    ABC_CALL_LEX = 0x4c,     /* Invoke a package function. / Вызвать функцию пакета. */
    ABC_CALL_VOID = 0x4f,    /* Invoke a property and discard the result. / Вызвать свойство. */
    ABC_FIND_STRICT = 0x5d, /* Resolve a package definition. / Найти определение пакета. */
    ABC_LOAD = 0x62,         /* Read local. / Прочитать локальную ячейку. */
    ABC_STORE = 0x63,        /* Write local. / Записать локальную ячейку. */
    ABC_TO_INT = 0x73,       /* Normalize to signed32. / Нормализовать до signed32. */
    ABC_NUMBER = 0x75,       /* Convert to Number. / Привести к Number. */
    ABC_BOOL = 0x76,         /* Convert to Boolean. / Привести к Boolean. */
    ABC_NOT = 0x96,          /* Boolean negation. / Логическое отрицание. */
    ABC_ADD = 0xa0,          /* Add or concatenate. / Сложить или соединить строки. */
    ABC_SUB = 0xa1,          /* Subtract. / Вычесть. */
    ABC_MUL = 0xa2,          /* Multiply. / Умножить. */
    ABC_DIV = 0xa3,          /* Divide. / Разделить. */
    ABC_REMAINDER = 0xa4,    /* Number remainder. / Остаток Number. */
    ABC_SHIFT_LEFT = 0xa5,   /* Masked left shift. / Сдвиг влево с маской. */
    ABC_SHIFT_RIGHT = 0xa6,  /* Masked signed right shift. / Знаковый сдвиг вправо. */
    ABC_SHIFT_UNSIGNED = 0xa7, /* Masked unsigned shift. / Беззнаковый сдвиг. */
    ABC_AND = 0xa8,          /* Intersection of signed32 operands. / Пересечение signed32. */
    ABC_OR = 0xa9,           /* Union of signed32 operands. / Объединение signed32. */
    ABC_XOR = 0xaa,          /* Exclusive-or of signed32 operands. / Исключающее ИЛИ signed32. */
    ABC_LOOSE_EQUAL = 0xab,  /* Compare scalars with coercion. / Сравнить скаляры с приведением. */
    ABC_EQUAL = 0xac,        /* Compare without conversion. / Сравнить без приведения. */
    ABC_LESS = 0xad,         /* Numeric less-than. / Сравнение меньше. */
    ABC_LESS_EQUAL = 0xae,   /* Ordered <=. / Упорядоченное <=. */
    ABC_GREATER = 0xaf,      /* Ordered >. / Упорядоченное >. */
    ABC_GREATER_EQUAL = 0xb0,/* Ordered >=. / Упорядоченное >=. */
    ABC_INT_ADD = 0xc5,      /* Signed32 wrapping add. / Сложение signed32. */
    ABC_INT_SUB = 0xc6,      /* Signed32 wrapping subtract. / Вычитание signed32. */
    ABC_INT_MUL = 0xc7,      /* Signed32 wrapping multiply. / Умножение signed32. */
    ABC_GLOBAL = 0xd0,       /* Read local zero. / Прочитать локальную ячейку 0. */
    ABC_DEBUG_LINE = 0xf0,   /* Statement's authored line. / Строка исходного оператора. */
    ABC_DEBUG_FILE = 0xf1    /* Source filename. / Имя исходника. */
};


/* EN: Emit an opcode with a U30 operand. / RU: Записать операцию с операндом U30. */
static void operand(FirAbcBuffer *code, unsigned op, unsigned value)
{
    fir_abc_byte(code, op);
    fir_abc_uint(code, value);
}


/* EN: Map an SSA identity to its local slot after the script receiver.
 * RU: Сопоставить SSA-значение локальной ячейке после получателя скрипта. */
static void local(FirAbcProgram *program, unsigned op, int index)
{
    operand(&program->code, op, (unsigned)index + 1 + program->parameters);
}


/* EN: Add a signed pool constant and emit its read.
 * RU: Добавить знаковую константу в пул и прочитать её. */
static void integer(FirAbcProgram *program, int32_t value)
{
    fir_abc_uint(&program->ints, (uint32_t)value);
    operand(&program->code, ABC_INT, ++program->int_count);
}


/* EN: Add a binary64 constant in little-endian order and emit its read.
 * RU: Добавить константу binary64 в порядке little-endian и прочитать её. */
static void real(FirAbcProgram *program, double value)
{
    uint64_t bits;
    memcpy(&bits, &value, sizeof(bits));
    for (unsigned i = 0; i < 8; ++i)
    {
        fir_abc_byte(&program->doubles, (unsigned)(bits >> (i * 8)));
    }
    operand(&program->code, ABC_DOUBLE, ++program->double_count);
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
    default: return 0;
    }
}


/* EN: Emit one call after the FIR arguments have evaluated. Only the
 * stack order and lexical receiver are determined here.
 * RU: Выпустить вызов после вычисления аргументов в FIR. Здесь задаются
 * только порядок стека и лексический получатель. */
static void call(FirAbcProgram *program, const FirModule *module, const FirInstruction *ins)
{
    int arguments[FIR_AS_ARGUMENTS];
    const unsigned count = fir_abc_arguments(module, ins->a, arguments);
    const unsigned name = fir_abc_qname(program, ins->text);
    operand(&program->code, ABC_FIND_STRICT, name);
    for (unsigned i = 0; i < count; ++i)
    {
        local(program, ABC_LOAD, arguments[i]);
    }
    operand(&program->code, ABC_CALL_LEX, name);
    fir_abc_uint(&program->code, count);
    if (program->stack < count + 1)
    {
        program->stack = count + 1;
    }
}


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
            fir_abc_byte(code, ABC_UNDEFINED);
            break;
        case O_STRING:
            operand(code, ABC_STRING, fir_abc_string(program, ins->text));
            break;
        case O_COPY:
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
            operand(code, ABC_FIND_STRICT, FIR_ABC_TRACE_INDEX);
            local(program, ABC_LOAD, ins->a);
            operand(code, ABC_CALL_VOID, FIR_ABC_TRACE_INDEX);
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
            if ((unsigned)ins->integer > program->parameters)
            {
                return 0;
            }
            operand(code, ABC_LOAD, (unsigned)ins->integer);
            break;
        case O_ABC_CALL:
            call(program, module, ins);
            break;
        case O_AS_ARG:
            return 1; /* Compile-time sequence. / Последовательность компилятора. */
        case O_RETURN:
            if (program->exported)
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
    if (!program->exported)
    {
        fir_abc_byte(&program->code, ABC_GLOBAL);
        fir_abc_byte(&program->code, ABC_PUSH_SCOPE);
    }
    if (program->source_file)
    {
        operand(&program->code, ABC_DEBUG_FILE, program->source_file);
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
                operand(&program->code, ABC_DEBUG_LINE, line);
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
