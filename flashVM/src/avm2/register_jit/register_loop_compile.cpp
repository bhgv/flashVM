/* Copyright (c) 2026 bhgv
 * EN: Translate verified AVM2 operand-stack operations into explicit register definitions.
 * RU: Переводить операции проверенного стека AVM2 в явные определения регистров.
 */
#include "register_lowering.hpp"
#include "register_budget.hpp"
#ifdef FVM_AVM2_NATIVE_REGISTER_LOOPS
#include "../class_layout.hpp"
#include "../core_members.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>

namespace fvm_avm2
{

namespace
{

/* EN: Identify a canonical Number representing one signed word.
 * RU: Определить каноническое значение Number, представляющее знаковое слово. */
bool exact_word(double number, int32_t &word)
{
    if (!(number >= std::numeric_limits<int32_t>::min() && number <= std::numeric_limits<int32_t>::max()) ||
        (number == 0 && std::signbit(number)))
    {
        return false;
    }
    word = static_cast<int32_t>(number);
    return static_cast<double>(word) == number;
}
}

/* EN/RU: See register_loop.hpp. / См. register_loop.hpp. */
bool register_word(const FVM_Value &value, int32_t &word)
{
    return value.type == FVM_VALUE_NUMBER && !value.metatable && exact_word(value.number, word);
}

/* EN/RU: See register_loop.hpp. / См. register_loop.hpp. */
bool register_word_result(const RegisterInstruction &instruction)
{
    int32_t unused;
    return (instruction.opcode >= RegisterAdd && instruction.opcode <= RegisterSignedWord) ||
        (instruction.opcode == RegisterLiteral && exact_word(instruction.literal, unused));
}

/* EN/RU: See register_lowering.hpp. / См. register_lowering.hpp. */
bool prepare_register_predicate(Opcode opcode, Opcode previous, RegisterCondition &condition, bool &fused)
{
    fused = false;
    if (opcode == IfTrue || opcode == IfFalse)
    {
        fused = previous == LessThan || previous == LessEqual || previous == GreaterThan ||
            previous == GreaterEqual || previous == Equals || previous == StrictEquals;
        if (!fused)
        {
            condition.predicate = opcode == IfTrue ? RegisterNonzero : RegisterZero;
            condition.unordered = opcode == IfFalse;
            return true;
        }
        switch (previous)
        {
        case LessThan: opcode = opcode == IfTrue ? IfLessThan : IfNotLessThan; break;
        case LessEqual: opcode = opcode == IfTrue ? IfLessEqual : IfNotLessEqual; break;
        case GreaterThan: opcode = opcode == IfTrue ? IfGreaterThan : IfNotGreaterThan; break;
        case GreaterEqual: opcode = opcode == IfTrue ? IfGreaterEqual : IfNotGreaterEqual; break;
        default: opcode = opcode == IfTrue ? IfEqual : IfNotEqual; break;
        }
    }
    condition.unordered = (opcode >= IfNotLessThan && opcode <= IfNotGreaterEqual) ||
        opcode == IfNotEqual || opcode == IfStrictNotEqual;
    RegisterPredicate &kind = condition.predicate;
    switch (opcode)
    {
    case IfLessThan: case IfNotGreaterEqual: kind = RegisterLess; return true;
    case IfLessEqual: case IfNotGreaterThan: kind = RegisterLessEqual; return true;
    case IfGreaterThan: case IfNotLessEqual: kind = RegisterGreater; return true;
    case IfGreaterEqual: case IfNotLessThan: kind = RegisterGreaterEqual; return true;
    case IfEqual: case IfStrictEqual: kind = RegisterEqual; return true;
    case IfNotEqual: case IfStrictNotEqual: kind = RegisterNotEqual; return true;
    default: return false;
    }
}

/* EN/RU: See register_lowering.hpp. / См. register_lowering.hpp. */
bool lower_register_operation(RegisterLowering &state, const Instruction &ins)
{
    if (state.loop.bounded_calls)
    {
        const bool call = ins.opcode == CallStatic || (state.loop.result_count && ins.opcode == CallProperty);
        return call ? lower_register_call(state, ins) : lower_register_scalar(state, ins);
    }
    if ((ins.opcode == GetProperty || ins.opcode == CallProperty) && lower_borrowed_text(state, ins))
    {
        return true;
    }
    switch (ins.opcode)
    {
    case GetProperty:
        return lower_register_field(state, ins) || (state.loop.sliced && lower_register_call(state, ins));
    case GetSlot: case SetSlot: case SetProperty:
        return lower_register_field(state, ins);
    case CallProperty: case CallPropVoid:
        return lower_register_call(state, ins);
    case CallStatic:
        return state.forward_receivers && lower_register_call(state, ins);
    default:
        return lower_register_scalar(state, ins);
    }
}

/* EN/RU: See register_lowering.hpp. / См. register_lowering.hpp. */
bool prepare_register_branch(const Instruction *code, size_t first, size_t end,
                             size_t &body_end, RegisterCondition &condition)
{
    bool fused = false;
    condition.left = condition.right = NoRegisterValue;
    if (!prepare_register_predicate(code[end].opcode, first < end ? code[end - 1].opcode : Nop, condition, fused))
    {
        return false;
    }
    body_end = end - static_cast<size_t>(fused);
    return true;
}


/* EN/RU: See register_lowering.hpp. / См. register_lowering.hpp. */
bool take_register_branch(RegisterLowering &state, RegisterCondition &condition)
{
    const size_t arity = condition.predicate == RegisterNonzero || condition.predicate == RegisterZero ? 1 : 2;
    if (state.stack.size() != arity || !register_scalar_operands(state, arity))
    {
        return false;
    }
    condition.left = state.stack[0].word;
    if (arity == 2)
    {
        condition.right = state.stack.back().word;
    }
    state.stack.clear();
    return true;
}


/* EN: Keep every guarded receiver invariant across the entire graph.
 * RU: Сохранять неизменными всех проверенных получателей графа. */
bool stable_register_inputs(const RegisterLowering &state)
{
    const RegisterLoop &loop = state.loop;
    for (size_t i = 0; i < loop.fields.size() + loop.calls.size(); ++i)
    {
        const size_t receiver = i < loop.fields.size() ? loop.fields[i].receiver :
            loop.calls[i - loop.fields.size()].receiver;
        const size_t home = state.by_local[receiver];
        if (home != NoRegisterValue && loop.homes[home].written)
        {
            return false;
        }
    }
    for (size_t i = 0; i < loop.borrows.size(); ++i)
    {
        const size_t home = state.by_local[loop.borrows[i].local];
        if (home != NoRegisterValue && loop.homes[home].written)
        {
            return false;
        }
    }
    for (fvm_detail::map<size_t, size_t>::const_iterator i = state.by_length.begin(); i != state.by_length.end(); ++i)
    {
        const size_t home = state.by_local[i->first];
        if (home != NoRegisterValue && loop.homes[home].written)
        {
            return false;
        }
    }
    for (size_t i = 0; i < loop.texts.size(); ++i)
    {
        const size_t home = state.by_local[loop.texts[i].local];
        if (home != NoRegisterValue && loop.homes[home].written)
        {
            return false;
        }
    }
    for (size_t i = 0; i < loop.count_ranges.size(); ++i)
    {
        const RegisterCountRange &range = loop.count_ranges[i];
        const size_t locals[] = {range.initial.local, range.limit.local};
        for (size_t j = 0; j < sizeof(locals) / sizeof(*locals); ++j)
        {
            if (locals[j] != NoRegisterValue && loop.homes[state.by_local[locals[j]]].written)
            {
                return false;
            }
        }
    }
    return true;
}

namespace
{


/* EN: Select the original constant-work path for a linear body.
 * RU: Для линейного тела выбрать прежний путь с постоянным числом команд. */
bool body(const Instruction *operations, size_t first, size_t last, RegisterLowering &state)
{
    register_index_inputs(state, operations, first, last);
    bool branching = operations[last].opcode == Jump;
    for (size_t i = first; !branching && i < last; ++i)
    {
        branching = is_relative_branch(operations[i].opcode);
    }
    RegisterLoop &loop = state.loop;
    const bool accepted = branching ? lower_register_flow(state, operations, first, last + 1) :
        lower_register_block(state, operations, first, last, true, loop.condition);
    if (!branching)
    {
        loop.maximum_work.fixed = last + 1 - first + loop.inline_work;
        if (!combine_register_work(loop, WorkAdd, loop.maximum_work, loop.routed_work))
        {
            return false;
        }
        if (accepted && (loop.routed_work.fixed || loop.routed_work.expression))
        {
            const RegisterBlock block = {loop.instructions.size(), loop.condition, 0, 1,
                last + 1 - first + loop.inline_work, loop.routed_work, loop.inline_work, 0, 0, false, false};
            loop.blocks.push_back(block);
            for (size_t i = 0; i < loop.homes.size(); ++i)
            {
                loop.homes[i].read_before_write = true;
            }
        }
    }
    return accepted && (loop.blocks.empty() || loop.texts.empty()) && !loop.homes.empty() &&
        register_index_exits(loop) && stable_register_inputs(state);
}

#include "register_sliced_values.inc"


/* EN: Keep locals in the word lane when a word operator updates them and every store is Int32.
 * RU: Оставить локальные значения в целочисленном пути при обновлении операцией Int32 и всех записях Int32. */
void assign_word_homes(RegisterLoop &loop)
{
    fvm_detail::vector<unsigned char> is_word(loop.values);
    fvm_detail::vector<unsigned char> word_operator(loop.values);
    fvm_detail::vector<unsigned char> word_update(loop.homes.size());
    fvm_detail::vector<unsigned char> word_input(loop.homes.size());
    fvm_detail::map<size_t, bool> count_inputs;
    for (size_t i = 0; i < loop.count_ranges.size(); ++i)
    {
        const RegisterCountRange &range = loop.count_ranges[i];
        count_inputs[range.initial.local] = true;
        count_inputs[range.limit.local] = true;
    }
    for (size_t i = 0; i < loop.homes.size(); ++i)
    {
        RegisterHome &home = loop.homes[i];
        home.word = home.written && home.source != DirectFieldSource;
        word_input[i] = home.source == LocalSource && home.slot != NoRegisterValue &&
            count_inputs.find(home.slot) != count_inputs.end();
    }
    for (size_t i = 0; i < loop.instructions.size(); ++i)
    {
        const RegisterInstruction &ins = loop.instructions[i];
        if (ins.opcode == RegisterWrite)
        {
            RegisterHome &home = loop.homes[ins.home];
            home.word = home.word && is_word[ins.left];
            word_update[ins.home] = word_update[ins.home] || word_operator[ins.left];
        }
        else if (ins.output != NoRegisterValue)
        {
            is_word[ins.output] = register_word_result(ins) ||
                (ins.opcode == RegisterRead && word_input[ins.home]);
            word_operator[ins.output] = ins.opcode >= RegisterAdd && ins.opcode <= RegisterSignedWord;
        }
    }
    for (size_t i = 0; i < loop.homes.size(); ++i)
    {
        RegisterHome &home = loop.homes[i];
        home.word = home.source == ReceiverSource || home.source == InlineReceiverSource ||
            word_input[i] || (home.word && word_update[i]);
    }
}


/* [GC:] EN: Record observable writes in home order, with execution flags
 * for path-dependent values. Temporary inline homes stay in machine storage.
 * RU: Записать наблюдаемые записи по порядку слотов с флагами исполнения
 * для условных значений. Временные слоты остаются в машинном буфере. */
void register_publications(const RegisterLoop &loop, fvm_detail::vector<RegisterPublication> &map)
{
    if (loop.returns && !loop.sliced)
    {
        return;
    }
    for (size_t i = 0; i < loop.homes.size(); ++i)
    {
        const RegisterHome &home = loop.homes[i];
        if (!home.written || home.source == DirectFieldSource || home.source == InlineSource ||
            home.source == InlineReceiverSource || (loop.sliced && home.slot == NoRegisterValue))
        {
            continue;
        }
        const bool conditional = home.source == TrueLocalSource || home.source == FalseLocalSource ||
            (loop.sliced && (home.source == FieldSource || home.source == ReceiverSource));
        const RegisterPublication entry = {static_cast<uint32_t>(i + 1), conditional ? loop.write_predicates[i] : 0};
        map.push_back(entry);
    }
}

}


#include "register_class_versions.inc"


/* EN: Own one emitted region and store the data needed by its guarded entry.
 * RU: Удержать выпущенный участок и записать данные, необходимые для проверок на входе. */
void emit_register_region(RegisterLowering &state, FVM_JitCode &parent, RegisterLoopGate &gate,
                 size_t first, size_t exit, size_t &available_actions, size_t &code_left)
{
    RegisterLoop &loop = state.loop;
    fvm_detail::vector<unsigned int> resume_pcs;
    for (size_t i = 0; i < loop.index_exits.size(); ++i)
    {
        const unsigned int pc = static_cast<unsigned int>(loop.index_exits[i].pc);
        /* EN: A miss at entry falls through to the original instruction. A
         * route to first would retry the same gate without guest progress.
         * RU: При отказе на входе выполняется исходная команда. Переход на
         * first повторил бы вход в участок без выполнения гостевых команд. */
        if (pc != first && (resume_pcs.empty() || resume_pcs.back() != pc))
        {
            resume_pcs.push_back(pc);
        }
    }
    if (!loop.blocks.empty() && loop.blocks[0].resume_pc)
    {
        resume_pcs.push_back(loop.blocks[0].resume_pc);
    }
    for (size_t i = 1; i < loop.slices.size(); ++i)
    {
        if (loop.slices[i].work)
        {
            resume_pcs.push_back(loop.slices[i].pc);
        }
    }
    const size_t resumes = resume_pcs.size();
    if (resumes >= available_actions)
    {
        return;
    }
    if (!loop.sliced)
    {
        prepare_register_fields(loop);
    }
    if (loop.binary64)
    {
        assign_word_homes(loop);
        if (loop.sliced)
        {
            propagate_sliced_words(state);
            forward_sliced_locals(loop);
        }
    }
    fold_word_literals(loop);
    const size_t child_index = parent.blocks.size();
    parent.blocks.push_back(FVM_JitBlock(0, first));
    FVM_JitCode *child = new FVM_JitCode;
    parent.blocks.back().code = child;
    const bool deferred_calls = loop.once && !loop.sliced && !loop.calls.empty() && resumes == 0 && !loop.indexed &&
        loop.fields.empty() && loop.borrows.empty() && loop.texts.empty() && !loop.unary && !loop.binary;
    const RegisterClassVersion general = RegisterClassVersion();
    RegisterLoopHeader header = {exit, loop.maximum_work, 0, loop.homes.size(), loop.binary64,
                                 loop.fields.size(), loop.field_uses.size(), loop.calls.size(), loop.inline_labels ? 1 : loop.inline_work,
                                 loop.inline_bytes, loop.inline_depth, loop.borrows.size(),
                                 !loop.blocks.empty(), loop.once, loop.unary || loop.binary, deferred_calls,
                                 loop.returns, loop.return_cell, loop.texts.size(),
                                 !loop.inline_cycles.empty(), loop.count_ranges.size(), loop.work_expressions.size(),
                                 0, 0, loop.indexed, 0, 0, loop.sliced, 0, state.forward_receivers != 0,
                                 !state.receiver_choices.empty(), state.specialization ? *state.specialization : general};
    /* EN: Verification appends marks in body order. An inherited line has no stop
     * at this opcode. A debugfile change may clear the source before the region ends.
     * RU: Верификатор добавляет метки по порядку тела. Наследование строки не создаёт
     * точки остановки на команде. Смена файла может обнулить источник до конца участка. */
    for (size_t pc = first; pc < exit; ++pc)
    {
        const Instruction &ins = state.movie.instructions[state.method.first + pc];
        if (ins.source && state.movie.source_locations[ins.source - 1].offset == ins.offset)
        {
            if (!header.first_mark)
            {
                header.first_mark = ins.source;
            }
            header.last_mark = ins.source;
        }
    }
    const bool emitted = loop.binary64 ? emit_number_loop(loop, *child, header.words, code_left) :
        emit_register_loop(loop, *child, header.words, code_left);
    if (!emitted)
    {
        delete child;
        parent.blocks.pop_back();
        return;
    }
    code_left -= child->bytes;
    available_actions -= resumes + 1;
    const size_t homes = loop.homes.size() * sizeof(RegisterHome);
    const size_t fields = loop.fields.size() * sizeof(RegisterField);
    const size_t uses = loop.field_uses.size() * sizeof(RegisterFieldUse);
    const size_t calls = loop.calls.size() * sizeof(RegisterCall);
    const size_t borrows = loop.borrows.size() * sizeof(RegisterBorrow);
    const size_t texts = loop.texts.size() * sizeof(RegisterText);
    const size_t ranges = loop.count_ranges.size() * sizeof(RegisterCountRange);
    const size_t prices = loop.work_expressions.size() * sizeof(RegisterWorkExpression);
    const size_t fixed = sizeof(header) + homes + fields + uses + calls + borrows + texts;
    fvm_detail::vector<RegisterPublication> publication_map;
    register_publications(loop, publication_map);
    const size_t publication_offset = fixed + ranges + prices;
    const size_t publications = publication_map.size() * sizeof(RegisterPublication);
    const size_t resume_offset = publication_offset + publications;
    header.publication_offset = static_cast<unsigned int>(publication_offset);
    header.publications = static_cast<unsigned int>(publication_map.size());
    child->source.resize(resume_offset + resumes * sizeof(unsigned int));
    unsigned char *const source = child->source.begin();
    std::memcpy(source, &header, sizeof(header));
    if (homes)
    {
        std::memcpy(source + sizeof(header), loop.homes.begin(), homes);
    }
    if (fields)
    {
        std::memcpy(source + sizeof(header) + homes, loop.fields.begin(), fields);
    }
    if (uses)
    {
        std::memcpy(source + sizeof(header) + homes + fields, loop.field_uses.begin(), uses);
    }
    if (calls)
    {
        std::memcpy(source + sizeof(header) + homes + fields + uses, loop.calls.begin(), calls);
    }
    if (borrows)
    {
        std::memcpy(source + sizeof(header) + homes + fields + uses + calls, loop.borrows.begin(), borrows);
    }
    if (texts)
    {
        std::memcpy(source + sizeof(header) + homes + fields + uses + calls + borrows, loop.texts.begin(), texts);
    }
    if (ranges)
    {
        std::memcpy(source + fixed, loop.count_ranges.begin(), ranges);
    }
    if (prices)
    {
        std::memcpy(source + fixed + ranges, loop.work_expressions.begin(), prices);
    }
    if (publications)
    {
        std::memcpy(source + publication_offset, publication_map.begin(), publications);
    }
    if (resumes)
    {
        std::memcpy(source + resume_offset, resume_pcs.begin(), resumes * sizeof(unsigned int));
    }
    gate.resumes = resumes;
    gate.exit = header.exit;
    gate.child = child_index;
    if (!state.specialization && loop.sliced && !loop.calls.empty() && !state.forward_receivers && (loop.returns || !loop.once))
    {
        compile_register_versions(state, *child, gate, first, available_actions, code_left);
    }
}

#include "register_loop_selection.inc"

}
#endif
