/* Copyright (c) 2026 bhgv
 * EN: Decode the eager initializer instruction set and verify control-flow depths.
 * RU: Декодировать инструкции и проверить глубины стеков на переходах.
 */
#include "instruction_decode.hpp"
#include "abc_ids.h"
#include <algorithm>

namespace
{
using namespace fvm_avm2;


/* EN: Order local declarations for lookup by register and current byte offset.
 * RU: Упорядочить объявления для поиска по регистру и смещению команды. */
bool local_before(const DebugLocal &a, const DebugLocal &b)
{
    return a.slot < b.slot || (a.slot == b.slot && a.offset < b.offset);
}


/* EN: Check whether metadata fits while the verifier's temporary tables are live.
 * RU: Проверить лимит для метаданных с учётом временных таблиц верификатора. */
bool fits_metadata(const Linker &linker, size_t temporary, size_t size)
{
    const size_t retained = plan_size(linker.movie);
    return retained <= linker.limit && temporary <= linker.limit - retained &&
        size <= linker.limit - retained - temporary;
}


/* EN: Stack heights at an instruction entry, or unseen for an unreached entry.
 * RU: Глубины стеков на входе в инструкцию либо признак непосещённого входа. */
struct Depth
{
    size_t stack; /* Operand depth. */
    size_t scope; /* Scope depth. */
    size_t with_path; /* Interned chain of active pushwith positions. */
    bool seen;    /* Whether a predecessor reached this entry. */
    bool super_called; /* Whether the constructor has already initialized its base. */
};


/* EN: Sparse dynamic-scope chain used to compare reachable control-flow joins.
 * RU: Разреженная цепочка динамических областей для сравнения входов в блоки. */
struct WithPath
{
    size_t parent; /* Previous active dynamic scope, or zero. */
    size_t depth;  /* One-based position in the local scope stack. */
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
        return prior.stack == next.stack && prior.scope == next.scope &&
            prior.with_path == next.with_path && prior.super_called == next.super_called;
    }
    prior = next;
    pending.push_back(target);
    return true;
}


/* EN: Verify reachable stack, scope and constructor states and record required outer scopes.
 * scope_padding bounds the implicit scopes that a compiler counts twice.
 * RU: Проверить стеки и состояние конструктора на достижимых переходах, учесть внешние области.
 * scope_padding ограничивает неявные области, учтённые компилятором дважды. */
