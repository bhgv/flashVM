/* Copyright (c) 2026 bhgv
 * EN: Check scalar ABC results and branches from SWF 9 and 10 in both execution modes.
 * RU: Проверить скалярные операции ABC и переходы из SWF 9 и 10 в обоих режимах.
 */
#include "avm2_fixture.hpp"
#include "flashvm/execution_mode.h"
#include <cstdio>

namespace
{
using namespace avm2_test;

const unsigned char trace_receiver[] = {0x5d, 1}; /* findpropstrict trace. */
const unsigned char trace_call[] = {0x4f, 1, 1};   /* callpropvoid trace, 1. */


/* EN: One scalar expression encoded independently of the VM's opcode definitions.
 * RU: Одно скалярное выражение, записанное независимо от кодов инструкций VM. */
struct ScalarCase
{
    const char *expression; /* ABC bytes including the scalar opcode. */
    size_t size;            /* Byte count, including embedded zeroes. */
    const char *expected;   /* Bytes passed to the trace sink. */
    size_t length;          /* Expected byte count. */
};

#define SCALAR(code, result) {code, sizeof(code) - 1, result, sizeof(result) - 1} /* Count both byte spans. */

const ScalarCase scalars[] = { /* Expected results in the emitted trace order. */
    SCALAR("\x24\x09\x24\x02\xa3", "4.5"),
    SCALAR("\x24\xff\x24\x00\xa3", "-Infinity"),
    SCALAR("\x24\x00\x24\x00\xa3", "NaN"),
    SCALAR("\x24\xf7\x24\x04\xa4", "-1"),
    SCALAR("\x24\x05\x24\x00\xa4", "NaN"),
    SCALAR("\x24\x05\x24\x05\x24\x00\xa3\xa4", "5"),
    SCALAR("\x26\x24\x02\xa0", "3"),
    SCALAR("\x20\x24\x05\xa1", "-5"),
    SCALAR("\x2c\x03\x24\x03\xa2", "6"),
    SCALAR("\x2c\x02\x24\x03\xa0", "a\0b3"),
    SCALAR("\x21\x2c\x02\xa0", "undefineda\0b"),
    SCALAR("\x2c\x02\x2c\x04\xad", "true"),
    SCALAR("\x2c\x02\x2c\x04\xab", "false"),
    SCALAR("\x2c\x02\x2c\x02\xac", "true"),
    SCALAR("\x2c\x05\x24\x02\x24\x02\xa1\xab", "false"),
    SCALAR("\x2c\x03\x24\x02\xab", "true"),
    SCALAR("\x2c\x03\x24\x02\xac", "false"),
    SCALAR("\x26\x24\x01\xab", "true"),
    SCALAR("\x20\x21\xab", "true"),
    SCALAR("\x20\x21\xac", "false"),
    SCALAR("\x28\x28\xab", "false"),
    SCALAR("\x28\x28\xac", "false"),
    SCALAR("\x28\x24\x02\xae", "false"),
    SCALAR("\x24\x03\x24\x02\xaf", "true"),
    SCALAR("\x24\x02\x24\x02\xb0", "true"),
    SCALAR("\x24\x01\x24\x3f\xa5", "-2147483648"),
    SCALAR("\x24\xf8\x24\x21\xa6", "-4"),
    SCALAR("\x24\xff\x24\x00\xa7", "4294967295"),
    SCALAR("\x24\xff\x24\x01\xa7", "2147483647"),
    SCALAR("\x24\x06\x24\x03\xa8", "2"),
    SCALAR("\x24\x06\x24\x03\xa9", "7"),
    SCALAR("\x24\x06\x24\x03\xaa", "5"),
    SCALAR("\x24\x00\x97", "-1"),
    SCALAR("\x24\x03\x90", "-3"),
    SCALAR("\x26\x91", "2"),
    SCALAR("\x24\x03\x93", "2"),
    SCALAR("\x24\x01\x24\x1f\xa5\xc4", "-2147483648"),
    SCALAR("\x24\x01\x24\x1f\xa5\xc1", "2147483647"),
    SCALAR("\x24\x01\x24\x1f\xa5\xc1\xc0", "-2147483648"),
    SCALAR("\x24\x01\x24\x1f\xa5\xc1\x24\x01\xc5", "-2147483648"),
    SCALAR("\x24\x01\x24\x1f\xa5\x24\x01\xc6", "2147483647"),
    SCALAR("\x24\x01\x24\x1e\xa5\x24\x04\xc7", "0"),
    SCALAR("\x2c\x03\xd5\x92\x01\xd1", "3"),
    SCALAR("\x24\x02\xd5\x94\x01\xd1", "1"),
    SCALAR("\x24\x01\x24\x1f\xa5\xc1\xd5\xc2\x01\xd1", "-2147483648"),
    SCALAR("\x24\x01\x24\x1f\xa5\xd5\xc3\x01\xd1", "2147483647"),
    SCALAR("\x55\x00\x2a\xab", "true"),
    SCALAR("\x55\x00\x55\x00\xac", "false"),
    SCALAR("\x55\x00\x20\xab", "false")
};
#undef SCALAR


/* EN: Give the branch opcode two numeric cases, one for each successor.
 * RU: Задать для перехода два набора чисел, по одному для каждого преемника. */
struct BranchCase
{
    unsigned char opcode;       /* ABC opcode. */
    unsigned char taken_left;   /* Left byte literal that causes a jump. */
    unsigned char taken_right;  /* Right byte literal that causes a jump. */
    unsigned char next_left;    /* Left byte literal that falls through. */
    unsigned char next_right;   /* Right byte literal that falls through. */
    bool unordered;             /* Whether a NaN comparison takes the jump. */
};

const BranchCase branches[] = { /* AVM2 binary S24 conditions. */
    {0x0c, 2, 2, 1, 2, true},
    {0x0d, 3, 2, 2, 2, true},
    {0x0e, 2, 2, 3, 2, true},
    {0x0f, 1, 2, 2, 2, true},
    {0x13, 2, 2, 1, 2, false},
    {0x14, 1, 2, 2, 2, true},
    {0x15, 1, 2, 2, 2, false},
    {0x16, 2, 2, 3, 2, false},
    {0x17, 3, 2, 2, 2, false},
    {0x18, 2, 2, 1, 2, false},
    {0x19, 2, 2, 1, 2, false},
    {0x1a, 1, 2, 2, 2, true}
};


/* EN: Wrap a single untyped initializer with a public trace binding in SWF 9.
 * RU: Собрать SWF 9 с одним нетипизированным инициализатором и публичным trace. */
Bytes image(const Bytes &code)
{
    const unsigned char prefix[] = {
        16, 0, 46, 0, 0, 0, 0,
        6, 5, 't', 'r', 'a', 'c', 'e', 3, 'a', 0, 'b', 1, '2', 3, 'a', 0, 'c', 3, '2', 0, '3',
        2, 0x16, 0, 2, 1, 1, 2, 0x09, 1, 1,
        1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1
    };
    Bytes abc(prefix, prefix + sizeof(prefix));
    body(abc, 0, 4, 2, 0, 1, &code[0], code.size());
    return movie(abc, 0);
}


/* EN: Append a branch of the given opcode, tracing true at its target and false
 * on fall-through. For unordered input, supply NaN in place of left.
 * RU: Добавить переход opcode с выводом true в цели и false при продолжении.
 * Для unordered подставить NaN вместо left. */
void append_branch(Bytes &code, unsigned char opcode, unsigned char left, unsigned char right, bool unordered)
{
    code.insert(code.end(), trace_receiver, trace_receiver + sizeof(trace_receiver));
    if (unordered)
    {
        code.push_back(0x28); /* pushnan */
    }
    else
    {
        code.push_back(0x24); /* pushbyte */
        code.push_back(left);
    }
    const unsigned char check[] = {
        0x24, right, opcode, 5, 0, 0, /* Branch to pushtrue. */
        0x27, 0x10, 1, 0, 0,        /* pushfalse and jump over pushtrue. */
        0x26                        /* pushtrue */
    };
    code.insert(code.end(), check, check + sizeof(check));
    code.insert(code.end(), trace_call, trace_call + sizeof(trace_call));
}


/* EN: Assemble the test initializer and its trace oracle, including a backward edge.
 * RU: Собрать инициализатор и ожидаемый вывод, включая обратный переход. */
Bytes program(std::vector<std::string> &expected)
{
    const unsigned char scope[] = {0xd0, 0x30};
    Bytes code(scope, scope + sizeof(scope));
    for (size_t i = 0; i < sizeof(scalars) / sizeof(scalars[0]); ++i)
    {
        const ScalarCase &test = scalars[i];
        code.insert(code.end(), trace_receiver, trace_receiver + sizeof(trace_receiver));
        code.insert(code.end(), test.expression, test.expression + test.size);
        code.insert(code.end(), trace_call, trace_call + sizeof(trace_call));
        expected.push_back(std::string(test.expected, test.length));
    }
    for (size_t i = 0; i < sizeof(branches) / sizeof(branches[0]); ++i)
    {
        const BranchCase &test = branches[i];
        append_branch(code, test.opcode, test.taken_left, test.taken_right, false);
        append_branch(code, test.opcode, test.next_left, test.next_right, false);
        append_branch(code, test.opcode, 0, test.taken_right, true);
        expected.push_back("true");
        expected.push_back("false");
        expected.push_back(test.unordered ? "true" : "false");
    }
    const unsigned char loop[] = {
        0x24, 0, 0xd5,                     /* Start local1 at zero. */
        0xc2, 1, 0xd1, 0x24, 3,           /* Increment it and compare with three. */
        0x15, 0xf7, 0xff, 0xff,            /* iflt back to inclocal_i. */
        0x5d, 1, 0xd1, 0x4f, 1, 1, 0x47   /* Trace the final value and return. */
    };
    code.insert(code.end(), loop, loop + sizeof(loop));
    expected.push_back("3");
    return image(code);
}


/* EN: Inspect malformed branches and local operands before execution.
 * RU: Проверить, что SWF с неверными переходами и номерами локальных переменных отклоняется. */
bool rejects_invalid(unsigned char version)
{
    const ScalarCase invalid[] = {
        {"\x24\x01\x13\x00\x00\x00\x47", 7, 0, 0}, /* Underflow. */
        {"\x24\x01\x24\x01\x15\x01\x00\x00\x24\x00\x29\x47", 12, 0, 0}, /* Mid-instruction. */
        {"\x24\x01\x24\x01\x15\x02\x00\x00\x24\x00\x47", 11, 0, 0}, /* Inconsistent depth. */
        {"\x24\x01\x24\x01\x15\x01\x00\x00\x47", 9, 0, 0}, /* Outside the method. */
        {"\xc2\x02\x47", 3, 0, 0}, /* Unknown local. */
        {"\x24\x01\x24\x01\x15\x00\x00", 7, 0, 0} /* Incomplete S24. */
    };
    for (size_t i = 0; i < sizeof(invalid) / sizeof(invalid[0]); ++i)
    {
        const ScalarCase &test = invalid[i];
        Bytes swf = image(Bytes(test.expression, test.expression + test.size));
        swf[3] = version;
        FVM_SWFInfo info;
        info.struct_size = sizeof(info);
        if (fvm_swf_inspect(&swf[0], swf.size(), &info) != FVM_INVALID_ARGUMENT)
        {
            std::fprintf(stderr, "Invalid scalar ABC case %lu was not rejected\n", static_cast<unsigned long>(i));
            return false;
        }
    }
    return true;
}


/* EN: Check every trace in the requested mode and verify actual machine-code entry when available.
 * RU: Проверить каждую строку в заданном режиме и подтвердить вход в машинный код при наличии JIT. */
bool execute(FVM_ExecutionMode mode, const Bytes &swf, const std::vector<std::string> &expected)
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return false;
    }
    Trace output;
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    const bool native = mode == FVM_EXECUTION_JIT && fvm_jit_available();
    const bool ran = fvm_context_create(runtime, &context) == FVM_OK &&
        fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        first_frame(swf, output, context) == FVM_OK &&
        fvm_execution_get_stats(context, &stats) == FVM_OK;
    fvm_context_destroy(context);
    fvm_runtime_destroy(runtime);
    if (!ran || (native ? stats.native_entries != 1 || stats.fallbacks != 0 : stats.interpreter_entries != 1) ||
        output.lines.size() != expected.size())
    {
        std::fprintf(stderr, "Scalar ABC run failed in mode %d with %lu trace values\n",
                     mode, static_cast<unsigned long>(output.lines.size()));
        return false;
    }
    for (size_t i = 0; i < expected.size(); ++i)
    {
        if (output.lines[i] != expected[i])
        {
            std::fprintf(stderr, "Scalar ABC value %lu in mode %d is '%s', expected '%s'\n",
                         static_cast<unsigned long>(i), mode, output.lines[i].c_str(), expected[i].c_str());
            return false;
        }
    }
    return true;
}
}


