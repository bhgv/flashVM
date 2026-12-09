/* Copyright (c) 2026 bhgv
 * EN: Decode the eager initializer instruction set and verify control-flow depths.
 * RU: Декодировать инструкции и проверить глубины стеков на переходах.
 */
#include "constants.hpp"
#include "reader.hpp"
#include <limits>
#include <new>

namespace
{
using namespace fvm_avm2;


/* EN: One validation record, with source position and static stack effects.
 * RU: Запись проверки с позицией в байткоде и изменениями глубины стеков. */
struct Record
{
    Instruction op;    /* Decoded instruction published after verification. */
    size_t offset;     /* Instruction boundary in the original bytecode. */
    unsigned int pops; /* Required operand entries. */
    unsigned int pushes; /* Operand entries produced. */
    int scope_delta;   /* Net scope change in this profile. */
};


/* EN: Read a relative S24 branch and retain the target byte offset.
 * RU: Прочитать относительный переход S24 и сохранить смещение цели. */
bool branch(FVM_ABCReader &reader, size_t size, size_t &target)
{
    unsigned int low, middle, high;
    if (!reader.byte(low) || !reader.byte(middle) || !reader.byte(high))
    {
        return false;
    }
    const long raw = (long)low | ((long)middle << 8) | ((long)high << 16);
    const long delta = raw < 0x800000L ? raw : raw - 0x1000000L;
    const long position = (long)reader.offset() + delta;
    if (position < 0 || (size_t)position >= size)
    {
        return false;
    }
    target = (size_t)position;
    return true;
}


/* EN: Read a nonzero constant index in pool and copy its scalar value.
 * RU: Прочитать ненулевой индекс в pool и скопировать скалярное значение. */
bool literal(FVM_ABCReader &reader, const fvm_detail::vector<FVM_Value> &pool, FVM_Value &value)
{
    unsigned long index;
    if (!reader.number(index) || !index || index >= pool.size())
    {
        return false;
    }
    value = pool[index];
    return true;
}


/* EN: Normalize one opcode and check immediate operands against body and pools.
 * RU: Нормализовать одну инструкцию и сверить операнды с телом метода и пулами. */
FVM_Result decode(FVM_ABCReader &reader, const FVM_ABCBody &body, const Constants &constants, Record &record)
{
    unsigned int opcode;
    record.offset = reader.offset();
    if (!reader.byte(opcode))
    {
        return FVM_INVALID_ARGUMENT;
    }
    record.op.opcode = static_cast<Opcode>(opcode);
    record.op.index = 0;
    fvm_value_undefined(&record.op.literal);
    record.pops = 0;
    record.pushes = 0;
    record.scope_delta = 0;
    if (opcode >= GetLocal0 && opcode <= GetLocal3)
    {
        record.op.index = opcode - GetLocal0;
        record.op.opcode = GetLocal;
        record.pushes = 1;
        return record.op.index < body.local_count ? FVM_OK : FVM_INVALID_ARGUMENT;
    }
    if (opcode >= SetLocal0 && opcode <= SetLocal3)
    {
        record.op.index = opcode - SetLocal0;
        record.op.opcode = SetLocal;
        record.pops = 1;
        return record.op.index < body.local_count ? FVM_OK : FVM_INVALID_ARGUMENT;
    }
    unsigned int byte;
    unsigned long value;
    switch (opcode)
    {
    case Nop:
    case Label:
    case ReturnVoid:
        return FVM_OK;
    case ReturnValue:
        record.pops = 1;
        return FVM_OK;
    case DebugLine:
    case DebugFile:
        if (!reader.number(value) || (opcode == DebugFile && (!value || value >= constants.strings.size())))
        {
            return FVM_INVALID_ARGUMENT;
        }
        record.op.opcode = Nop;
        return FVM_OK;
    case CoerceAny:
    case Not:
        record.pops = record.pushes = 1;
        return FVM_OK;
    case Jump:
    case IfTrue:
    case IfFalse:
        record.pops = opcode != Jump;
        return branch(reader, body.code_size, record.op.index) ? FVM_OK : FVM_INVALID_ARGUMENT;
    case PopScope:
        record.scope_delta = -1;
        return FVM_OK;
    case PushScope:
        record.pops = 1;
        record.scope_delta = 1;
        return FVM_OK;
    case PushNull:
    case PushUndefined:
    case PushTrue:
    case PushFalse:
    case PushNaN:
        record.pushes = 1;
        return FVM_OK;
    case PushByte:
        if (!reader.byte(byte))
        {
            return FVM_INVALID_ARGUMENT;
        }
        fvm_value_number(&record.op.literal, byte < 128 ? (int)byte : (int)byte - 256);
        record.pushes = 1;
        return FVM_OK;
    case PushShort:
        if (!reader.number(value))
        {
            return FVM_INVALID_ARGUMENT;
        }
        value &= 0xffffUL;
        fvm_value_number(&record.op.literal, (long)value - ((value & 0x8000UL) ? 65536L : 0L));
        record.pushes = 1;
        return FVM_OK;
    case PushString:
        record.pushes = 1;
        return literal(reader, constants.strings, record.op.literal) ? FVM_OK : FVM_INVALID_ARGUMENT;
    case PushInt:
        record.pushes = 1;
        return literal(reader, constants.integers, record.op.literal) ? FVM_OK : FVM_INVALID_ARGUMENT;
    case PushUInt:
        record.pushes = 1;
        return literal(reader, constants.uints, record.op.literal) ? FVM_OK : FVM_INVALID_ARGUMENT;
    case PushDouble:
        record.pushes = 1;
        return literal(reader, constants.doubles, record.op.literal) ? FVM_OK : FVM_INVALID_ARGUMENT;
    case Pop:
        record.pops = 1;
        return FVM_OK;
    case Dup:
        record.pops = 1;
        record.pushes = 2;
        return FVM_OK;
    case Swap:
        record.pops = record.pushes = 2;
        return FVM_OK;
    case GetLocal:
    case SetLocal:
        if (!reader.number(value) || value >= body.local_count)
        {
            return FVM_INVALID_ARGUMENT;
        }
        record.op.index = (size_t)value;
        record.pops = opcode == SetLocal;
        record.pushes = opcode == GetLocal;
        return FVM_OK;
    case Add:
    case Subtract:
    case Multiply:
    case LessThan:
        record.pops = 2;
        record.pushes = 1;
        return FVM_OK;
    case FindPropStrict:
    case CallPropVoid:
        if (!reader.number(value) || !value || value >= constants.public_names.size())
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (constants.public_names[value] != TraceName)
        {
            return FVM_UNSUPPORTED;
        }
        if (opcode == FindPropStrict)
        {
            record.pushes = 1;
            return FVM_OK;
        }
        if (!reader.number(value))
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (value >= body.max_stack)
        {
            return FVM_INVALID_ARGUMENT;
        }
        record.op.index = (size_t)value;
        record.pops = 1 + (unsigned int)value;
        return FVM_OK;
    default:
        return FVM_UNSUPPORTED;
    }
}


/* EN: Map a verified byte boundary to a decoded instruction index.
 * RU: Найти индекс инструкции по границе в исходном коде. */
size_t instruction_at(const fvm_detail::vector<Record> &records, size_t offset)
{
    size_t low = 0;
    size_t high = records.size();
    while (low < high)
    {
        const size_t middle = low + (high - low) / 2;
        if (records[middle].offset < offset)
        {
            low = middle + 1;
        }
        else
        {
            high = middle;
        }
    }
    return low < records.size() && records[low].offset == offset ? low : records.size();
}


/* EN: Return whether the instruction has a relative target.
 * RU: Проверить, есть ли у инструкции относительная цель. */
bool branches(Opcode opcode)
{
    return opcode == Jump || opcode == IfTrue || opcode == IfFalse;
}


/* EN: Stack heights at an instruction entry, or unseen for an unreached entry.
 * RU: Глубины стеков на входе в инструкцию либо признак непосещённого входа. */
struct Depth
{
    size_t stack; /* Operand depth. */
    size_t scope; /* Scope depth. */
    bool seen;    /* Whether a predecessor reached this entry. */
};


/* EN: Add a successor to the worklist or require both incoming heights to agree.
 * RU: Добавить преемника в очередь либо потребовать совпадения глубин. */
bool join(size_t target, const Depth &next, fvm_detail::vector<Depth> &depths, fvm_detail::vector<size_t> &pending)
{
    if (target >= depths.size())
    {
        return false;
    }
    Depth &prior = depths[target];
    if (prior.seen)
    {
        return prior.stack == next.stack && prior.scope == next.scope;
    }
    prior = next;
    pending.push_back(target);
    return true;
}


/* EN: Check stack and scope depths on every reachable edge, including back edges.
 * RU: Проверить глубины стеков на всех достижимых переходах, включая обратные. */
FVM_Result verify_depths(const FVM_ABCBody &body, const fvm_detail::vector<Record> &records)
{
    fvm_detail::vector<Depth> depths(records.size());
    fvm_detail::vector<size_t> pending;
    const Depth start = {0, 0, true};
    join(0, start, depths, pending);
    for (size_t work = 0; work < pending.size(); ++work)
    {
        const size_t index = pending[work];
        const Record &record = records[index];
        Depth next = depths[index];
        if (next.stack < record.pops || (record.scope_delta < 0 && !next.scope))
        {
            return FVM_INVALID_ARGUMENT;
        }
        next.stack = next.stack - record.pops + record.pushes;
        if (record.scope_delta > 0)
        {
            ++next.scope;
        }
        else if (record.scope_delta < 0)
        {
            --next.scope;
        }
        if (next.stack > body.max_stack || next.scope > body.max_scope)
        {
            return FVM_INVALID_ARGUMENT;
        }
        const Opcode opcode = record.op.opcode;
        if (opcode == ReturnVoid || opcode == ReturnValue)
        {
            if (next.stack)
            {
                return FVM_INVALID_ARGUMENT;
            }
            continue;
        }
        if ((branches(opcode) && !join(record.op.index, next, depths, pending)) ||
            (opcode != Jump && !join(index + 1, next, depths, pending)))
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    return FVM_OK;
}


/* EN: Decode and verify body, then append the frame entry and its verified code.
 * RU: Декодировать и проверить body, затем добавить вход кадра и код. */
FVM_Result compile(FVM_AVM2Movie &movie, unsigned int frame, const FVM_ABCBody &body,
                   const Constants &constants, bool returns_void, size_t limit)
{
    if (!body.code_size || !body.local_count)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (body.initial_scope || body.exception_count || body.trait_count)
    {
        return FVM_UNSUPPORTED;
    }
    const size_t prior = movie.entries.size() * sizeof(Entry) + movie.instructions.size() * sizeof(Instruction);
    if (prior > limit || sizeof(Entry) > limit - prior)
    {
        return FVM_OUT_OF_MEMORY;
    }
    limit -= prior + sizeof(Entry);
    const size_t slot_limit = limit / sizeof(FVM_Value);
    if (body.local_count > slot_limit || body.max_stack > slot_limit - body.local_count ||
        body.max_scope > slot_limit - body.local_count - body.max_stack)
    {
        return FVM_OUT_OF_MEMORY;
    }
    const size_t slots = (size_t)body.local_count + (size_t)body.max_stack + (size_t)body.max_scope;
    limit -= slots * sizeof(FVM_Value);
    const size_t width = sizeof(Record) + sizeof(Depth) + sizeof(size_t) + sizeof(Instruction);
    if (body.code_size > limit / width)
    {
        return FVM_OUT_OF_MEMORY;
    }
    FVM_ABCReader reader(body.code, body.code_size, 0);
    fvm_detail::vector<Record> records;
    while (reader.offset() < body.code_size)
    {
        Record record;
        const FVM_Result result = decode(reader, body, constants, record);
        if (result != FVM_OK)
        {
            return result;
        }
        if (returns_void && record.op.opcode == ReturnValue)
        {
            return FVM_INVALID_ARGUMENT;
        }
        records.push_back(record);
    }
    for (size_t i = 0; i < records.size(); ++i)
    {
        Instruction &ins = records[i].op;
        if (branches(ins.opcode))
        {
            ins.index = instruction_at(records, ins.index);
            if (ins.index == records.size())
            {
                return FVM_INVALID_ARGUMENT;
            }
        }
    }
    const FVM_Result result = verify_depths(body, records);
    if (result != FVM_OK)
    {
        return result;
    }
    const Entry entry = {frame, movie.instructions.size(), (size_t)body.local_count, (size_t)body.max_stack,
                         (size_t)body.max_scope};
    for (size_t i = 0; i < records.size(); ++i)
    {
        movie.instructions.push_back(records[i].op);
    }
    movie.entries.push_back(entry);
    return FVM_OK;
}
}


/* EN/RU: See initializer.hpp. / См. initializer.hpp. */
FVM_Result fvm_avm2_prepare(FVM_AVM2Movie &movie, unsigned int frame, const unsigned char *data,
                           size_t size, const FVM_ABCLayout &layout, size_t limit)
{
    if (!layout.script_count || layout.class_count || layout.script_count != layout.method_count ||
        layout.method_count != layout.body_count)
    {
        return FVM_UNSUPPORTED;
    }
    const size_t method_width = sizeof(FVM_ABCBody) + sizeof(FVM_ABCMethod) + sizeof(unsigned char);
    if (layout.method_count > limit / method_width)
    {
        return FVM_OUT_OF_MEMORY;
    }
    limit -= (size_t)layout.method_count * method_width;
    Constants constants;
    FVM_Result result = read_constants(data, size, layout, limit, constants);
    if (result != FVM_OK)
    {
        return result;
    }
    fvm_detail::vector<FVM_ABCBody> bodies(layout.method_count);
    fvm_detail::vector<FVM_ABCMethod> signatures(layout.method_count);
    fvm_detail::vector<unsigned char> used(layout.method_count);
    size_t methods = layout.methods;
    size_t at = layout.bodies;
    for (size_t i = 0; i < bodies.size(); ++i)
    {
        FVM_ABCMethod &method = signatures[i];
        FVM_ABCBody body;
        if (fvm_abc_read_method(data, size, methods, method) != FVM_OK ||
            fvm_abc_read_body(data, size, layout.method_count, at, body) != FVM_OK || bodies[body.method].code)
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (method.return_type && method.return_type >= constants.public_names.size())
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (method.parameters || method.flags ||
            (method.return_type && constants.public_names[method.return_type] != VoidName))
        {
            return FVM_UNSUPPORTED;
        }
        bodies[body.method] = body;
    }
    at = layout.scripts;
    unsigned long initializer = 0;
    for (unsigned long i = 0; i < layout.script_count; ++i)
    {
        unsigned long traits;
        if (fvm_abc_read_script(data, size, layout.method_count, at, initializer, &traits) != FVM_OK || used[initializer])
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (traits)
        {
            return FVM_UNSUPPORTED;
        }
        used[initializer] = 1;
    }
    /* The final script is the ABC entry point. Empty exports give the other scripts no bindings. */
    return compile(movie, frame, bodies[initializer], constants, signatures[initializer].return_type != 0, limit);
}
