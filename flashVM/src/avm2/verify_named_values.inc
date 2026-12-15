/* Copyright (c) 2026 bhgv
 * EN: Infer verifier results for qualified reads and calls on exact class layouts.
 * RU: Выводить типы результатов чтения и вызова для точно известных схем классов.
 */


/* EN: Read a linked entry slot once lexical shadowing has been ruled out.
 * RU: Прочитать связанный слот скрипта после исключения лексического перекрытия. */
KindMask lexical_value(const FVM_AVM2Movie &movie, const Instruction &op, InstanceKinds &instances)
{
    const Property &name = movie.properties[op.index];
    if (name.entry >= movie.entries.size() || (name.binding != ClassBinding && name.binding != SlotBinding))
    {
        return UnknownKind;
    }
    const Entry &owner = movie.entries[name.entry];
    if (name.target >= owner.slot_count)
    {
        return UnknownKind;
    }
    return slot_value(&movie.slots[owner.slots + name.target], instances);
}


/* EN: Attach the type promised by a linked field, getter or method return.
 * Leave calls through a stored value and other deferred dispatch to runtime.
 * RU: Учесть тип связанного поля или возвращаемого значения геттера и метода.
 * Вызовы через сохранённое значение проверять при исполнении. */
KindMask trait_result(const FVM_AVM2Movie &movie, const ClassMember &member, bool call, InstanceKinds &instances)
{
    if (member.binding == SlotBinding && !call)
    {
        return slot_value(&movie.fields[member.target].slot, instances);
    }
    if (member.binding == (call ? MethodBinding : GetterBinding))
    {
        const Method &target = movie.methods[member.target];
        return declared(target.result, target.result_class, instances);
    }
    return UnknownKind;
}


/* EN: Join qualified results for exact receivers and bound the lineage scans by the link budget.
 * RU: Объединить типы результатов для точных получателей и ограничить обход иерархии бюджетом. */
FVM_Result named_value(Linker &linker, const Method &method, const Instruction &op, KindMask receiver,
                       KindMask &out, InstanceKinds &instances)
{
    const FVM_AVM2Movie &movie = linker.movie;
    const Property &name = movie.properties[op.index];
    if (name.runtime_name || name.runtime_namespace || name.xml_only || name.name_count != 1 ||
        (receiver & (ObjectKind | ActivationKind | CatchKind)))
    {
        return FVM_OK;
    }
    if (receiver & ReceiverKind)
    {
        receiver = (receiver & ~KindMask(ReceiverKind)) | instances.encode(method.klass, method.static_member);
        if (receiver & ObjectKind)
        {
            return FVM_OK;
        }
    }
    KindMask result = 0;
    size_t cursor = 0, klass;
    bool token;
    while (instances.next(receiver, cursor, klass, token))
    {
        const Class &type = movie.classes[klass];
        if (!token && (!type.final_class || type.base != NativeObject))
        {
            return FVM_OK;
        }
        const size_t cost = token ? 1U : type.hierarchy_depth;
        if (linker.lookup_budget < cost)
        {
            return FVM_OUT_OF_MEMORY;
        }
        linker.lookup_budget -= cost;
        const ClassMember *member = 0;
        if (find_member(movie, klass, method.lexical_class, name, ReadMember, member, token) != FVM_OK || !member)
        {
            return FVM_OK;
        }
        result |= trait_result(movie, *member, op.opcode == CallProperty, instances);
    }
    if (result)
    {
        out = result;
    }
    return FVM_OK;
}
