/* Copyright (c) 2026 bhgv
 * EN: Exercise indexed reads and writes, aliasing and partial native exits in AVM2.
 * RU: Проверить индексы, запись, совпадающие ссылки и досрочные выходы из машинного цикла AVM2.
 */
#include "avm2_register_index_fixture.hpp"
#include "../src/avm2/abc_ids.h"

namespace
{
enum Kind { Array, Numbers, Signed, Unsigned, Typed };
enum Action { Read, Update, Constant, Hole, Text, Alias, Append, Convert, AfterWrite, Fraction, Bounds, NumberIndex, Negative,
    BranchReadTaken, BranchReadFallthrough, BranchSkippedBounds, BranchTakenBounds, BranchMoving, BranchHole,
    BranchMovingChain, BranchMovingMiss, BranchMovingBounds,
    BranchStoreChain, BranchStoreReadMiss, BranchStoreWriteMiss, BranchStoreBounds, BranchStoreSkipped,
    BranchComputed, BranchComputedReadMiss, BranchComputedWriteMiss, BranchComputedEffect,
    LinearUpdate, LinearReadMiss, LinearWriteMiss,
    StoredBranch, StoredBranchReadMiss, StoredBranchNaN, StoredBranchReuse };


/* EN: These methods take a scalar selector as their third argument.
 * RU: Эти методы принимают скалярный селектор как третий параметр. */
bool branch_action(Action action)
{
    return action >= BranchReadTaken;
}


/* EN: Identify arms that update the key before reading.
 * RU: Определить ветви, которые меняют ключ до чтения. */
bool moving_branch(Action action)
{
    return action == BranchMoving || (action >= BranchMovingChain && action <= BranchMovingBounds);
}


/* EN: Build a public Array or a fixed numeric Vector and initialize it with the index values.
 * RU: Создать Array или фиксированный числовой Vector и заполнить значениями индексов. */
void initialize(Bytes &entry, Kind kind, Action action, unsigned long count)
{
    const unsigned char scope[] = {0xd0, 0x30};
    append(entry, scope);
    const unsigned long length = count - (action == Append || action == Bounds);
    if (kind == Array)
    {
        const unsigned char array[] = {0x56, 0};
        append(entry, array);
    }
    else
    {
        const unsigned char start[] = {0x60, 5, 0x25};
        append(entry, start);
        u30(entry, length);
        const unsigned char construct[] = {static_cast<unsigned char>(action == Append ? 0x27 : 0x26), 0x42, 2};
        append(entry, construct);
    }
    const unsigned char init[] = {0xd5, 0x24, 0, 0xd7};
    append(entry, init);
    const size_t head = entry.size();
    const unsigned char fill[] = {0xd1, 0xd3, 0xd3, 0xc2, 3, 0x61, 3, 0xd3};
    append(entry, fill);
    repeat(entry, head, length);
    if (action == Hole || action == BranchHole || action == BranchMovingMiss ||
        action == BranchStoreReadMiss || action == BranchStoreWriteMiss ||
        action == BranchComputedReadMiss || action == BranchComputedWriteMiss ||
        action == LinearReadMiss || action == LinearWriteMiss || action == StoredBranchReadMiss)
    {
        const unsigned char index = action == Hole ? 2 : action == BranchHole ? 1 : 4;
        const unsigned char erase[] = {0xd1, 0x24, index, 0x6a, 3, 0x29};
        append(entry, erase);
    }
    if (action == Text)
    {
        const unsigned char text[] = {0xd1, 0x24, 2, 0x2c, 5, 0x61, 3};
        append(entry, text);
    }
}


/* EN: Emit the measured method. Arguments 1 and 2 deliberately point to the same container.
 * RU: Создать измеряемый метод. Аргументы 1 и 2 намеренно ссылаются на один контейнер. */
Bytes method(Action action, unsigned long count)
{
    const unsigned char setup[] = {0x24, 0, 0xd7, 0x24, 0, 0x63, 4};
    Bytes code(setup, setup + sizeof(setup));
    const bool sum = action == Read || action == Constant || action == Hole || action == Text;
    if (sum)
    {
        const unsigned char add[] = {0x62, 4, 0xd1};
        append(code, add);
    }
    else
    {
        const unsigned char target[] = {0xd1, 0xd3};
        append(code, target);
        if (action == AfterWrite)
        {
            const unsigned char change[] = {0xc2, 4};
            append(code, change);
        }
    }
    if (action == Append || action == Convert || action == Fraction || action == Bounds || action == Negative)
    {
        const unsigned char fraction[] = {0x24, 0xf9, 0x24, 2, 0xa3}; /* -7 / 2 */
        append(code, fraction);
    }
    else
    {
        if (!sum)
        {
            code.push_back(0xd2);
        }
        if (action == Alias || action == Constant)
        {
            const unsigned char fixed[] = {0x24, 0};
            append(code, fixed);
        }
        else
        {
            code.push_back(0xd3);
        }
        const unsigned char get[] = {0x66, 3};
        append(code, get);
        if (!sum)
        {
            const unsigned char one[] = {0x24, 1};
            append(code, one);
        }
        code.push_back(0xa0);
    }
    if (sum)
    {
        const unsigned char save[] = {0x63, 4};
        append(code, save);
    }
    else
    {
        const unsigned char store[] = {0x61, 3};
        append(code, store);
    }
    if (action == Fraction)
    {
        const unsigned char half[] = {0xd3, 0x24, 1, 0x24, 2, 0xa3, 0xa0, 0xd7, 0xd3}; /* i += 0.5 */
        append(code, half);
    }
    else if (action == Negative)
    {
        const unsigned char back[] = {0xc3, 3, 0xd3}; /* 0 is valid, -1 must exit before the store. */
        append(code, back);
    }
    else
    {
        const unsigned char advance[] = {static_cast<unsigned char>(action == NumberIndex ? 0x92 : 0xc2), 3, 0xd3};
        append(code, advance);
    }
    repeat(code, sizeof(setup), count);
    if (sum)
    {
        const unsigned char result[] = {0x62, 4, 0x48};
        append(code, result);
    }
    else if (action == Append || action == NumberIndex)
    {
        const unsigned char checksum[] = {0xd1, 0x24, 0, 0x66, 3, 0xd1, 0x24, 1, 0x66, 3, 0xa0,
                                          0xd1, 0x24, 2, 0x66, 3, 0xa0, 0x48};
        append(code, checksum);
    }
    else
    {
        const unsigned char last[] = {0xd1, 0xd3, 0x24, 1, 0xa1, 0x66, 3, 0x48};
        append(code, last);
    }
    return code;
}


/* EN: Store through local 1, check via its alias in local 2 and optionally miss after a store.
 * RU: Записать через локальную 1, проверить через её псевдоним в 2 и при необходимости вызвать отказ. */
void indexed_store_arm(Bytes &code, Action action)
{
    const unsigned int stores = action == BranchStoreChain ? 24 : 1;
    for (unsigned int i = 0; i < stores; ++i)
    {
        const unsigned char store[] = {0xc2, 3, 0xd1, 0xd3, 0x24, 9, 0x61, 3};
        append(code, store);
    }
    if (action == BranchStoreReadMiss)
    {
        const unsigned char hole[] = {0xd2, 0x24, 4, 0x66, 3, 0x29};
        append(code, hole);
    }
    if (action == BranchStoreWriteMiss || action == BranchStoreBounds || action == BranchStoreSkipped)
    {
        const unsigned char second_store[] = {0xd2, 0x24, 4, 0x24, 8, 0x61, 3};
        append(code, second_store);
    }
    const unsigned char alias[] = {0xd2, 0xd3, 0x66, 3, 0xd7};
    append(code, alias);
    if (action == BranchStoreWriteMiss)
    {
        const unsigned char replaced[] = {0xd1, 0x24, 4, 0x66, 3, 0xd3, 0xa0, 0xd7};
        append(code, replaced);
    }
}


/* EN: Compute both operands, read through an alias and check partial fallback.
 * RU: Вычислить оба операнда, прочитать через псевдоним и проверить частичный выход. */
void computed_store_arm(Bytes &code, Action action)
{
    if (action == BranchComputed)
    {
        for (size_t i = 0; i < 24; ++i)
        {
            const unsigned char update[] = {0xc2, 3, 0xd1, 0xd3, 0x24, 1, 0xc5,
                                             0xd2, 0xd3, 0x66, 3, 0x24, 2, 0xa0, 0x61, 3};
            append(code, update); /* a[i+1] = alias[i]+2 after incrementing i. */
        }
        const unsigned char last[] = {0xc2, 3, 0xd2, 0xd3, 0x66, 3, 0xd7};
        append(code, last);
        return;
    }
    if (action == BranchComputedEffect)
    {
        const unsigned char effect[] = {0xc2, 3, 0xd1, 0xd3, 0xc2, 3, 0xd3, 0x61, 3, 0xd2, 0x24, 2, 0x66, 3, 0xd7};
        append(code, effect); /* A local update between the index and value prevents replay. */
        return;
    }
    const unsigned char prefix[] = {0xc2, 3, 0xd1, 0xd3, 0xd2, 0xd3, 0x66, 3, 0x24, 1, 0xa0, 0x61, 3};
    append(code, prefix); /* a[i] = alias[i]+1. Repeating this write would increment it twice. */
    const bool read_miss = action == BranchComputedReadMiss;
    const unsigned char output = read_miss ? 5 : 4;
    const unsigned char second[] = {0xd1, 0x24, output, 0xd2, 0x24, static_cast<unsigned char>(read_miss ? 4 : 2),
                                     0x66, 3, 0x73, 0x24, 2, 0xa0, 0x61, 3};
    append(code, second);
    const unsigned char sum[] = {0xd2, 0xd3, 0x66, 3, 0xd7, 0xd1, 0x24, output, 0x66, 3, 0xd3, 0xa0, 0xd7};
    append(code, sum);
}


/* EN: Test both arms with reads, writes or failing index guards.
 * RU: Проверить обе ветви с чтением, записью или отказом индексной проверки. */
Bytes indexed_branch(Action action)
{
    const unsigned char gate[] = {0xd3, 0x24, 0, 0x16}; /* if selector <= 0, take the second arm */
    Bytes code(gate, gate + sizeof(gate));
    const size_t branch = code.size();
    code.insert(code.end(), 3, 0);
    if (action >= BranchComputed)
    {
        computed_store_arm(code, action);
    }
    else if (action >= BranchStoreChain)
    {
        indexed_store_arm(code, action);
    }
    else if (moving_branch(action))
    {
        const unsigned int reads = action == BranchMovingChain ? 24 : action == BranchMoving ? 1 : 2;
        for (unsigned int i = 0; i < reads; ++i)
        {
            const unsigned char read[] = {0xc2, 3, 0xd1, 0xd3, 0x66, 3, 0x24, 1, 0xa0, 0xd7};
            append(code, read);
        }
    }
    else
    {
        const unsigned char fixed[] = {0xd1, 0x24, 0, 0x66, 3, 0x24, 1, 0xa0, 0xd7};
        append(code, fixed);
    }
    const unsigned char join[] = {0x10, 9, 0, 0};
    append(code, join);
    const size_t distance = code.size() - (branch + 3);
    for (size_t byte = 0; byte < 3; ++byte)
    {
        code[branch + byte] = static_cast<unsigned char>(distance >> (8 * byte));
    }
    const unsigned char second[] = {0xd2, 0x24,
        static_cast<unsigned char>(action == BranchSkippedBounds || action == BranchTakenBounds ? 7 : 1),
        0x66, 3, 0x24, 2, 0xa0, 0xd7, 0xd3, 0x48};
    append(code, second);
    return code;
}


/* EN: Stage the read and arithmetic in locals like the native AS3 compiler.
 * RU: Сохранить чтение и арифметику в локальных, как нативный компилятор AS3. */
Bytes staged_update(Action action)
{
    const unsigned char read[] = {0xd2, 0x24, static_cast<unsigned char>(action == LinearReadMiss ? 4 : 1),
                                  0x66, 3, 0x63, 4};
    Bytes code(read, read + sizeof(read));
    for (size_t i = 0; i < 8; ++i)
    {
        const unsigned char add[] = {0x62, 4, 0x24, 1, 0xa0, 0x63, 4};
        append(code, add);
    }
    const unsigned char slot = action == LinearWriteMiss ? 4 : 2;
    const unsigned char write[] = {0xd1, 0x24, slot, 0x62, 4, 0x61, 3, 0xd2, 0x24, slot, 0x66, 3, 0x48};
    append(code, write);
    return code;
}


/* EN: Keep the Boolean live after a staged increment through an aliased Array.
 * RU: Сохранить Boolean после индексного инкремента через псевдоним Array. */
Bytes stored_branch(Action action)
{
    const bool trampoline = action == StoredBranchReuse || action == StoredBranchNaN;
    const unsigned char prefix[] = {0x24, 0, 0x63, 4, 0xd3, 0x24, 0, 0xaf, 0x63, 5, 0x62, 5,
        static_cast<unsigned char>(trampoline ? 0x11 : 0x12)};
    Bytes code(prefix, prefix + sizeof(prefix));
    if (trampoline)
    {
        const unsigned char to_body[] = {4, 0, 0, 0x10}; /* iftrue body; jump join */
        append(code, to_body);
    }
    const size_t skip = code.size();
    code.insert(code.end(), 3, 0);
    const unsigned char increment[] = {0xd2, 0x24, 1, 0x66, 3, 0x63, 4,
        0x62, 4, 0x24, 1, 0xa0, 0x63, 4, 0xd1, 0x24, 1, 0x62, 4, 0x61, 3};
    append(code, increment);
    if (action == StoredBranchReadMiss)
    {
        const unsigned char miss[] = {0xd2, 0x24, 4, 0x66, 3, 0x73, 0x63, 4};
        append(code, miss); /* A hole after the first store must resume without redoing it. */
    }
    if (trampoline)
    {
        const unsigned char overwrite[] = {0x24, 2, 0x63, 5};
        append(code, overwrite); /* A scalar write to the Boolean local prevents fusion. */
    }
    const size_t distance = code.size() - (skip + 3);
    for (size_t byte = 0; byte < 3; ++byte)
    {
        code[skip + byte] = static_cast<unsigned char>(distance >> (8 * byte));
    }
    const unsigned char result[] = {0x62, 5, 0x2c, 5, 0xa0, 0xd2, 0x24, 1, 0x66, 3, 0xa0, 0x48};
    append(code, result);
    return code;
}


/* EN: Run a warmup, then time rounds calls when requested. Observe the last result via trace.
 * RU: При необходимости прогреть и измерить rounds вызовов. Получить итог через trace. */
Bytes program(Kind kind, Action action, unsigned long count, unsigned long rounds)
{
    const unsigned char pools[] = {16, 0, 46, 0, 0, 0, 0, 7};
    Bytes abc(pools, pools + sizeof(pools));
    string(abc, "trace");
    string(abc, "Vector");
    string(abc, "__AS3__.vec");
    string(abc, kind == Signed ? "int" : kind == Unsigned ? "uint" : "Number");
    string(abc, "key");
    string(abc, "start");
    const unsigned char parameter = kind == Typed ? 5 : 0;
    const bool branched = branch_action(action);
    const unsigned char tables[] = {
        3, 0x16, 0, 0x16, 3, 2, 1, 1,
        6, 7, 1, 1, 7, 2, 2, 0x1b, 1, 7, 1, 4, 0x1d, 2, 1, 4,
        2, 0, 0, 0, 0, static_cast<unsigned char>(branched ? 3 : 2), 0, parameter, parameter
    };
    append(abc, tables);
    if (branched)
    {
        abc.push_back(0); /* Untyped numeric selector. */
    }
    const unsigned char suffix[] = {0, 0, 0, 0, 1, 0, 0, 2};
    append(abc, suffix);
    Bytes entry;
    initialize(entry, kind, action, count);
    const unsigned char arguments[] = {0xd0, 0xd1, 0xd1};
    Bytes call(arguments, arguments + sizeof(arguments));
    if (branched)
    {
        const unsigned char selector[] = {0x24,
            static_cast<unsigned char>(action == BranchReadFallthrough || action == BranchSkippedBounds ||
                moving_branch(action) || (action >= BranchStoreChain && action != BranchStoreSkipped))};
        if (action == StoredBranchNaN)
        {
            call.push_back(0x28); /* pushnan */
        }
        else
        {
            append(call, selector);
        }
    }
    const unsigned char callstatic[] = {0x44, 1, static_cast<unsigned char>(branched ? 3 : 2)};
    append(call, callstatic);
    if (rounds)
    {
        entry.insert(entry.end(), call.begin(), call.end());
        const unsigned char timing[] = {0x29, 0x5d, 1, 0x2c, 6, 0x4f, 1, 1};
        append(entry, timing);
        for (size_t i = 1; i < rounds; ++i)
        {
            entry.insert(entry.end(), call.begin(), call.end());
            entry.push_back(0x29);
        }
    }
    const unsigned char trace[] = {0x5d, 1};
    const unsigned char done[] = {0x4f, 1, 1, 0x47};
    append(entry, trace);
    entry.insert(entry.end(), call.begin(), call.end());
    append(entry, done);
    body(abc, 0, branched ? 5 : 4, 4, 0, 1, &entry[0], entry.size());
    const Bytes code = action >= StoredBranch ? stored_branch(action) :
        action >= LinearUpdate ? staged_update(action) :
        branched ? indexed_branch(action) : method(action, count);
    body(abc, 1, 4, action >= StoredBranch ? 6 : 5, 0, 0, &code[0], code.size());
    return movie(abc, 0, false, 10);
}


/* EN: Compare status, trace and exact accounting at all instruction boundaries.
 * RU: Сверить статус, вывод и точный учёт на каждой границе инструкций. */
bool check(Kind kind, Action action, const char *expected, bool require)
{
    const unsigned long count = action == BranchMovingChain || action == BranchStoreChain || action == BranchComputed ? 64 :
        action == BranchMovingMiss || action == BranchStoreReadMiss || action == BranchStoreWriteMiss ||
        action == BranchComputedReadMiss || action == BranchComputedWriteMiss ||
        action == LinearReadMiss || action == LinearWriteMiss || action == StoredBranchReadMiss ? 6 :
        action == BranchMovingBounds || action == BranchStoreBounds ? 4 : 3;
    const Bytes swf = program(kind, action, count, 0);
    const Outcome base = play(swf, Modes[0], 0);
    const int error = action == Bounds || action == BranchTakenBounds || action == BranchMovingBounds ||
        action == BranchStoreBounds ? FVM_AVM2_VECTOR_INDEX_ERROR :
        action == Fraction || action == Negative ? FVM_AVM2_SEALED_WRITE_ERROR : 0;
    if (error ? base.status != FVM_EXCEPTION || base.error != error || !base.lines.empty() :
        base.status != FVM_OK || base.lines != std::vector<std::string>(1, expected))
    {
        std::fprintf(stderr, "kind %d action %d status %d error %.0f got %s expected %s\n", kind, action, base.status, base.error,
            base.lines.empty() ? "" : base.lines[0].c_str(), expected);
        return false;
    }
    for (unsigned long limit = 0; limit <= base.work; ++limit)
    {
        const Outcome ref = limit ? play(swf, Modes[0], limit) : base;
        for (size_t i = 1; i < sizeof(Modes) / sizeof(*Modes); ++i)
        {
            const Outcome out = play(swf, Modes[i], limit);
            const unsigned long loops = i == 2 && action != AfterWrite && !branch_action(action) ? 1 : 0;
            const unsigned long regions = i == 2 && action == StoredBranchReuse ? 2 :
                i == 2 && (action == BranchReadTaken || action == BranchReadFallthrough ||
                moving_branch(action) || (action >= BranchStoreChain &&
                    action != BranchComputedEffect && action != LinearReadMiss)) ? 1 : 0;
            if (out.status != ref.status || out.error != ref.error || out.work != ref.work || out.lines != ref.lines ||
                (require && !limit && (out.native - out.regions != 2 + loops ||
                    (branch_action(action) && out.regions != regions))))
            {
                std::fprintf(stderr, "kind %d action %d mode %d limit %lu status %d/%d work %lu/%lu native %lu regions %lu result %s/%s\n",
                    kind, action, Modes[i], limit, out.status, ref.status, out.work, ref.work, out.native, out.regions,
                    out.lines.empty() ? "" : out.lines.front().c_str(), ref.lines.empty() ? "" : ref.lines.front().c_str());
                return false;
            }
        }
    }
    return true;
}
}


