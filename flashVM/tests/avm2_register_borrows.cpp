/* Copyright (c) 2026 bhgv
 * EN: Exercise nested AVM2 calls that pass and return rooted strings and objects.
 * RU: Проверить вложенные вызовы AVM2 с передачей и возвратом удерживаемых строк и объектов.
 */
#include "avm2_register_index_fixture.hpp"

namespace
{
enum Kind { Length, Character, Object, Conditional, Unicode, Null, StringIndex };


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
    if (kind == Conditional)
    {
        const unsigned char skip[] = {0xd3, 0x24, 1, 0xa8, 0x12, sizeof(sum), 0, 0};
        append(code, skip);
    }
    append(code, sum);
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
        6, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, /* script, cinit, ctor */
        1, arg, arg, 0, 0, 1, 5, arg, 0, 0
    };
    append(abc, traits);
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
    body(abc, 3, 1, 3, 3, 4, identity, sizeof(identity));
    const unsigned char nested[] = {0xd0, 0xd1, 0x46, 7, 1};
    Bytes read(nested, nested + sizeof(nested));
    if (kind == Character)
    {
        const unsigned char char_at[] = {0x24, 0, 0x46, 11, 1};
        append(read, char_at);
    }
    else
    {
        const unsigned char property[] = {0x66, static_cast<unsigned char>(text ? 10 : 6)};
        append(read, property);
    }
    read.push_back(0x48);
    body(abc, 4, 2, 2, 3, 3, &read[0], read.size());
    const Bytes code = counted(kind, count);
    body(abc, 5, 3, kind == StringIndex ? 5 : 4, 3, 3, &code[0], code.size());
    return movie(abc, 0, false, 10);
}


/* EN: Keep the output, exception and work invariant at every possible stop.
 * RU: Сверить вывод, исключение и учёт работы при каждой возможной остановке. */
bool verify(Kind kind, const char *answer, bool require)
{
    const Bytes swf = program(kind, 3, 0);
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
            const unsigned long entries = kind == Object || kind == Conditional ? 6 : (kind == StringIndex ? 4 : 5);
            if (out.status != ref.status || out.work != ref.work || out.lines != ref.lines || out.error != ref.error ||
                (require && !limit && i == 2 && kind != Null && out.native - out.regions != entries))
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
    const bool require = argc == 2 && std::strcmp(argv[1], "--require-register-borrows") == 0;
    if (!verify(Length, "12", require) || !verify(Character, "291", require) ||
        !verify(Object, "21", require) || !verify(Conditional, "7", require) ||
        !verify(Unicode, "9", require) || !verify(Null, "", require) || !verify(StringIndex, "294", require))
    {
        return 1;
    }
    std::puts("PASS AVM2 borrowed String and object arguments, returns, nested calls and exact work");
    return 0;
}
