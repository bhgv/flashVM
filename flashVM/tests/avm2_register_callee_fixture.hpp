/* Copyright (c) 2026 bhgv
 * EN: Assemble real AVM2 methods with configurable nested counter inputs and field effects.
 * RU: Собирать методы AVM2 с изменяемыми границами счётчиков и записями в поля.
 */
#ifndef FLASHVM_TEST_AVM2_REGISTER_CALLEE_FIXTURE_HPP
#define FLASHVM_TEST_AVM2_REGISTER_CALLEE_FIXTURE_HPP

#include "avm2_register_index_fixture.hpp"

namespace
{
/* EN: Distinct counter shapes and proof failures in the in-memory fixture.
 * RU: Формы счётчиков и отказы доказательства в тесте из памяти. */
enum Shape
{
    Down,           /* Positive argument copied into a decrement-to-zero induction slot. */
    Up,             /* Bottom-tested ascending range. */
    Top,            /* Top-tested range using a comparison and a Boolean branch. */
    Nested,         /* Outer and inlined inner counts depend on the same formal bound. */
    Reassigned,     /* The caller overwrites the bound between calls. */
    FarExit         /* Full signed range with a data-dependent early return. */
};


/* EN: Reserve a relative ABC branch and return the displacement position.
 * RU: Зарезервировать относительный переход ABC и вернуть позицию смещения. */
size_t branch(Bytes &code, unsigned char opcode)
{
    code.push_back(opcode);
    const size_t operand = code.size();
    code.resize(operand + 3);
    return operand;
}


/* EN: Link one signed 24-bit displacement from the end of its instruction.
 * RU: Связать знаковое 24-битное смещение от конца команды. */
void link(Bytes &code, size_t operand, size_t target)
{
    const size_t delta = target - operand - 3;
    for (size_t byte = 0; byte < 3; ++byte)
    {
        code[operand + byte] = static_cast<unsigned char>(delta >> (byte * 8));
    }
}


/* EN: Increment the ordinary field on the current rooted receiver.
 * RU: Увеличить обычное поле текущего удерживаемого получателя. */
void add_visit(Bytes &code)
{
    const unsigned char visit[] = {0xd0, 0x2a, 0x66, 5, 0x24, 1, 0xa0, 0x61, 5};
    append(code, visit);
}


/* EN: Build a counter method using the formal range and optional nested call.
 * RU: Собрать метод со счётчиком из формальных аргументов и возможным вложенным вызовом. */
Bytes count_body(Shape shape)
{
    const bool down = shape == Down;
    const bool top = shape != Up && !down;
    const unsigned char init[] = {0xd0, 0x30, static_cast<unsigned char>(down ? 0xd2 : 0xd1), 0xd7};
    Bytes code(init, init + sizeof(init));
    const size_t first_test = top ? branch(code, 0x10) : 0;
    const size_t header = code.size();
    size_t exit = 0;
    if (shape == FarExit)
    {
        const unsigned char enough[] = {0xd0, 0x66, 5, 0x24, 3};
        append(code, enough);
        exit = branch(code, 0x18);
    }
    if (shape == Nested)
    {
        const unsigned char dose[] = {0xd0, 0xd2, 0x4f, 6, 1};
        append(code, dose);
    }
    else
    {
        add_visit(code);
    }
    if (down)
    {
        const unsigned char step[] = {0xc3, 3, 0xd3};
        append(code, step);
        link(code, branch(code, 0x11), header);
    }
    else
    {
        const unsigned char step[] = {0xd3, 0x91, 0x73, 0xd7};
        append(code, step);
        if (top)
        {
            link(code, first_test, code.size());
        }
        code.push_back(0xd3);
        code.push_back(0xd2);
        if (top)
        {
            code.push_back(0xad); /* lessthan; iftrue */
        }
        link(code, branch(code, top ? 0x11 : 0x15), header);
    }
    if (exit)
    {
        link(code, exit, code.size());
    }
    code.push_back(0x47);
    return code;
}


/* EN: Build the inner decrement-to-zero loop with optional line marks for Nested.
 * RU: Собрать внутренний отсчёт до нуля, с необязательными метками строк для Nested. */
Bytes dose_body(bool mapped)
{
    const unsigned char init[] = {0xd1, 0xd6};
    Bytes code;
    if (mapped)
    {
        const unsigned char start[] = {0xf1, 10, 0xf0, 41};
        append(code, start);
    }
    append(code, init);
    const size_t header = code.size();
    add_visit(code);
    if (mapped)
    {
        const unsigned char inner[] = {0xf0, 42};
        append(code, inner);
    }
    const unsigned char step[] = {0xc3, 2, 0xd2};
    append(code, step);
    link(code, branch(code, 0x11), header);
    if (mapped)
    {
        const unsigned char exit[] = {0xf0, 43};
        append(code, exit);
    }
    code.push_back(0x47);
    return code;
}


/* EN: Build the outer hot loop and return the field after all admitted calls.
 * RU: Собрать внешний горячий цикл и вернуть поле после всех вызовов. */
Bytes run_body(Shape shape, unsigned long outer)
{
    const unsigned char init[] = {0xd0, 0x24, 0, 0x61, 5, 0x24, 0, 0xd7};
    Bytes code(init, init + sizeof(init));
    const unsigned char call[] = {0xd0, 0xd1, 0xd2, 0x4f, 7, 2};
    append(code, call);
    if (shape == Reassigned)
    {
        const unsigned char rewrite[] = {0xc2, 2};
        append(code, rewrite);
    }
    const unsigned char step[] = {0xc2, 3, 0xd3};
    append(code, step);
    repeat(code, sizeof(init), outer);
    const unsigned char result[] = {0xd0, 0x66, 5, 0x48};
    append(code, result);
    return code;
}


/* EN: Emit an ABC double using its little-endian bit representation.
 * RU: Выпустить число ABC double в формате little-endian. */
void number(Bytes &abc, double value)
{
    uint64_t bits;
    std::memcpy(&bits, &value, sizeof(bits));
    for (size_t byte = 0; byte < 8; ++byte)
    {
        abc.push_back(static_cast<unsigned char>(bits >> (byte * 8)));
    }
}


/* EN: Assemble, warm and sample a Counter movie with actual arguments and optional source marks.
 * RU: Собрать, прогреть и замерить фильм Counter с настоящими аргументами и необязательной разметкой строк. */
Bytes program(Shape shape, double initial, double limit, unsigned long outer, size_t batches, bool mapped = false)
{
    const unsigned char pools[] = {16, 0, 46, 0, 0, 0, 3};
    Bytes abc(pools, pools + sizeof(pools));
    number(abc, initial);
    number(abc, limit);
    const char *names[] = {"Object", "Counter", "trace", "Number", "value", "dose", "count", "run", "start", "Counter.as"};
    u30(abc, sizeof(names) / sizeof(*names) + 1);
    for (size_t i = 0; i < sizeof(names) / sizeof(*names); ++i)
    {
        string(abc, names[i]);
    }
    const unsigned char spaces[] = {2, 0x16, 0, 1, 9};
    append(abc, spaces);
    for (unsigned char i = 1; i < 9; ++i)
    {
        const unsigned char qname[] = {7, 1, i};
        append(abc, qname);
    }
    const unsigned char methods[] = {
        6, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        1, 0, 4, 0, 0, 2, 0, 4, 4, 0, 0, 2, 4, 4, 4, 0, 0
    };
    append(abc, methods);
    const unsigned char traits[] = {
        0, 1, 2, 1, 1, 0, 2, 4,
        5, 0, 1, 4, 0,
        6, 1, 0, 3, 7, 1, 0, 4, 8, 1, 0, 5,
        1, 0, 1, 0, 1, 2, 4, 1, 0,
        6
    };
    append(abc, traits);
    const unsigned char make[] = {0xd0, 0x30, 0xd0, 0x60, 1, 0x2a, 0x30, 0x58, 0, 0x1d, 0x68, 2,
                                  0x60, 2, 0x42, 0, 0xd5};
    Bytes entry(make, make + sizeof(make));
    const unsigned char call[] = {0xd1, 0x2f, 1, 0x2f, 2, 0x46, 8, 2};
    if (batches)
    {
        append(entry, call);
        const unsigned char timing[] = {0x29, 0x5d, 3, 0x2c, 9, 0x4f, 3, 1};
        append(entry, timing);
        for (size_t i = 1; i < batches; ++i)
        {
            append(entry, call);
            entry.push_back(0x29);
        }
    }
    const unsigned char trace[] = {0x5d, 3};
    const unsigned char done[] = {0x4f, 3, 1, 0x47};
    append(entry, trace);
    append(entry, call);
    append(entry, done);
    body(abc, 0, 4, 2, 0, 2, &entry[0], entry.size());

    const unsigned char empty[] = {0x47};
    const unsigned char ctor[] = {0xd0, 0x49, 0, 0x47};
    body(abc, 1, 0, 1, 2, 2, empty, sizeof(empty));
    body(abc, 2, 1, 1, 3, 3, ctor, sizeof(ctor));
    const Bytes dose = dose_body(mapped);
    const Bytes count = count_body(shape);
    const Bytes run = run_body(shape, outer);
    body(abc, 3, 3, 3, 3, 3, &dose[0], dose.size());
    body(abc, 4, 3, 4, 3, 4, &count[0], count.size());
    body(abc, 5, 3, 4, 3, 3, &run[0], run.size());
    return movie(abc, 0, false, 10);
}


}
#endif