FVM_Result verify_depths(Linker &linker, Method &method, const FVM_ABCBody &body,
                         const fvm_detail::vector<Record> &records, bool constructor, size_t scope_padding)
{
    const FVM_AVM2Movie &movie = linker.movie;
    /* EN: The player creates these direct native bases before the ABC body starts.
     * RU: Плеер создаёт эти непосредственные нативные базы до запуска тела ABC. */
    const Class *klass = constructor ? &movie.classes[method.klass] : 0;
    const bool requires_super = klass && (klass->base_class != FVM_AVM2_NO_CLASS || klass->external_base.movie ||
        (klass->base != NativeObject && klass->base != NativeShape &&
         klass->base != NativeSprite && klass->base != NativeMovieClip));
    fvm_detail::vector<Depth> depths(records.size());
    fvm_detail::vector<size_t> pending;
    fvm_detail::vector<WithPath> paths;
    fvm_detail::map<fvm_detail::string, size_t> by_scope;
    const Depth start = {0, 0, 0, true, false};
    join(0, start, depths, pending);
    const Depth caught = {1, 0, 0, true, constructor};
    for (size_t work = 0; work < pending.size(); ++work)
    {
        const size_t index = pending[work];
        const Record &record = records[index];
        Depth next = depths[index];
        if (next.stack < record.pops || (record.scope_delta < 0 && !next.scope) ||
            (record.op.opcode == GetScopeObject && record.op.index >= next.scope) ||
            ((record.op.opcode == GetGlobalScope || record.op.opcode == GetGlobalSlot ||
                record.op.opcode == SetGlobalSlot) && !body.initial_scope && !next.scope))
        {
            return FVM_INVALID_ARGUMENT;
        }
        const size_t handlers = can_throw(record.op.opcode) ? method.handler_count : 0;
        if (handlers > linker.lookup_budget)
        {
            return FVM_OUT_OF_MEMORY;
        }
        linker.lookup_budget -= handlers;
        for (size_t i = method.handlers; i < method.handlers + handlers; ++i)
        {
            const ExceptionHandler &handler = movie.handlers[i];
            if (index >= handler.first && index < handler.end &&
                (caught.stack > body.max_stack || !join(handler.target, caught, depths, pending)))
            {
                return FVM_INVALID_ARGUMENT;
            }
        }
        if ((record.needs_with && !next.with_path && method.enclosing == FVM_AVM2_NO_METHOD) ||
            (record.op.opcode == NewClass && next.with_path))
        {
            return FVM_UNSUPPORTED;
        }
        if (record.op.opcode == NewFunction)
        {
            const size_t declared = body.initial_scope + next.scope;
            const size_t captured = record.op.arguments;
            if (captured < next.scope || captured > declared || declared - captured > scope_padding)
            {
                return FVM_INVALID_ARGUMENT;
            }
            const size_t outer_needed = captured - next.scope;
            if (outer_needed > method.outer_required)
            {
                method.outer_required = outer_needed;
            }
        }
        next.stack = next.stack - record.pops + record.pushes;
        if (record.scope_delta > 0)
        {
            ++next.scope;
            if (record.op.opcode == PushWith)
            {
                const size_t parts[] = {next.with_path, next.scope};
                const fvm_detail::string key(reinterpret_cast<const char *>(parts), sizeof(parts));
                size_t &id = by_scope[key];
                if (!id)
                {
                    const WithPath path = {next.with_path, next.scope};
                    paths.push_back(path);
                    id = paths.size();
                }
                next.with_path = id;
            }
        }
        else if (record.scope_delta < 0)
        {
            if (next.with_path && paths[next.with_path - 1].depth == next.scope)
            {
                next.with_path = paths[next.with_path - 1].parent;
            }
            --next.scope;
        }
        if (next.stack > body.max_stack || next.scope > body.max_scope - body.initial_scope)
        {
            return FVM_INVALID_ARGUMENT;
        }
        const Opcode opcode = record.op.opcode;
        if (opcode == ConstructSuper)
        {
            if (next.super_called)
            {
                return FVM_INVALID_ARGUMENT;
            }
            next.super_called = true;
        }
        if (opcode == Throw)
        {
            continue;
        }
        if (opcode == ReturnVoid || opcode == ReturnValue)
        {
            // EN: Returning discards the frame, including a pending finally selector.
            // RU: Возврат удаляет весь кадр, включая ожидающий селектор finally.
            if (requires_super && !next.super_called)
            {
                return FVM_INVALID_ARGUMENT;
            }
            continue;
        }
        if (opcode == LookUpSwitch)
        {
            for (size_t i = record.op.index; i < record.op.index + record.op.arguments; ++i)
            {
                if (!join(movie.switch_targets[i], next, depths, pending))
                {
                    return FVM_INVALID_ARGUMENT;
                }
            }
            continue;
        }
        if ((is_relative_branch(opcode) && !join(record.op.index, next, depths, pending)) ||
            (opcode != Jump && !join(index + 1, next, depths, pending)))
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    if (requires_super && method.handler_count)
    {
        // EN: A catch must not resume a constructor whose base was not yet initialized.
        // RU: Обработчик не должен возобновлять конструктор до инициализации базы.
        pending.resize(records.size());
        size_t before_super = 0;
        for (size_t i = 0; i < depths.size(); ++i)
        {
            before_super += depths[i].seen && !depths[i].super_called && can_throw(records[i].op.opcode);
            pending[i] = before_super;
        }
        for (size_t i = method.handlers; i < method.handlers + method.handler_count; ++i)
        {
            const ExceptionHandler &handler = movie.handlers[i];
            if (pending[handler.end - 1] != (handler.first ? pending[handler.first - 1] : 0))
            {
                return FVM_UNSUPPORTED;
            }
        }
    }
    return FVM_OK;
}


} // namespace


