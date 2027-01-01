/* Copyright (c) 2027 bhgv
 * [GC:] EN: Bounded AVM2 vector operations on owner-local FRE tokens.
 * RU: Операции с векторами AVM2 по локальным токенам FRE с учётом лимитов.
 */

namespace vector_methods
{
using fvm_avm2::VectorValue;


/* EN: Read a Number endpoint from token and normalize it with the AVM2
 * rule for offsets relative to length. RU: Проверить число в token и
 * привести границу относительно length по правилам AVM2. */
FREResult endpoint(Frame &frame, FREObject token, size_t length, size_t &position)
{
    const FVM_Value *value = frame.find(token);
    if (!value)
    {
        return FRE_INVALID_OBJECT;
    }
    if (value->metatable || value->type != FVM_VALUE_NUMBER)
    {
        return FRE_TYPE_MISMATCH;
    }
    position = fvm_avm2::vector_clamp(value->number,length);
    return FRE_OK;
}


/* [GC:] EN: Slice or concatenate exact specializations in AIR argument order.
 * Keep every source in its original frame and publish only the complete copy.
 * RU: Вырезать диапазон или объединить однотипные векторы в порядке AIR.
 * Источники удерживает кадр. Опубликовать только готовую копию. */
FREResult copy(Frame &frame, FVM_ExecutionWorkScope &work, VectorValue &source,
    bool slice, uint32_t argc, FREObject *argv, FREObject *out)
{
    size_t first = 0, end = source.elements.size();
    if (slice)
    {
        if (argc > 2)
        {
            return FRE_INVALID_ARGUMENT;
        }
        for (size_t i = 0; i < argc; ++i)
        {
            const FREResult status = endpoint(frame,argv[i],source.elements.size(),i ? end : first);
            if (status != FRE_OK)
            {
                return status;
            }
        }
        argc = 0;
    }
    const size_t limit = fvm_avm2::byte_array_limit(frame.owner)/sizeof(FVM_Value);
    size_t length = end > first ? end-first : 0;
    if (length > limit)
    {
        return FRE_INSUFFICIENT_MEMORY;
    }
    for (size_t i = 0; i < argc; ++i)
    {
        if (work.step() != FVM_OK)
        {
            return FRE_ILLEGAL_STATE;
        }
        const FVM_Value *arg = frame.find(argv[i]);
        const VectorValue *other = arg ? fvm_avm2::vector_value(frame.owner,*arg) : 0;
        if (!other || other->type != source.type || arg->metatable)
        {
            return arg ? FRE_TYPE_MISMATCH : FRE_INVALID_OBJECT;
        }
        if (other->elements.size() > limit-length)
        {
            return FRE_INSUFFICIENT_MEMORY;
        }
        length += other->elements.size();
    }
    if (!out)
    {
        return FRE_OK;
    }
    const size_t reserved = 2U*sizeof(FVM_Value);
    if (frame.available < reserved || length > (frame.available-reserved)/sizeof(FVM_Value))
    {
        return FRE_INSUFFICIENT_MEMORY;
    }
    const size_t bytes = length*sizeof(FVM_Value);
    if (fvm_avm2::charge_byte_array(work,bytes) != FVM_OK)
    {
        return FRE_ILLEGAL_STATE;
    }
    FVM_Value value;
    const FVM_Result created = fvm_avm2::new_vector(frame.owner,source.type,length,false,value);
    if (created != FVM_OK)
    {
        return fvm_fre_collections::result(created);
    }
    FVM_ObjectRootScope root(frame.owner,value.object);
    VectorValue &target = *fvm_avm2::vector_value(frame.owner,value);
    size_t index = 0;
    for (size_t i = first; i < end; ++i)
    {
        target.elements.set(index++,source.elements[i]);
    }
    for (size_t i = 0; i < argc; ++i)
    {
        const VectorValue &other = *fvm_avm2::vector_value(frame.owner,*frame.find(argv[i]));
        for (size_t j = 0; j < other.elements.size(); ++j)
        {
            target.elements.set(index++,other.elements[j]);
        }
    }
    const FREResult status = frame.store(value,out,true);
    if (status == FRE_OK)
    {
        frame.available -= bytes;
    }
    return status;
}


/* [GC:] EN: Validate all input tokens before moving any numeric cell.
 * Reserve space and prepare the length token before the first write.
 * RU: Проверить все токены до сдвига чисел. До первой записи
 * зарезервировать место и подготовить токен новой длины. */
FREResult insert(Frame &frame, FVM_ExecutionWorkScope &work, VectorValue &vector,
    bool front, uint32_t argc, FREObject *argv, FREObject *out)
{
    const size_t prior = vector.elements.size();
    const size_t limit = fvm_avm2::byte_array_limit(frame.owner)/sizeof(FVM_Value);
    if (prior > limit || argc > limit-prior)
    {
        return FRE_INSUFFICIENT_MEMORY;
    }
    const size_t length = prior+argc;
    const size_t cells = length > vector.elements.capacity() ? length : argc;
    const size_t token = out ? sizeof(FVM_Value) : 0;
    if (frame.available < token || cells > (frame.available-token)/sizeof(FVM_Value))
    {
        return FRE_INSUFFICIENT_MEMORY;
    }
    for (size_t i = 0; i < argc; ++i)
    {
        if (work.step() != FVM_OK)
        {
            return FRE_ILLEGAL_STATE;
        }
        const FVM_Value *item = frame.find(argv[i]);
        if (!item || item->metatable || !fvm_fre_collections::matches(frame.owner,vector.type,*item))
        {
            return item ? FRE_TYPE_MISMATCH : FRE_INVALID_OBJECT;
        }
    }
    if (fvm_avm2::charge_byte_array(work,cells*sizeof(FVM_Value)) != FVM_OK ||
        (front && argc && fvm_avm2::charge_byte_array(work,prior*sizeof(FVM_Value)) != FVM_OK))
    {
        return FRE_ILLEGAL_STATE;
    }
    vector.elements.reserve(length);
    FREObject result = 0;
    if (out)
    {
        FVM_Value size;
        fvm_value_number(&size,static_cast<double>(length));
        const FREResult stored = frame.store(size,&result);
        if (stored != FRE_OK)
        {
            return stored;
        }
    }
    vector.elements.resize(length);
    if (front && argc && prior)
    {
        vector.elements.move(0,prior,argc);
    }
    for (size_t i = 0; i < argc; ++i)
    {
        vector.elements.set((front ? 0 : prior)+i,*frame.find(argv[i]));
    }
    frame.available -= cells*sizeof(FVM_Value);
    if (out)
    {
        *out = result;
    }
    return FRE_OK;
}


/* [GC:] EN: Execute a whitelisted vector operation on receiver. Numeric
 * mutations need no guest coercion or new reference slots during commit.
 * RU: Выполнить разрешённую операцию над receiver. Изменение чисел не
 * требует приведения гостевым кодом или новых ссылок при записи. */
FREResult call(Frame &frame, const FVM_Value &receiver, VectorValue &vector, const char *name,
    uint32_t argc, FREObject *argv, FREObject *out)
{
    if (receiver.metatable || !direct_method(*receiver.object,name) || receiver.object->attributes.get_entry(name))
    {
        return FRE_NO_SUCH_NAME;
    }
    FVM_ExecutionWorkScope work(frame.owner);
    if (work.step() != FVM_OK)
    {
        return FRE_ILLEGAL_STATE;
    }
    const bool slice = !std::strcmp(name,"slice");
    if (slice || !std::strcmp(name,"concat"))
    {
        return copy(frame,work,vector,slice,argc,argv,out);
    }
    const bool reverse = !std::strcmp(name,"reverse");
    const bool front = !std::strcmp(name,"shift") || !std::strcmp(name,"unshift");
    const bool add = !std::strcmp(name,"push") || !std::strcmp(name,"unshift");
    if (!reverse && !front && !add && std::strcmp(name,"pop"))
    {
        return FRE_NO_SUCH_NAME;
    }
    if (vector.type != fvm_avm2::VectorIntType && vector.type != fvm_avm2::VectorUIntType &&
        vector.type != fvm_avm2::VectorNumberType)
    {
        return FRE_TYPE_MISMATCH;
    }
    if (!add && argc)
    {
        return FRE_INVALID_ARGUMENT;
    }
    if (!reverse && vector.fixed)
    {
        return FRE_READ_ONLY;
    }
    if (add)
    {
        return insert(frame,work,vector,front,argc,argv,out);
    }
    const size_t length = vector.elements.size();
    if ((front || reverse) && fvm_avm2::charge_byte_array(work,length*sizeof(FVM_Value)) != FVM_OK)
    {
        return FRE_ILLEGAL_STATE;
    }
    if (out)
    {
        FVM_Value number;
        fvm_value_number(&number,length ? vector.elements[front ? 0 : length-1].number : 0);
        const FREResult stored = frame.store(reverse ? receiver : number,out,reverse);
        if (stored != FRE_OK)
        {
            return stored;
        }
    }
    if (reverse)
    {
        vector.elements.reverse();
    }
    else if (length)
    {
        if (front)
        {
            vector.elements.move(1,length-1,0);
        }
        vector.elements.resize(length-1);
    }
    return FRE_OK;
}
}