/* EN: Check both storage classes and optionally time warmed methods.
 * RU: Проверить оба хранилища и по запросу измерить прогретые методы. */
int main(int argc, char **argv)
{
    if (argc == 2 && std::strcmp(argv[1], "--benchmark-stored-branches") == 0)
    {
        const unsigned long calls = 2048;
        return measure(program(Typed, StoredBranch, 3, calls), "stored-vector-branch", "truekey2050", "2048 calls") &&
            measure(program(Array, StoredBranch, 3, calls), "stored-array-branch", "truekey2050", "2048 calls") &&
            measure(program(Array, StoredBranchReadMiss, 6, calls), "stored-array-miss", "truekey2050", "2048 calls") &&
            measure(program(Array, StoredBranchNaN, 3, calls), "stored-array-skip", "falsekey1", "2048 calls") ? 0 : 1;
    }
    if (argc == 2 && std::strcmp(argv[1], "--benchmark-index-branches") == 0)
    {
        const unsigned long calls = 2048;
        return measure(program(Array, BranchReadTaken, 3, calls), "branch-array", "3", "2048 calls") &&
            measure(program(Typed, BranchReadFallthrough, 3, calls), "branch-vector", "1", "2048 calls") &&
            measure(program(Typed, BranchMovingChain, 64, calls), "varying-vector", "49", "2048 calls") &&
            measure(program(Array, BranchMovingChain, 64, calls), "varying-array", "49", "2048 calls") &&
            measure(program(Array, BranchMovingMiss, 6, calls), "varying-array-miss", "NaN", "2048 calls") &&
            measure(program(Typed, BranchStoreChain, 64, calls), "varying-vector-store", "9", "2048 calls") &&
            measure(program(Array, BranchStoreChain, 64, calls), "varying-array-store", "9", "2048 calls") &&
            measure(program(Array, BranchStoreReadMiss, 6, calls), "post-store-read-miss", "9", "2048 calls") &&
            measure(program(Typed, BranchComputed, 64, calls), "computed-vector-store", "50", "2048 calls") &&
            measure(program(Array, BranchComputed, 64, calls), "computed-array-store", "50", "2048 calls") &&
            measure(program(Array, BranchComputedReadMiss, 6, calls), "computed-read-miss", "2053", "2048 calls") &&
            measure(program(Typed, LinearUpdate, 3, calls), "staged-vector-store", "9", "2048 calls") &&
            measure(program(Array, LinearUpdate, 3, calls), "staged-array-store", "9", "2048 calls") ? 0 : 1;
    }
    if (argc == 2 && std::strcmp(argv[1], "--benchmark") == 0)
    {
        return measure(program(Array, Read, 1024, 8), "Array read", "523776") &&
            measure(program(Array, Update, 1024, 8), "Array update", "1032") &&
            measure(program(Numbers, Read, 1024, 8), "Vector read", "523776") &&
            measure(program(Numbers, Update, 1024, 8), "Vector update", "1032") &&
            measure(program(Typed, Read, 1024, 8), "Typed Vector read", "523776") &&
            measure(program(Typed, Update, 1024, 8), "Typed Vector update", "1032") ? 0 : 1;
    }
    const bool require = argc == 2 && std::strcmp(argv[1], "--require-register-containers") == 0;
    for (int kind = Array; kind <= Typed; ++kind)
    {
        const Kind k = static_cast<Kind>(kind);
        if (!check(k, Read, "3", require) || !check(k, Update, "3", require) ||
            !check(k, Constant, "0", require) || !check(k, Alias, "2", require))
        {
            return 1;
        }
    }
    if (!check(Array, Hole, "NaN", require) || !check(Array, Text, "1key", require) ||
        !check(Array, Append, "-10.5", require) || !check(Numbers, Append, "-10.5", require) ||
        !check(Typed, Append, "-10.5", require) || !check(Signed, Convert, "-3", require) || !check(Unsigned, Convert, "4294967293", require) ||
        !check(Numbers, AfterWrite, "3", require) || !check(Typed, Fraction, "sealed", require) ||
        !check(Typed, Negative, "sealed", require) || !check(Typed, Bounds, "range", require) ||
        !check(Numbers, Bounds, "range", require) || !check(Typed, NumberIndex, "6", require) ||
        !check(Array, BranchReadTaken, "3", require) || !check(Typed, BranchReadFallthrough, "1", require) ||
        !check(Typed, BranchSkippedBounds, "1", require) || !check(Typed, BranchTakenBounds, "range", require) ||
        !check(Typed, BranchMoving, "3", require) || !check(Array, BranchHole, "NaN", require) ||
        !check(Typed, BranchMovingChain, "49", require) || !check(Array, BranchMovingChain, "49", require) ||
        !check(Array, BranchMovingMiss, "NaN", require) || !check(Typed, BranchMovingBounds, "range", require) ||
        !check(Array, BranchStoreChain, "9", require) || !check(Typed, BranchStoreChain, "9", require) ||
        !check(Signed, BranchStoreChain, "9", require) || !check(Unsigned, BranchStoreChain, "9", require) ||
        !check(Array, BranchStoreReadMiss, "9", require) || !check(Array, BranchStoreWriteMiss, "17", require) ||
        !check(Typed, BranchStoreBounds, "range", require) || !check(Typed, BranchStoreSkipped, "3", require) ||
        !check(Typed, BranchComputed, "50", require) || !check(Array, BranchComputed, "50", require) ||
        !check(Array, BranchComputedReadMiss, "5", require) || !check(Array, BranchComputedWriteMiss, "8", require) ||
        !check(Typed, BranchComputedEffect, "3", require) || !check(Typed, LinearUpdate, "9", require) ||
        !check(Array, LinearUpdate, "9", require) || !check(Array, LinearReadMiss, "NaN", require) ||
        !check(Array, LinearWriteMiss, "9", require) ||
        !check(Typed, StoredBranch, "truekey2", require) || !check(Array, StoredBranch, "truekey2", require) ||
        !check(Array, StoredBranchReadMiss, "truekey2", require) ||
        !check(Array, StoredBranchNaN, "falsekey1", require) ||
        !check(Array, StoredBranchReuse, "2key2", require))
    {
        return 1;
    }
    std::puts("PASS Array and Vector register reads, stores, aliasing, exits and exact work");
    return 0;
}