/* EN/RU: See prepare.hpp. / См. prepare.hpp. */
FVM_Result fvm_avm2_compile(Linker &linker, Block &block, size_t index)
{
    FVM_AVM2Movie &movie = linker.movie;
    const FVM_ABCBody &body = block.bodies[index];
    const FVM_ABCMethod &signature = block.signatures[index];
    if (!body.code_size ||
        body.local_count <= signature.parameters + ((signature.flags & FVM_ABC_METHOD_ARG_LOCAL) ? 1U : 0U))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const size_t method_index = block.base + index;
    Method &method = movie.methods[method_index];
    ScriptLink &script = block.scripts[method.entry - block.first_entry];
    const Class *klass = method.klass == FVM_AVM2_NO_CLASS ? 0 : &movie.classes[method.klass];
    if (method.enclosing == FVM_AVM2_NO_METHOD)
    {
        method.lexical_class = method.klass;
    }
    const bool constructor = klass && method_index == klass->instance_init;
    const bool static_init = klass && method_index == klass->static_init;
    const bool closure = method.enclosing != FVM_AVM2_NO_METHOD;
    const bool flex_activation = body.initial_scope > 1 &&
        (signature.flags & FVM_ABC_METHOD_ACTIVATION);
    const size_t outer_limit = klass || closure ? FVM_AVM2_CLASS_SCOPES : (flex_activation ? 2 : 1);
    if (body.initial_scope > outer_limit)
    {
        return FVM_UNSUPPORTED;
    }
    if (body.trait_count)
    {
        if (!(signature.flags & FVM_ABC_METHOD_ACTIVATION))
        {
            return FVM_INVALID_ARGUMENT;
        }
        const FVM_Result result = read_activation_traits(linker, block, script, body, method);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    if ((constructor || static_init) && method.result != AnyType && method.result != VoidType)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const size_t local_scopes = body.max_scope - body.initial_scope;
    const size_t prior = plan_size(movie);
    if (prior > linker.limit)
    {
        return FVM_OUT_OF_MEMORY;
    }
    const size_t free = linker.limit - prior;
    const size_t slot_limit = free / sizeof(FVM_Value);
    if (body.local_count > slot_limit || body.max_stack > slot_limit - body.local_count ||
        local_scopes > slot_limit - body.local_count - body.max_stack)
    {
        return FVM_OUT_OF_MEMORY;
    }
    const size_t slots = (size_t)body.local_count + (size_t)body.max_stack + local_scopes;
    const size_t width = sizeof(Record) + sizeof(Depth) + sizeof(size_t) + sizeof(Instruction);
    const size_t with_width = sizeof(WithPath) + 2 * sizeof(size_t) +
        sizeof(fvm_detail::map<fvm_detail::string, size_t>::entry);
    if (body.code_size > (free - slots * sizeof(FVM_Value)) / width)
    {
        return FVM_OUT_OF_MEMORY;
    }
    size_t temporary = slots * sizeof(FVM_Value) + body.code_size * width;
    FVM_ABCReader reader(body.code, body.code_size, 0);
    fvm_detail::vector<Record> records;
    size_t file = 0;
    unsigned int source = 0;
    method.debug_locals = movie.debug_locals.size();
    while (reader.offset() < body.code_size)
    {
        Record record;
        const FVM_Result result = decode_instruction(reader, body, linker, block, script, temporary, record);
        if (result != FVM_OK)
        {
            return result;
        }
        if (record.op.opcode == GetOuterScope && record.op.index >= method.outer_required)
        {
            method.outer_required = record.op.index + 1;
        }
        if (record.op.opcode == Debug)
        {
            if (record.op.index)
            {
                if (!fits_metadata(linker, temporary, sizeof(DebugLocal)))
                {
                    return FVM_OUT_OF_MEMORY;
                }
                const DebugLocal local = {block.constants.strings[record.op.index], record.op.offset,
                    static_cast<unsigned int>(record.op.arguments), record.op.literal.boolean != 0};
                movie.debug_locals.push_back(local);
            }
            record.op.opcode = Nop;
        }
        else if (record.op.opcode == DebugFile)
        {
            if (file != record.op.index)
            {
                file = record.op.index;
                source = 0;
            }
            record.op.opcode = Nop;
        }
        else if (record.op.opcode == DebugLine)
        {
            if (!file || !record.op.index)
            {
                source = 0;
            }
            else
            {
                if (!fits_metadata(linker, temporary, sizeof(SourceLocation)))
                {
                    return FVM_OUT_OF_MEMORY;
                }
                SourceLocation location;
                location.file = block.constants.strings[file];
                location.line = static_cast<unsigned int>(record.op.index);
                location.offset = record.op.offset;
                movie.source_locations.push_back(location);
                source = static_cast<unsigned int>(movie.source_locations.size());
            }
            record.op.opcode = Nop;
        }
        if (record.op.opcode == PushWith)
        {
            if (!fits_metadata(linker, temporary, with_width))
            {
                return FVM_OUT_OF_MEMORY;
            }
            temporary += with_width;
        }
        record.op.source = source;
        records.push_back(record);
    }
    method.debug_count = movie.debug_locals.size() - method.debug_locals;
    if (method.debug_count > 1)
    {
        std::sort(movie.debug_locals.begin() + method.debug_locals, movie.debug_locals.end(), local_before);
    }
    const FVM_Result flow = link_control_flow(linker, block, script, body, method, records, temporary);
    if (flow != FVM_OK)
    {
        return flow;
    }
    for (size_t i = 0; i < records.size(); ++i)
    {
        Instruction &ins = records[i].op;
        if (ins.opcode == CallStatic)
        {
            ins.index += block.base;
            if (movie.methods[ins.index].enclosing != FVM_AVM2_NO_METHOD)
            {
                return FVM_INVALID_ARGUMENT;
            }
            linker.enqueue(ins.index, script.entry);
        }
        else if (ins.opcode == NewFunction)
        {
            Method &target = movie.methods[ins.index];
            if (target.enclosing != method_index && target.entry != FVM_AVM2_NO_ENTRY)
            {
                return FVM_INVALID_ARGUMENT;
            }
            target.enclosing = method_index;
            target.lexical_class = method.lexical_class;
            linker.enqueue(ins.index, script.entry);
        }
        else if (ins.opcode == CallProperty || ins.opcode == CallPropLex || ins.opcode == CallPropVoid ||
                 ins.opcode == GetLex || ins.opcode == GetProperty)
        {
            const Property &property = movie.properties[ins.index];
            if (property.binding == MethodBinding)
            {
                linker.enqueue(property.target, property.entry);
            }
        }
    }
    /* EN: A class capture can include the script global twice. The capture
     * operation verifies the actual duplicate before dropping it.
     * RU: Захват класса может дважды включать глобальный объект скрипта.
     * При захвате повтор проверяется перед удалением. */
    size_t scope_padding = flex_activation ? FVM_ABC_FLEX_SCOPE_PADDING : klass ? 1U : 0U;
    /* EN: A script initializer may push its implicit global before capturing
     * the scope. The capture code checks the two values before sharing a slot.
     * RU: Инициализатор скрипта может повторно поместить неявный глобальный
     * объект в стек. При захвате совпадение проверяется по двум значениям. */
    if (method_index == movie.entries[method.entry].method && body.initial_scope == 1)
    {
        size_t first = 0;
        while (first < records.size() && records[first].op.opcode == Nop)
        {
            ++first;
        }
        if (first + 1 < records.size() && records[first].op.opcode == GetLocal && !records[first].op.index &&
            records[first + 1].op.opcode == PushScope)
        {
            scope_padding = 1;
        }
    }
    FVM_Result result = verify_depths(linker, method, body, records, constructor, scope_padding);
    if (result == FVM_OK)
    {
        result = verify_operand_types(linker, method, body, records, temporary);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    method.first = movie.instructions.size();
    method.length = records.size();
    method.code = body.code;
    method.code_size = body.code_size;
    method.locals = body.local_count;
    method.stack = body.max_stack;
    method.scopes = local_scopes;
    // EN: Flex can count parent interfaces in an empty cinit's declared scope.
    // RU: Flex может учитывать родительские интерфейсы в глубине области пустого cinit.
    const bool empty_interface_init = static_init && klass->interface_type &&
        records.size() == 1 && records[0].op.opcode == ReturnVoid;
    method.outer = empty_interface_init ? 0 : body.initial_scope;
    if (!klass && !closure && method.outer == 2)
    {
        method.outer = 1;
    }
    for (size_t i = 0; i < records.size(); ++i)
    {
        Instruction &ins = records[i].op;
        // EN: Flex leaves dead jumps outside the bytecode. Reachable jumps were checked above.
        // RU: Flex оставляет мёртвые переходы за пределы кода. Достижимые уже проверены.
        if (ins.opcode == Jump && ins.index == records.size())
        {
            ins.opcode = Nop;
        }
        movie.instructions.push_back(ins);
    }
    return FVM_OK;
}
