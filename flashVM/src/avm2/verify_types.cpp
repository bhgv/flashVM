/* Copyright (c) 2026 bhgv
 * EN: Track scalar and object kinds across ABC joins for verified operands.
 * RU: Учитывать скалярные и объектные типы проверяемых операндов на стыках ABC.
 */
#include "instruction_decode.hpp"
#include "class_layout.hpp"
#include "external_classes.hpp"

namespace fvm_avm2
{
namespace
{


#include "verify_kinds.inc"

/* EN: Bound active slots at one instruction and whether its state needs processing.
 * RU: Ограничить активные ячейки инструкции и отметить необходимость её обработки. */
struct FrameShape
{
    size_t stack; /* Live operand entries. */
    size_t scope; /* Live local scopes. */
    bool queued;  /* Entry is pending a transfer. */
    bool seen;    /* At least one edge was joined. */
};


/* EN: Describe adjacency of dense type cells. Only live portions take part in joins.
 * RU: Описать размещение типов. При слиянии учитывать только активные ячейки. */
struct FrameLayout
{
    size_t locals; /* Number of local registers. */
    size_t stack;  /* First operand cell, after the local scope area. */
    size_t width;  /* Entire frame in mask bytes. */
    bool linked_scope; /* Runtime resolves lexical names directly through linked entries. */
    bool local_global; /* GetGlobalScope reads the first local scope when there are no outer scopes. */
};


/* EN: Accumulate types inside one live span and report additions to the lattice.
 * RU: Объединить типы в активном диапазоне и отметить расширение множества. */
bool merge(KindMask *prior, const KindMask *next, size_t count)
{
    bool changed = false;
    for (size_t i = 0; i < count; ++i)
    {
        const KindMask value = prior[i] | next[i];
        if (value != prior[i])
        {
            prior[i] = value;
            changed = true;
        }
    }
    return changed;
}


/* EN: Propagate one edge whose heights were already checked. Schedule only changed states.
 * RU: Передать ребро с уже проверенными глубинами. Запланировать только изменённые состояния. */
void join(size_t target, const KindMask *cells, const FrameLayout &layout, const FrameShape &next,
          fvm_detail::vector<FrameShape> &shapes, fvm_detail::vector<KindMask> &frames,
          fvm_detail::vector<size_t> &pending)
{
    FrameShape &prior = shapes[target];
    KindMask *at = frames.begin() + target * layout.width;
    bool changed = !prior.seen;
    changed = merge(at, cells, layout.locals + next.scope) || changed;
    changed = merge(at + layout.stack, cells + layout.stack, next.stack) || changed;
    if (changed && !prior.queued)
    {
        prior = next;
        prior.seen = true;
        prior.queued = true;
        pending.push_back(target);
    }
}


#include "verify_slot_values.inc"
#include "verify_named_values.inc"


/* EN: Apply an instruction to the active spans of the abstract frame.
 * RU: Применить инструкцию к активным диапазонам абстрактного кадра. */
FVM_Result transfer(Linker &linker, const Method &method, const Record &record,
                    const FrameLayout &layout, FrameShape &shape, KindMask *cells, InstanceKinds &instances)
{
    const Instruction &op = record.op;
    const size_t first = layout.stack + shape.stack - record.pops;
    const KindMask saved = record.pops ? cells[first] : static_cast<KindMask>(UnknownKind);
    const KindMask top = record.pops ? cells[layout.stack + shape.stack - 1] : saved;
    if (op.opcode == SetLocal || op.opcode == Kill)
    {
        cells[op.index] = op.opcode == SetLocal ? saved : static_cast<KindMask>(UndefinedKind);
    }
    else if (is_local_numeric(op.opcode))
    {
        cells[op.index] = op.opcode == IncLocalInt || op.opcode == DecLocalInt ? SignedIntKind : NumberKind;
    }
    else if (op.opcode == HasNext2)
    {
        cells[op.index] = UnknownKind;
        cells[op.arguments] = SignedIntKind;
    }
    if (record.scope_delta > 0)
    {
        cells[layout.locals + shape.scope++] = saved;
    }
    else if (record.scope_delta < 0)
    {
        --shape.scope;
    }
    shape.stack = shape.stack - record.pops + record.pushes;
    if (record.pushes)
    {
        cells[first] = produced(linker.movie, op, instances);
        switch (op.opcode)
        {
        case Dup:
            cells[first + 1] = saved;
            cells[first] = saved;
            break;
        case Swap:
            cells[first + 1] = saved;
            cells[first] = top;
            break;
        case CoerceAny:
            cells[first] = saved;
            break;
        case ConvertObject:
        {
            const KindMask nonnull = saved & ~KindMask(NullKind | UndefinedKind);
            cells[first] = nonnull ? nonnull : static_cast<KindMask>(UnknownKind);
            break;
        }
        case Construct:
            cells[first] = constructed(saved, instances);
            break;
        case GetLocal:
            cells[first] = cells[op.index];
            break;
        case GetScopeObject:
            cells[first] = cells[layout.locals + op.index];
            break;
        case GetGlobalScope:
            if (layout.local_global)
            {
                cells[first] = cells[layout.locals];
            }
            break;
        case GetLex:
            if (layout.linked_scope)
            {
                cells[first] = lexical_value(linker.movie, op, instances);
            }
            break;
        case GetSlot:
        case GetGlobalSlot:
            return slot_read(linker, method, op, saved, cells[first], instances);
        case GetProperty:
        case CallProperty:
            return named_value(linker, method, op, saved, cells[first], instances);
        default:
            break;
        }
    }
    return FVM_OK;
}


/* EN: Report whether opcode requires an int selector or enumeration cursor.
 * RU: Проверить, требует ли opcode целый селектор или курсор перечисления. */
bool requires_signed_operand(Opcode opcode)
{
    return opcode == LookUpSwitch || opcode == HasNext || opcode == HasNext2 ||
        opcode == NextName || opcode == NextValue;
}


/* EN: Admit access only when a possible receiver has this slot. Unknown object layouts stay dynamic.
 * RU: Допустить доступ, если хотя бы один возможный получатель имеет слот.
 * Неизвестную схему объекта проверить при выполнении. */
FVM_Result check_slot(Linker &linker, const Method &method, const Instruction &op, KindMask kinds, const InstanceKinds &instances)
{
    const FVM_AVM2Movie &movie = linker.movie;
    if ((kinds & ObjectKind) || ((kinds & CatchKind) && op.index == 1))
    {
        return FVM_OK;
    }
    if (kinds & ReceiverKind)
    {
        const Slot *slot = receiver_slot(movie, method, op);
        if (slot && (op.opcode == GetSlot || method.klass == FVM_AVM2_NO_CLASS || !slot->constant))
        {
            return FVM_OK;
        }
    }
    if (kinds & ActivationKind)
    {
        const Slot *slot;
        const FVM_Result result = activation_slot(linker, method, op.index, slot);
        if (result != FVM_OK)
        {
            return result;
        }
        /* EN: A compiler can initialize a captured const by its own activation slot ID.
         * RU: Компилятор может инициализировать захваченную const по номеру слота своей активации. */
        if (slot)
        {
            return FVM_OK;
        }
    }
    size_t cursor = 0, klass;
    bool token;
    while (instances.next(kinds, cursor, klass, token))
    {
        const Slot *slot = typed_slot(movie, method, klass, token, op);
        /* EN: A class read through a script slot still checks const writes at runtime.
         * RU: Для класса из слота скрипта запись константы проверяется при исполнении. */
        if (slot && (op.opcode == GetSlot || !slot->constant || (token && (kinds & UndefinedKind))))
        {
            return FVM_OK;
        }
    }
    return FVM_INVALID_ARGUMENT;
}


/* EN: Skip innermost ordinary scopes whose declared layouts cannot bind the name.
 * RU: Пропустить ближайшие обычные области, чьи объявленные типы не содержат имя. */
FVM_Result narrow_lexical_search(Linker &linker, const Method &method, Instruction &op,
                                const KindMask *scopes, size_t depth, const InstanceKinds &instances)
{
    const FVM_AVM2Movie &movie = linker.movie;
    const Property &binding = movie.properties[op.index];
    if (binding.xml_only || binding.binding == NoBinding)
    {
        return FVM_OK;
    }
    for (size_t i = depth; i > 0; --i)
    {
        KindMask kind = scopes[i - 1] & ~KindMask(NullKind);
        size_t cursor = 0, klass;
        bool token;
        if (!instances.next(kind, cursor, klass, token) || kind || token ||
            movie.classes[klass].base != NativeObject || movie.classes[klass].external_base.movie)
        {
            break;
        }
        if (!linker.lookup_budget)
        {
            return FVM_OUT_OF_MEMORY;
        }
        --linker.lookup_budget;
        const ClassMember *member = 0;
        if (find_member(movie, klass, method.lexical_class, binding, AnyMember, member) != FVM_OK || member)
        {
            break;
        }
        ++op.arguments;
    }
    return FVM_OK;
}
}


/* EN/RU: See instruction_decode.hpp. / См. instruction_decode.hpp. */
FVM_Result verify_operand_types(Linker &linker, const Method &method, const FVM_ABCBody &body,
                                fvm_detail::vector<Record> &records, size_t reserved)
{
    bool typed_operands = false;
    bool authored_coercion = false;
    bool dynamic_scope = false;
    bool linked_scope = method.lexical_class == FVM_AVM2_NO_CLASS && method.enclosing == FVM_AVM2_NO_METHOD &&
        !method.activation_count && !method.handler_count;
    for (size_t i = 0; i < records.size(); ++i)
    {
        const Instruction &op = records[i].op;
        const Opcode opcode = op.opcode;
        authored_coercion = authored_coercion || (opcode == Coerce && op.index == ClassInstanceType);
        dynamic_scope = dynamic_scope || opcode == PushWith;
        typed_operands = typed_operands || opcode == GetSlot || opcode == SetSlot || requires_signed_operand(opcode) ||
            (opcode == NewObject && op.arguments);
        linked_scope = linked_scope && opcode != PushWith;
    }
    const bool typed_scopes = authored_coercion && !dynamic_scope;
    if (!typed_operands && !typed_scopes)
    {
        return FVM_OK;
    }
    const size_t stack = body.local_count + body.max_scope - body.initial_scope;
    const FrameLayout layout = {body.local_count, stack, stack + body.max_stack, linked_scope, !body.initial_scope};
    const FVM_AVM2Movie &movie = linker.movie;
    const size_t retained = plan_size(movie);
    const size_t width_bytes = layout.width * sizeof(KindMask);
    const size_t row = width_bytes + sizeof(FrameShape) + sizeof(size_t);
    if (retained > linker.limit || reserved > linker.limit - retained ||
        width_bytes > linker.limit - retained - reserved ||
        records.size() > (linker.limit - retained - reserved - width_bytes) / row)
    {
        return FVM_OUT_OF_MEMORY;
    }
    fvm_detail::vector<KindMask> frames(records.size() * layout.width);
    fvm_detail::vector<KindMask> scratch(layout.width);
    fvm_detail::vector<FrameShape> shapes(records.size());
    fvm_detail::vector<size_t> pending;
    pending.reserve(records.size());
    for (size_t i = 0; i < layout.locals; ++i)
    {
        scratch[i] = UndefinedKind;
    }
    InstanceKinds instances(movie);
    const size_t method_id = static_cast<size_t>(&method - movie.methods.begin());
    const Class *klass = method.klass == FVM_AVM2_NO_CLASS ? 0 : &movie.classes[method.klass];
    /* EN: Class entry points receive an instance or the class closure.
     * RU: Точки входа класса получают экземпляр или объект класса. */
    const bool known_receiver = klass || method_id == movie.entries[method.entry].method;
    scratch[0] = known_receiver ? static_cast<KindMask>(ReceiverKind) : static_cast<KindMask>(UnknownKind);
    for (size_t i = 0; i < method.parameter_count; ++i)
    {
        const Parameter &parameter = movie.parameters[method.parameters + i];
        scratch[i + 1] = declared(parameter.type, parameter.klass, instances);
    }
    if (method.arguments_object || method.rest)
    {
        scratch[method.parameter_count + 1] = ObjectKind;
    }
    const FrameShape start = {0, 0, false, false};
    join(0, scratch.begin(), layout, start, shapes, frames, pending);
    while (!pending.empty())
    {
        const size_t index = pending.back();
        pending.pop_back();
        shapes[index].queued = false;
        FrameShape current = shapes[index];
        const Record &record = records[index];
        const Opcode opcode = record.op.opcode;
        const size_t edges = opcode == LookUpSwitch ? record.op.arguments : 2;
        const size_t handlers = can_throw(opcode) ? method.handler_count : 0;
        const size_t work = layout.width + handlers + edges;
        if (work > linker.lookup_budget)
        {
            return FVM_OUT_OF_MEMORY;
        }
        linker.lookup_budget -= work;
        std::memcpy(scratch.begin(), frames.begin() + index * layout.width, width_bytes);
        for (size_t i = method.handlers; i < method.handlers + handlers; ++i)
        {
            const ExceptionHandler &handler = movie.handlers[i];
            if (index >= handler.first && index < handler.end)
            {
                const KindMask saved = scratch[layout.stack];
                scratch[layout.stack] = declared(handler.type, handler.klass, instances);
                const FrameShape caught = {1, 0, false, false};
                join(handler.target, scratch.begin(), layout, caught, shapes, frames, pending);
                scratch[layout.stack] = saved;
            }
        }
        const FVM_Result result = transfer(linker, method, record, layout, current, scratch.begin(), instances);
        if (result != FVM_OK)
        {
            return result;
        }
        if (opcode == Throw || opcode == ReturnVoid || opcode == ReturnValue)
        {
            continue;
        }
        if (opcode == LookUpSwitch)
        {
            for (size_t i = 0; i < record.op.arguments; ++i)
            {
                join(movie.switch_targets[record.op.index + i], scratch.begin(), layout, current, shapes, frames, pending);
            }
            continue;
        }
        if (is_relative_branch(opcode))
        {
            join(record.op.index, scratch.begin(), layout, current, shapes, frames, pending);
        }
        if (opcode != Jump)
        {
            join(index + 1, scratch.begin(), layout, current, shapes, frames, pending);
        }
    }
    for (size_t i = 0; i < records.size(); ++i)
    {
        if (!shapes[i].seen)
        {
            continue;
        }
        Record &record = records[i];
        const Opcode opcode = record.op.opcode;
        if (typed_scopes && (opcode == GetLex || opcode == FindProperty || opcode == FindPropStrict))
        {
            const KindMask *scopes = frames.begin() + i * layout.width + layout.locals;
            const FVM_Result result = narrow_lexical_search(linker, method, record.op, scopes, shapes[i].scope, instances);
            if (result != FVM_OK)
            {
                return result;
            }
        }
        else if (requires_signed_operand(opcode))
        {
            const size_t operand = opcode == HasNext2 ? record.op.arguments : layout.stack + shapes[i].stack - 1;
            const KindMask kind = frames[i * layout.width + operand];
            /* EN: A join of known int and another kind loses its int type.
             * Retain the runtime check for operands with unknown scalar kind.
             * RU: При слиянии известного int с другим видом теряется тип int.
             * Для неизвестного скаляра сохранить проверку при выполнении. */
            if (kind != SignedIntKind && (kind & ScalarKinds) != ScalarKinds)
            {
                return FVM_INVALID_ARGUMENT;
            }
        }
        else if (opcode == NewObject && record.op.arguments)
        {
            /* EN: Check each name in the input pairs after the type flow has settled.
             * RU: Проверить каждое имя во входных парах после сходимости типов. */
            const KindMask *pairs = frames.begin() + i * layout.width + layout.stack + shapes[i].stack - record.pops;
            for (size_t pair = 0; pair < record.op.arguments; ++pair)
            {
                if (!(pairs[pair * 2] & StringKind))
                {
                    return FVM_INVALID_ARGUMENT;
                }
            }
        }
        else if (opcode == GetSlot || opcode == SetSlot)
        {
            const size_t receiver = i * layout.width + layout.stack + shapes[i].stack - record.pops;
            const FVM_Result result = check_slot(linker, method, record.op, frames[receiver], instances);
            if (result != FVM_OK)
            {
                return result;
            }
        }
    }
    return FVM_OK;
}
}