/* EN: Validate scalar ABC in both execution modes. Return nonzero on any failure.
 * RU: Проверить скалярный ABC в обоих режимах. При ошибке вернуть ненулевой код. */
int main()
{
    std::vector<std::string> expected;
    Bytes swf = program(expected);
    for (unsigned char version = 9; version <= 10; ++version)
    {
        swf[3] = version;
        FVM_SWFInfo info;
        info.struct_size = sizeof(info);
        if (fvm_swf_inspect(&swf[0], swf.size(), &info) != FVM_OK || info.version != version ||
            !rejects_invalid(version) || !execute(FVM_EXECUTION_INTERPRETER, swf, expected) ||
            !execute(FVM_EXECUTION_JIT, swf, expected))
        {
            return 1;
        }
    }
    const unsigned char future[] = {11, 13, 24, 255};
    for (size_t i = 0; i < sizeof(future); ++i)
    {
        swf[3] = future[i];
        FVM_SWFInfo info;
        info.struct_size = sizeof(info);
        if (fvm_swf_inspect(&swf[0], swf.size(), &info) != FVM_UNSUPPORTED)
        {
            return 1;
        }
    }
    std::printf("PASS %lu scalar ABC values per SWF 9/10, six invalid cases each, four unsupported versions%s\n",
                static_cast<unsigned long>(expected.size()),
                fvm_jit_available() ? " in the interpreter and native code" : " with interpreter fallback");
    return 0;
}
