/* Copyright (c) 2026 bhgv
 * EN: Sample property access for the AVM2 library.
 * RU: Доступ к свойствам выборки в библиотеке AVM2.
 */
/* EN: Return a sample field, resolving the optional object only while it is alive.
 * RU: Вернуть поле выборки, получая объект только пока он жив. */
FVM_Result read_sample(const FVM_Value &receiver, GlobalNative id, const FVM_Value &name, FVM_Value &out)
{
    FVM_Object *object_value = receiver.object;
    if (core_name(name, "time"))
    {
        out = load_slot(object_value, LibraryFirst);
    }
    else if (core_name(name, "stack"))
    {
        out = load_slot(object_value, LibrarySecond);
    }
    else if (id != NativeSample && core_name(name, "id"))
    {
        out = load_slot(object_value, LibraryThird);
    }
    else if (id != NativeSample && core_name(name, "size"))
    {
        out = load_slot(object_value, LibraryFourth);
    }
    else if (id == NativeNewObjectSample && core_name(name, "object"))
    {
        const FVM_Value identity = load_slot(object_value, LibraryThird);
        out = object(identity.type == FVM_VALUE_NUMBER && identity.number > 0 ?
            fvm_sampler_object(*object_value->owner, static_cast<uint64_t>(identity.number)) : 0);
    }
    else if (id == NativeNewObjectSample && core_name(name, "type"))
    {
        out = load_slot(object_value, LibraryFifth);
    }
    else
    {
        return FVM_NOT_FOUND;
    }
    return FVM_OK;
}
