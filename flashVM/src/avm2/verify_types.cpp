/* Copyright (c) 2026 bhgv
 * EN: Track scalar and object kinds across ABC joins for fixed-slot receivers.
 * RU: Учитывать скалярные и объектные типы на стыках ABC для фиксированных слотов.
 */
#include "instruction_decode.hpp"
#include "class_layout.hpp"

namespace fvm_avm2
{
namespace
{


/* EN: One conservative union of possible value kinds.
 * RU: Консервативное объединение возможных видов значения. */
typedef uint16_t KindMask; /* Possible kinds in an abstract verifier register. */


/* EN: Track which values may support a fixed slot.
 * RU: Учитывать, у каких значений возможен фиксированный слот. */
enum Kind
{
    UndefinedKind = 1U, /* Uninitialized or explicit undefined. */
    NullKind = 2U,      /* Null reference. */
    BooleanKind = 4U,   /* Boolean primitive. */
    NumberKind = 8U,    /* Int, UInt or Number primitive. */
    StringKind = 16U,   /* Counted string primitive. */
    ObjectKind = 32U,   /* Object, function or class value. */
    ReceiverKind = 64U, /* Entry receiver whose class or script layout is known. */
    ActivationKind = 128U, /* Activation with the current method's exact trait table. */
    CatchKind = 256U, /* Named catch scope containing its single slot. */
    SlotlessKind = 512U, /* Native value without ABC fixed slots. */
    UnknownKind = UndefinedKind | NullKind | BooleanKind | NumberKind | StringKind | ObjectKind
};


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
};


/* EN: Map a verified declared parameter, coercion or catch type to its possible kinds.
 * RU: Отобразить проверенный тип параметра, приведения или обработчика в набор видов. */
KindMask declared(Type type)
{
    switch (type)
    {
    case IntType:
    case UIntType:
    case NumberType:
        return NumberKind;
    case BooleanType:
        return BooleanKind;
    case StringType:
        return StringKind | NullKind;
    case ObjectType:
    case AnyType:
        return UnknownKind;
    case VoidType:
        return UndefinedKind;
    default:
        return ObjectKind | NullKind;
    }
}


/* EN: Return the kinds guaranteed by op. Unknown operations keep a conservative mask.
 * RU: Вернуть виды, гарантированные op. Неизвестные операции сохраняют общий набор. */
KindMask produced(const FVM_AVM2Movie &movie, const Instruction &op)
{
    switch (op.opcode)
    {
    case PushNull: return NullKind;
    case PushUndefined: return UndefinedKind;
    case PushTrue:
    case PushFalse:
    case ConvertBoolean:
    case CoerceBoolean:
    case Equals:
    case StrictEquals:
    case LessThan:
    case LessEqual:
    case GreaterThan:
    case GreaterEqual:
    case Not:
    case In:
    case HasNext2:
    case InstanceOf:
    case IsType:
    case IsTypeLate: return BooleanKind;
    case PushByte:
    case PushShort:
    case PushInt:
    case PushUInt:
    case PushDouble:
    case PushNaN:
    case ConvertInt:
    case ConvertUInt:
    case ConvertNumber:
    case CoerceInt:
    case CoerceUInt:
    case CoerceNumber:
    case Negate:
    case NegateInt:
    case Increment:
    case Decrement:
    case IncrementInt:
    case DecrementInt:
    case BitNot:
    case Subtract:
    case Multiply:
    case Divide:
    case Modulo:
    case AddInt:
    case SubtractInt:
    case MultiplyInt:
    case ShiftLeft:
    case ShiftRight:
    case ShiftUnsigned:
    case BitAnd:
    case BitOr:
    case BitXor: return NumberKind;
    case Add: return NumberKind | StringKind | ObjectKind;
    case PushString:
    case TypeOf:
    case ConvertString:
    case EscapeXmlElement:
    case EscapeXmlAttribute: return StringKind;
    case CoerceString: return StringKind | NullKind;
    case NewObject:
    case NewArray:
    case NewFunction:
    case PushNamespace: return SlotlessKind;
    case NewCatch: return movie.handlers[op.index].slot == FVM_AVM2_NO_SLOT ? SlotlessKind : CatchKind;
    case NewClass:
    case GetGlobalScope: return ObjectKind;
    case NewActivation: return ActivationKind;
    case Coerce:
    case AsType: return declared(static_cast<Type>(op.index));
    default: return UnknownKind;
    }
}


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


/* EN: Apply an instruction to the active spans of the abstract frame.
 * RU: Применить инструкцию к активным диапазонам абстрактного кадра. */
void transfer(const FVM_AVM2Movie &movie, const Record &record, const FrameLayout &layout, FrameShape &shape, KindMask *cells)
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
        cells[op.index] = NumberKind;
    }
    else if (op.opcode == HasNext2)
    {
        cells[op.index] = UnknownKind;
        cells[op.arguments] = NumberKind;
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
        cells[first] = produced(movie, op);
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
        case CheckFilter:
        case CoerceAny:
            cells[first] = saved;
            break;
        case GetLocal:
            cells[first] = cells[op.index];
            break;
        case GetScopeObject:
            cells[first] = cells[layout.locals + op.index];
            break;
        default:
            break;
        }
    }
}


