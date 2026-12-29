/* Copyright (c) 2026 bhgv
 * EN: Exercise nested AVM2 calls that pass and return rooted strings and objects.
 * RU: Проверить вложенные вызовы AVM2 с передачей и возвратом удерживаемых строк и объектов.
 */
#include "avm2_register_index_fixture.hpp"

namespace
{
enum Kind
{
    Length, Character, Object, Conditional, Unicode, Null, StringIndex, Early, Joined, ConditionalStore,
    NestedBranch, BothBranches, MissingLocal, CountDown, CountUp, CountTop, CounterRewrite, CycleStore
};


/* EN: These cases pass the current iteration to a branching reader.
 * RU: Эти сценарии передают номер итерации в метод с ветвлением. */
bool branched(Kind kind)
{
    return kind >= Early;
}


/* EN: Patch a relative ABC jump using the distance from the end of its instruction.
 * RU: Записать смещение перехода от конца команды ABC. */
void target(Bytes &code, size_t operand, size_t destination)
{
    const size_t distance = destination - operand - 3;
    for (size_t byte = 0; byte < 3; ++byte)
    {
        code[operand + byte] = static_cast<unsigned char>(distance >> (8 * byte));
    }
}


/* EN: Choose between early returns, a joined local and a conditional field store.
 * RU: Выбрать ранние возвраты, слияние локального значения либо условную запись поля. */
Bytes choice(Kind kind)
{
    const unsigned char test[] = {0xd0, 0x30, 0xd2, 0x24, 1, 0xa8, 0x12, 0, 0, 0};
    Bytes code(test, test + sizeof(test));
    const size_t even = code.size() - 3;
    if (kind == ConditionalStore)
    {
        const unsigned char store[] = {0xd0, 0x2a, 0x66, 6, 0x24, 2, 0xa0, 0x61, 6};
        append(code, store);
        target(code, even, code.size());
        const unsigned char result[] = {0xd0, 0x66, 6, 0x48};
        append(code, result);
        return code;
    }
    const unsigned char nested[] = {0xd0, 0xd1, 0xd2, 0x46, 7, 2, 0x66, 6};
    append(code, nested);
    if (kind == Early)
    {
        code.push_back(0x48);
        target(code, even, code.size());
        const unsigned char result[] = {0x24, 3, 0x48};
        append(code, result);
    }
    else
    {
        const unsigned char save[] = {0xd7, 0x10, 0, 0, 0};
        append(code, save);
        const size_t join = code.size() - 3;
        target(code, even, code.size());
        if (kind != MissingLocal)
        {
            const unsigned char other[] = {0x24, 3, 0xd7};
            append(code, other);
        }
        target(code, join, code.size());
        const unsigned char result[] = {0xd3, 0x48};
        append(code, result);
    }
    return code;
}


/* EN: Sum a caller argument and an object field inside a bounded callee loop.
 * RU: Суммировать аргумент вызывающего метода и поле объекта в ограниченном внутреннем цикле. */
Bytes inner_loop(Kind kind)
{
    const bool down = kind != CountUp && kind != CountTop;
    const unsigned char init[] = {0xd0, 0x30, 0x24, 0, 0x63, 4, 0x24,
        static_cast<unsigned char>(down ? 8 : (kind == CountTop ? 0 : 0xfc)), 0xd7};
    Bytes code(init, init + sizeof(init));
    if (kind == CountTop)
    {
        const unsigned char jump_to_test[] = {0x10, 0, 0, 0};
        append(code, jump_to_test);
    }
    const size_t header = code.size();
    if (kind == CycleStore)
    {
        const unsigned char escape[] = {0xd3, 0x24, 5, 0x13, 0, 0, 0,
            0xd0, 0x2a, 0x66, 6, 0x24, 1, 0xa0, 0x61, 6};
        append(code, escape);
    }
    else
    {
        const unsigned char sum[] = {0x62, 4, 0xd2, 0xd1, 0x66, 6, 0xa0, 0xa0, 0x63, 4};
        append(code, sum);
    }
    if (kind == CounterRewrite)
    {
        const unsigned char extra[] = {0xc3, 3};
        append(code, extra);
    }
    code.push_back(down ? 0xc3 : 0xc2);
    code.push_back(3);
    if (kind == CountTop)
    {
        target(code, header - 3, code.size());
    }
    code.push_back(0xd3);
    if (!down)
    {
        code.push_back(0x24);
        code.push_back(kind == CountTop ? 7 : 4);
    }
    code.push_back(down ? 0x11 : (kind == CountTop ? 0x16 : 0x15));
    const unsigned char edge[] = {0, 0, 0};
    append(code, edge);
    target(code, code.size() - 3, header);
    if (kind == CycleStore)
    {
        target(code, header + 4, code.size());
        const unsigned char result[] = {0xd0, 0x66, 6, 0x48};
        append(code, result);
    }
    else
    {
        const unsigned char result[] = {0x62, 4, 0x48};
        append(code, result);
    }
    return code;
}

/* EN: Sum reads made by nested calls. Conditional skips the read on even indices.
 * RU: Суммировать результаты вложенных вызовов. Conditional пропускает чётные индексы. */
Bytes counted(Kind kind, unsigned long count)
{
    if (kind == StringIndex)
    {
        const unsigned char init[] = {0x24, 0, 0xd7, 0x24, 0, 0x63, 4};
        Bytes code(init, init + sizeof(init));
        const unsigned char step[] = {0xd3, 0xd1, 0xd2, 0x46, 11, 1, 0xa0, 0xd7, 0xc2, 4, 0x62, 4};
        append(code, step);
        repeat(code, sizeof(init), count);
        const unsigned char result[] = {0xd3, 0x48};
        append(code, result);
        return code;
    }
    const unsigned char init[] = {0x24, 0, 0xd6, 0x24, 0, 0xd7};
    Bytes code(init, init + sizeof(init));
    const unsigned char sum[] = {0xd2, 0xd0, 0xd1, 0x46, 8, 1, 0xa0, 0xd6};
    const size_t skip_pc = code.size();
    if (kind == Conditional || kind == BothBranches)
    {
        const unsigned char skip[] = {0xd3, 0x24, 1, 0xa8, 0x12, 0, 0, 0};
        append(code, skip);
    }
    if (branched(kind))
    {
        const unsigned char read[] = {0xd2, 0xd0, 0xd1, 0xd3, 0x46, 8, 2, 0xa0, 0xd6};
        append(code, read);
    }
    else
    {
        append(code, sum);
    }
    if (kind == Conditional || kind == BothBranches)
    {
        target(code, skip_pc + 5, code.size());
    }
    const unsigned char step[] = {0xc2, 3, 0xd3};
    append(code, step);
    repeat(code, sizeof(init), count);
    const unsigned char result[] = {0xd2, 0x48};
    append(code, result);
    return code;
}


/* EN: Build one class with identity(value), read(value) and a hot caller.
 * RU: Собрать класс с identity(value), read(value) и горячим вызывающим методом. */
Bytes program(Kind kind, unsigned long count, unsigned long rounds)
{
    const bool text = kind == Length || kind == Character || kind == Unicode || kind == Null || kind == StringIndex;
    const unsigned char arg = text ? 4 : 2;
    const unsigned char pools[] = {16, 0, 46, 0, 0, 0, 0, 15};
    Bytes abc(pools, pools + sizeof(pools));
    const char *names[] = {"Object", "Counter", "trace", "String", "Number", "value", "identity",
                           "read", "run", "length", "charCodeAt", "start",
                           kind == Unicode ? "a\xf0\x9f\x8c\x84" : "abcd", "1"};
    for (size_t i = 0; i < sizeof(names) / sizeof(*names); ++i)
    {
        string(abc, names[i]);
    }
    const unsigned char spaces[] = {2, 0x16, 0, 1, 12};
    append(abc, spaces);
    for (unsigned char i = 1; i < 12; ++i)
    {
        const unsigned char qname[] = {7, 1, i};
        append(abc, qname);
    }
    const unsigned char traits[] = {
        6, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 /* script, cinit, ctor */
    };
    append(abc, traits);
    const unsigned char unary[] = {1, arg, arg, 0, 0, 1, 5, arg, 0, 0};
    const unsigned char binary[] = {2, arg, arg, 5, 0, 0, 2, 5, arg, 5, 0, 0};
    if (branched(kind))
    {
        append(abc, binary);
    }
    else
    {
        append(abc, unary);
    }
    const unsigned char run[] = {1, 5, arg, 0, 0};
    const unsigned char indexed[] = {2, 5, 4, 4, 0, 0};
    if (kind == StringIndex)
    {
        append(abc, indexed);
    }
    else
    {
        append(abc, run);
    }
    const unsigned char classes[] = {
        0, 1, 2, 1, 1, 0, 2, 4,
        6, 0, 1, 5, 0,
        7, 1, 0, 3, 8, 1, 0, 4, 9, 1, 0, 5,
        1, 0, 1, 0, 1, 2, 4, 1, 0,
        6
    };
    append(abc, classes);
    const unsigned char make[] = {0xd0, 0x30, 0xd0, 0x60, 1, 0x2a, 0x30, 0x58, 0, 0x1d, 0x68, 2,
                                  0x60, 2, 0x42, 0, 0xd5};
    Bytes entry(make, make + sizeof(make));
    if (text)
    {
        if (kind == Null)
        {
            entry.push_back(0x20);
        }
        else
        {
            const unsigned char literal[] = {0x2c, 13};
            append(entry, literal);
        }
    }
    else
    {
        const unsigned char other[] = {0x60, 2, 0x42, 0};
        append(entry, other);
    }
    entry.push_back(0xd6);
    const unsigned char call[] = {0xd1, 0xd2, 0x46, 9, 1};
    if (rounds)
    {
        append(entry, call);
        const unsigned char timing[] = {0x29, 0x5d, 3, 0x2c, 12, 0x4f, 3, 1};
        append(entry, timing);
        for (size_t i = 1; i < rounds; ++i)
        {
            append(entry, call);
            entry.push_back(0x29);
        }
    }
    const unsigned char trace[] = {0x5d, 3};
    const unsigned char done[] = {0x4f, 3, 1, 0x47};
    append(entry, trace);
    if (kind == StringIndex)
    {
        const unsigned char indexed_call[] = {0xd1, 0xd2, 0x2c, 14, 0x46, 9, 2};
        append(entry, indexed_call);
    }
    else
    {
        append(entry, call);
    }
    append(entry, done);
    body(abc, 0, 4, 3, 0, 2, &entry[0], entry.size());

    const unsigned char empty[] = {0x47};
    const unsigned char ctor[] = {0xd0, 0x49, 0, 0xd0, 0x24, 7, 0x61, 6, 0x47};
    const unsigned char identity[] = {0xd0, 0x30, 0xd1, 0xd6, 0xd2, 0x48};
    body(abc, 1, 0, 1, 2, 2, empty, sizeof(empty));
    body(abc, 2, 2, 1, 3, 3, ctor, sizeof(ctor));
    if (kind == NestedBranch)
    {
        const unsigned char conditional[] = {0xd2, 0x24, 1, 0x17, 2, 0, 0, 0xd1, 0x48, 0x02, 0xd1, 0x48};
        body(abc, 3, 2, 3, 3, 3, conditional, sizeof(conditional));
    }
    else if (branched(kind))
    {
        const unsigned char result[] = {0xd1, 0x48};
        body(abc, 3, 1, 3, 3, 3, result, sizeof(result));
    }
    else
    {
        body(abc, 3, 1, 3, 3, 4, identity, sizeof(identity));
    }
    const unsigned char nested[] = {0xd0, 0xd1, 0x46, 7, 1};
    Bytes read(nested, nested + sizeof(nested));
    if (branched(kind))
    {
        read = kind >= CountDown ? inner_loop(kind) : choice(kind);
    }
    else if (kind == Character)
    {
        const unsigned char char_at[] = {0x24, 0, 0x46, 11, 1};
        append(read, char_at);
    }
    else
    {
        const unsigned char property[] = {0x66, static_cast<unsigned char>(text ? 10 : 6)};
        append(read, property);
    }
    if (!branched(kind))
    {
        read.push_back(0x48);
    }
    body(abc, 4, branched(kind) ? 3 : 2, kind >= CountDown ? 5 : (branched(kind) ? 4 : 2), 3, branched(kind) ? 4 : 3, &read[0], read.size());
    const Bytes code = counted(kind, count);
    body(abc, 5, branched(kind) ? 4 : 3, kind == StringIndex ? 5 : 4, 3, 3, &code[0], code.size());
    return movie(abc, 0, false, 10);
}


/* EN: Keep the output, exception and work invariant at every possible stop.
 * RU: Сверить вывод, исключение и учёт работы при каждой возможной остановке. */
bool verify(Kind kind, const char *answer, bool require)
{
    const Bytes swf = program(kind, kind == NestedBranch ? 5 : 3, 0);
    const Outcome base = play(swf, Modes[0], 0);
    if (kind == Null ? base.status != FVM_EXCEPTION || base.error != 1009 :
        base.status != FVM_OK || base.lines != std::vector<std::string>(1, answer))
    {
        std::fprintf(stderr, "case %d interpreter status %d error %.0f output %s\n", kind, base.status, base.error,
            base.lines.empty() ? "" : base.lines.front().c_str());
        return false;
    }
    for (unsigned long limit = 0; limit <= base.work; ++limit)
    {
        const Outcome ref = limit ? play(swf, Modes[0], limit) : base;
        for (size_t i = 1; i < sizeof(Modes) / sizeof(*Modes); ++i)
        {
            const Outcome out = play(swf, Modes[i], limit);
            const unsigned long entries = kind == Object || kind == Conditional || branched(kind) ?
                6 : (kind == StringIndex ? 4 : 5);
            const bool rejected = kind == MissingLocal || kind == CounterRewrite;
            const bool entered = out.native - out.regions == entries;
            if (out.status != ref.status || out.work != ref.work || out.lines != ref.lines || out.error != ref.error ||
                (require && !limit && i == 2 && kind != Null && entered == rejected))
            {
                std::fprintf(stderr, "case %d mode %d limit %lu status %d/%d work %lu/%lu native %lu regions %lu\n",
                    kind, Modes[i], limit, out.status, ref.status, out.work, ref.work, out.native, out.regions);
                return false;
            }
        }
    }
    return true;
}
}


