/* Copyright (c) 2026 bhgv
 * EN: Resolve ABC switches and protected ranges to verified instruction boundaries.
 * RU: Связать переключатели и защищённые диапазоны ABC с границами инструкций.
 */
#include "instruction_decode.hpp"

namespace fvm_avm2
{
namespace
{


/* EN: Find an exact opcode boundary, returning the instruction count on a miss.
 * RU: Найти точную границу команды, вернув число команд при отсутствии. */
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


/* EN: Save a checked displacement from the switch opcode.
 * RU: Записать проверенное смещение от начала переключателя. */
bool switch_target(fvm_detail::vector<size_t> &targets, size_t offset, long delta, size_t code_size)
{
    const long position = static_cast<long>(offset) + delta;
    if (position < 0 || static_cast<size_t>(position) >= code_size)
    {
        return false;
    }
    targets.push_back(static_cast<size_t>(position));
    return true;
}


/* EN: Link the optional QName of a catch variable as the scope's slot 1.
 * RU: Связать необязательное QName переменной перехвата со слотом 1 области. */
FVM_Result catch_slot(Linker &linker, const Block &block, unsigned long name, ExceptionHandler &handler)
{
    const Names &pool = block.constants.names;
    if (name >= pool.values.size() || !pool.values[name].qualified || !pool.values[name].text)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const Name &qualified = pool.values[name];
    const FVM_Value &text = block.constants.strings[qualified.text];
    const size_t length = fvm_value_string_size(&text);
    if (!length || length >= linker.lookup_budget)
    {
        return length ? FVM_OUT_OF_MEMORY : FVM_INVALID_ARGUMENT;
    }
    linker.lookup_budget -= length + 1;
    const TraitKey key = {pool.spaces[qualified.space].id, text.string, length};
    const Slot slot = {handler.type, FVM_AVM2_NO_CLASS, handler.klass, false, false, false, FVM_Value()};
    ActivationSlot field = {key, 1, slot};
    default_value(handler.type, field.slot.initial);
    handler.slot = linker.movie.activation_slots.size();
    linker.movie.activation_slots.push_back(field);
    return FVM_OK;
}


/* EN: Resolve ordered handler types and protected byte ranges for one method.
 * RU: Разрешить типы обработчиков и защищённые диапазоны байтов метода. */
FVM_Result link_handlers(Linker &linker, const Block &block, ScriptLink &script, const FVM_ABCBody &body, Method &method,
                         const fvm_detail::vector<Record> &records, size_t temporary)
{
    FVM_AVM2Movie &movie = linker.movie;
    method.handlers = movie.handlers.size();
    method.handler_count = body.exception_count;
    const size_t retained = plan_size(movie);
    const size_t width = sizeof(ExceptionHandler) + sizeof(ActivationSlot);
    if (retained > linker.limit || temporary > linker.limit - retained ||
        body.exception_count > (linker.limit - retained - temporary) / width)
    {
        return FVM_OUT_OF_MEMORY;
    }
    FVM_ABCReader reader(block.source.data, block.source.size, body.exceptions);
    for (size_t i = 0; i < method.handler_count; ++i)
    {
        unsigned long from, to, target, type, name;
        if (!reader.number(from) || !reader.number(to) || !reader.number(target) ||
            !reader.number(type) || !reader.number(name) || !body.max_stack)
        {
            return FVM_INVALID_ARGUMENT;
        }
        ExceptionHandler handler;
        handler.first = instruction_at(records, from);
        handler.end = instruction_at(records, to);
        handler.target = instruction_at(records, target);
        handler.slot = FVM_AVM2_NO_SLOT;
        if (handler.first == records.size() || handler.target == records.size() ||
            (handler.end == records.size() && to != body.code_size))
        {
            return FVM_INVALID_ARGUMENT;
        }
        const size_t reserved = temporary + (method.handler_count - i) * width;
        FVM_Result result = resolve_runtime_type(linker, block, script, type, reserved, handler.type, handler.klass);
        if (result != FVM_OK || handler.type == VoidType)
        {
            return result == FVM_OK ? FVM_INVALID_ARGUMENT : result;
        }
        if (name)
        {
            result = catch_slot(linker, block, name, handler);
            if (result != FVM_OK)
            {
                return result;
            }
        }
        movie.handlers.push_back(handler);
    }
    return FVM_OK;
}
}


/* EN/RU: See instruction_decode.hpp. / См. instruction_decode.hpp. */
FVM_Result decode_switch(FVM_ABCReader &reader, const FVM_ABCBody &body, Linker &linker,
                         size_t temporary, Record &record)
{
    long fallback;
    unsigned long last_case;
    if (!reader.signed24(fallback) || !reader.number(last_case) || last_case + 1 > reader.remaining() / 3)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const size_t retained = plan_size(linker.movie);
    if (retained > linker.limit || temporary > linker.limit - retained ||
        last_case + 2 > (linker.limit - retained - temporary) / sizeof(size_t))
    {
        return FVM_OUT_OF_MEMORY;
    }
    fvm_detail::vector<size_t> &targets = linker.movie.switch_targets;
    record.op.index = targets.size();
    record.op.arguments = last_case + 2;
    record.pops = 1;
    if (!switch_target(targets, record.offset, fallback, body.code_size))
    {
        return FVM_INVALID_ARGUMENT;
    }
    for (unsigned long i = 0; i <= last_case; ++i)
    {
        long delta;
        if (!reader.signed24(delta) || !switch_target(targets, record.offset, delta, body.code_size))
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    return FVM_OK;
}


/* EN/RU: See instruction_decode.hpp. / См. instruction_decode.hpp. */
FVM_Result link_control_flow(Linker &linker, const Block &block, ScriptLink &script, const FVM_ABCBody &body, Method &method,
                             fvm_detail::vector<Record> &records, size_t temporary)
{
    const FVM_Result result = link_handlers(linker, block, script, body, method, records, temporary);
    if (result != FVM_OK)
    {
        return result;
    }
    for (size_t i = 0; i < records.size(); ++i)
    {
        Instruction &ins = records[i].op;
        if (is_relative_branch(ins.opcode))
        {
            const bool terminal_jump = ins.opcode == Jump && ins.index == body.code_size;
            ins.index = instruction_at(records, ins.index);
            if (ins.index == records.size() && !terminal_jump)
            {
                return FVM_INVALID_ARGUMENT;
            }
        }
        else if (ins.opcode == LookUpSwitch)
        {
            for (size_t j = ins.index; j < ins.index + ins.arguments; ++j)
            {
                size_t &target = linker.movie.switch_targets[j];
                target = instruction_at(records, target);
                if (target == records.size())
                {
                    return FVM_INVALID_ARGUMENT;
                }
            }
        }
        else if (ins.opcode == NewCatch)
        {
            ins.index += method.handlers;
        }
    }
    return FVM_OK;
}
}