/* EN: Confirm a known initializer receiver's slot against its linked layout.
 * RU: Сверить слот известного получателя инициализатора со связанной схемой. */
bool receiver_slot(const FVM_AVM2Movie &movie, const Method &method, const Instruction &op)
{
    if (method.klass == FVM_AVM2_NO_CLASS)
    {
        return op.arguments != FVM_AVM2_NO_SLOT;
    }
    const unsigned long slot_id = static_cast<unsigned long>(op.index);
    const size_t field = method.static_member ? static_slot(movie, method.klass, method.lexical_class, slot_id) :
        instance_slot(movie, method.lexical_class, slot_id);
    return field != FVM_AVM2_NO_SLOT && (op.opcode == GetSlot || !movie.fields[field].slot.constant);
}


/* EN: Admit access only when a possible receiver has this slot. Unknown object layouts stay dynamic.
 * RU: Допустить доступ, если хотя бы один возможный получатель имеет слот.
 * Неизвестную схему объекта проверить при выполнении. */
FVM_Result check_slot(Linker &linker, const Method &method, const Instruction &op, KindMask kinds)
{
    const FVM_AVM2Movie &movie = linker.movie;
    if ((kinds & ObjectKind) || ((kinds & CatchKind) && op.index == 1) ||
        ((kinds & ReceiverKind) && receiver_slot(movie, method, op)))
    {
        return FVM_OK;
    }
    if (kinds & ActivationKind)
    {
        for (size_t i = method.activation; i < method.activation + method.activation_count; ++i)
        {
            if (!linker.lookup_budget)
            {
                return FVM_OUT_OF_MEMORY;
            }
            --linker.lookup_budget;
            const ActivationSlot &slot = movie.activation_slots[i];
            if (slot.id == op.index && (op.opcode == GetSlot || !slot.slot.constant))
            {
                return FVM_OK;
            }
        }
    }
    return FVM_INVALID_ARGUMENT;
}
}


/* EN/RU: See instruction_decode.hpp. / См. instruction_decode.hpp. */
FVM_Result verify_slot_types(Linker &linker, const Method &method, const FVM_ABCBody &body,
                             const fvm_detail::vector<Record> &records, size_t reserved)
{
    bool fixed = false;
    for (size_t i = 0; i < records.size(); ++i)
    {
        fixed = fixed || records[i].op.opcode == GetSlot || records[i].op.opcode == SetSlot;
    }
    if (!fixed)
    {
        return FVM_OK;
    }
    const size_t stack = body.local_count + body.max_scope - body.initial_scope;
    const FrameLayout layout = {body.local_count, stack, stack + body.max_stack};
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
    const size_t method_id = static_cast<size_t>(&method - movie.methods.begin());
    const Class *klass = method.klass == FVM_AVM2_NO_CLASS ? 0 : &movie.classes[method.klass];
    const bool known_receiver = klass ? method_id == klass->instance_init || method_id == klass->static_init :
        method_id == movie.entries[method.entry].method;
    scratch[0] = known_receiver ? static_cast<KindMask>(ReceiverKind) : static_cast<KindMask>(UnknownKind);
    for (size_t i = 0; i < method.parameter_count; ++i)
    {
        scratch[i + 1] = declared(movie.parameters[method.parameters + i].type);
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
        const size_t work = layout.width + method.handler_count + edges;
        if (work > linker.lookup_budget)
        {
            return FVM_OUT_OF_MEMORY;
        }
        linker.lookup_budget -= work;
        std::memcpy(scratch.begin(), frames.begin() + index * layout.width, width_bytes);
        for (size_t i = method.handlers; i < method.handlers + method.handler_count; ++i)
        {
            const ExceptionHandler &handler = movie.handlers[i];
            if (index >= handler.first && index < handler.end)
            {
                const KindMask saved = scratch[layout.stack];
                scratch[layout.stack] = declared(handler.type);
                const FrameShape caught = {1, 0, false, false};
                join(handler.target, scratch.begin(), layout, caught, shapes, frames, pending);
                scratch[layout.stack] = saved;
            }
        }
        transfer(movie, record, layout, current, scratch.begin());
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
        const Record &record = records[i];
        if (shapes[i].seen && (record.op.opcode == GetSlot || record.op.opcode == SetSlot))
        {
            const size_t receiver = i * layout.width + layout.stack + shapes[i].stack - record.pops;
            const FVM_Result result = check_slot(linker, method, record.op, frames[receiver]);
            if (result != FVM_OK)
            {
                return result;
            }
        }
    }
    return FVM_OK;
}
}