/* EN: Run parity tests and optional warm benchmarks for the three paths.
 * RU: Запустить проверки совпадения и замеры прогретых сценариев. */
int main(int argc, char **argv)
{
    if (argc == 2 && std::strcmp(argv[1], "--benchmark") == 0)
    {
        return measure(program(Length, 1024, 8), "String length call", "4096") &&
            measure(program(Character, 1024, 8), "String charCodeAt call", "99328") &&
            measure(program(Object, 1024, 8), "Object field call", "7168") &&
            measure(program(Conditional, 1024, 8), "Conditional object call", "3584") ? 0 : 1;
    }
    if (argc == 2 && std::strcmp(argv[1], "--benchmark-branches") == 0)
    {
        return measure(program(Early, 1024, 8), "Early returns", "5120") &&
            measure(program(Joined, 1024, 8), "Joined local", "5120") &&
            measure(program(NestedBranch, 1024, 8), "Nested branches", "5120") &&
            measure(program(BothBranches, 1024, 8), "Branch in caller and callee", "3584") ? 0 : 1;
    }
    if (argc == 2 && std::strcmp(argv[1], "--benchmark-callees") == 0)
    {
        return measure(program(CountDown, 1024, 8), "Inlined countdown", "4247552") &&
            measure(program(CountUp, 1024, 8), "Inlined count up", "4247552") &&
            measure(program(CountTop, 1024, 8), "Inlined top-tested cycle", "4247552") ? 0 : 1;
    }
    const bool require = argc == 2 && std::strcmp(argv[1], "--require-register-borrows") == 0;
    if (!verify(Length, "12", require) || !verify(Character, "291", require) ||
        !verify(Object, "21", require) || !verify(Conditional, "7", require) ||
        !verify(Unicode, "9", require) || !verify(Null, "", require) || !verify(StringIndex, "294", require) ||
        !verify(Early, "13", require) || !verify(Joined, "13", require) || !verify(ConditionalStore, "25", require) ||
        !verify(NestedBranch, "23", require) || !verify(BothBranches, "7", require) ||
        !verify(MissingLocal, "NaN", require) || !verify(CountDown, "192", require) ||
        !verify(CountUp, "192", require) || !verify(CountTop, "192", require) ||
        !verify(CounterRewrite, "96", require) || !verify(CycleStore, "39", require))
    {
        return 1;
    }
    std::puts("PASS AVM2 borrowed values, nested branches, returns, field writes, bounded callee cycles and exact work");
    return 0;
}
