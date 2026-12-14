/* Copyright (c) 2026 bhgv
 * EN: Map linked fixed slots to their possible value kinds for ABC verification.
 * RU: Вывести возможные виды значений связанных слотов для проверки ABC.
 */


/* EN: Resolve an initializer receiver's declared slot. For script slots, arguments stores its ordinal.
 * RU: Найти объявленный слот объекта инициализатора. Для скрипта arguments хранит порядковый номер. */
const Slot *receiver_slot(const FVM_AVM2Movie &movie, const Method &method, const Instruction &op)
{
    if (method.klass == FVM_AVM2_NO_CLASS)
    {
        return op.arguments == FVM_AVM2_NO_SLOT ? 0 : &movie.slots[movie.entries[method.entry].slots + op.arguments];
    }
    const unsigned long slot_id = static_cast<unsigned long>(op.index);
    const size_t field = method.static_member ? static_slot(movie, method.klass, method.lexical_class, slot_id) :
        instance_slot(movie, method.lexical_class, slot_id);
    return field == FVM_AVM2_NO_SLOT ? 0 : &movie.fields[field].slot;
}


/* EN: Find id in the current method's activation after charging its scan to the link budget.
 * RU: Найти id в активации текущего метода, учтя обход в бюджете компоновки. */
FVM_Result activation_slot(Linker &linker, const Method &method, size_t id, const Slot *&slot)
{
    slot = 0;
    for (size_t i = method.activation; i < method.activation + method.activation_count; ++i)
    {
        if (!linker.lookup_budget)
        {
            return FVM_OUT_OF_MEMORY;
        }
        --linker.lookup_budget;
        const ActivationSlot &member = linker.movie.activation_slots[i];
        if (member.id == id)
        {
            slot = &member.slot;
            break;
        }
    }
    return FVM_OK;
}


/* EN: Bound the read of a scalar slot, including stored defaults before the first assignment.
 * RU: Ограничить результат чтения скалярного слота с учётом значения до первого присваивания. */
KindMask slot_value(const Slot *slot)
{
    if (!slot)
    {
        return 0;
    }
    const KindMask written = declared(slot->type);
    if ((written & ObjectKind) || slot->namespace_initial || slot->initial.type == FVM_VALUE_OBJECT)
    {
        return UnknownKind;
    }
    return ScalarKinds;
}


/* EN: Infer a fixed-slot read from every possible known receiver. Preserve unresolved layouts.
 * RU: Вывести тип чтения по всем возможным известным объектам, сохранив неизвестные схемы. */
FVM_Result slot_read(Linker &linker, const Method &method, const Instruction &op, KindMask receiver, KindMask &out)
{
    const FVM_AVM2Movie &movie = linker.movie;
    if (op.opcode == GetGlobalSlot)
    {
        out = slot_value(&movie.slots[movie.entries[method.entry].slots + op.index]);
        return FVM_OK;
    }
    if ((receiver & ObjectKind) || ((receiver & CatchKind) && op.index == 1))
    {
        out = UnknownKind;
        return FVM_OK;
    }
    out = receiver & ReceiverKind ? slot_value(receiver_slot(movie, method, op)) : 0;
    if (receiver & ActivationKind)
    {
        const Slot *slot;
        const FVM_Result result = activation_slot(linker, method, op.index, slot);
        if (result != FVM_OK)
        {
            return result;
        }
        out |= slot_value(slot);
    }
    return FVM_OK;
}
