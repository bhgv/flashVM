/* Copyright (c) 2026 bhgv
 * EN: Map linked fixed slots to their possible value kinds for ABC verification.
 * RU: Вывести возможные виды значений связанных слотов для проверки ABC.
 */
/* EN: Resolve a base slot and mark its class indices as foreign to the verifier.
 * RU: Найти слот базы и пометить номера его классов как внешние для верификатора. */
const Slot *base_slot(const FVM_AVM2Movie &movie, size_t klass, unsigned long id, bool *foreign)
{
    const ForeignSlot inherited = foreign_instance_slot(movie, klass, id);
    if (foreign)
    {
        *foreign = inherited.movie != 0;
    }
    return inherited.movie ? &inherited.movie->fields[inherited.index].slot : 0;
}


/* EN: Resolve an initializer receiver's declared slot. For script slots, arguments stores its ordinal.
 * RU: Найти объявленный слот объекта инициализатора. Для скрипта arguments хранит порядковый номер. */
const Slot *receiver_slot(const FVM_AVM2Movie &movie, const Method &method, const Instruction &op, bool *foreign = 0)
{
    if (method.klass == FVM_AVM2_NO_CLASS)
    {
        return op.arguments == FVM_AVM2_NO_SLOT ? 0 : &movie.slots[movie.entries[method.entry].slots + op.arguments];
    }
    const unsigned long slot_id = static_cast<unsigned long>(op.index);
    const size_t field = method.static_member ? static_slot(movie, method.klass, method.lexical_class, slot_id) :
        instance_slot(movie, method.lexical_class, slot_id);
    if (field != FVM_AVM2_NO_SLOT || method.static_member)
    {
        return field == FVM_AVM2_NO_SLOT ? 0 : &movie.fields[field].slot;
    }
    return base_slot(movie, method.klass, slot_id, foreign);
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


/* EN: Read a linked field descriptor from a known instance or class token.
 * RU: Прочитать дескриптор поля известного экземпляра либо объекта класса. */
const Slot *typed_slot(const FVM_AVM2Movie &movie, const Method &method, size_t klass, bool token,
                      const Instruction &op, bool *foreign = 0)
{
    const unsigned long id = static_cast<unsigned long>(op.index);
    const size_t field = token ? static_slot(movie, klass, method.lexical_class, id) :
        typed_instance_slot(movie, klass, method.lexical_class, id);
    if (field != FVM_AVM2_NO_SLOT || token)
    {
        return field == FVM_AVM2_NO_SLOT ? 0 : &movie.fields[field].slot;
    }
    return base_slot(movie, klass, id, foreign);
}


/* EN: Bound the read of a scalar slot, including stored defaults before the first assignment.
 * RU: Ограничить результат чтения скалярного слота с учётом значения до первого присваивания. */
KindMask slot_value(const Slot *slot, InstanceKinds &instances, bool foreign = false)
{
    if (!slot)
    {
        return 0;
    }
    if (foreign)
    {
        return UnknownKind;
    }
    if (slot->klass != FVM_AVM2_NO_CLASS)
    {
        return instances.encode(slot->klass, true) | UndefinedKind;
    }
    if (slot->value_class != FVM_AVM2_NO_CLASS)
    {
        return declared(slot->type, slot->value_class, instances);
    }
    const KindMask written = declared(slot->type, FVM_AVM2_NO_CLASS, instances);
    if ((written & ObjectKind) || slot->namespace_initial || slot->initial.type == FVM_VALUE_OBJECT)
    {
        return UnknownKind;
    }
    return ScalarKinds;
}


/* EN: Infer a fixed-slot read from every possible known receiver. Preserve unresolved layouts.
 * RU: Вывести тип чтения по всем возможным известным объектам, сохранив неизвестные схемы. */
FVM_Result slot_read(Linker &linker, const Method &method, const Instruction &op, KindMask receiver, KindMask &out, InstanceKinds &instances)
{
    const FVM_AVM2Movie &movie = linker.movie;
    if (op.opcode == GetGlobalSlot)
    {
        out = slot_value(&movie.slots[movie.entries[method.entry].slots + op.index], instances);
        return FVM_OK;
    }
    if ((receiver & ObjectKind) || ((receiver & CatchKind) && op.index == 1))
    {
        out = UnknownKind;
        return FVM_OK;
    }
    bool foreign_receiver = false;
    const Slot *receiver_field = receiver & ReceiverKind ? receiver_slot(movie, method, op, &foreign_receiver) : 0;
    out = slot_value(receiver_field, instances, foreign_receiver);
    if (receiver & ActivationKind)
    {
        const Slot *slot;
        const FVM_Result result = activation_slot(linker, method, op.index, slot);
        if (result != FVM_OK)
        {
            return result;
        }
        out |= slot_value(slot, instances);
    }
    size_t cursor = 0, klass;
    bool token;
    while (instances.next(receiver, cursor, klass, token))
    {
        bool foreign = false;
        const Slot *slot = typed_slot(movie, method, klass, token, op, &foreign);
        out |= slot_value(slot, instances, foreign);
    }
    return FVM_OK;
}
