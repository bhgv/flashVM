/* Copyright (c) 2027 bhgv
 * [GC:] EN: AMF0 and AMF3 on private FRE ByteArrays without invoking guest callbacks.
 * RU: AMF0 и AMF3 на локальных ByteArray FRE без вызовов гостевых обработчиков.
 */


/* [GC:] EN: Decode one record without advancing bytes. Root a returned
 * object in frame before publishing the cursor and optional result token.
 * RU: Разобрать запись без продвижения bytes. Удержать объект в frame
 * до изменения курсора и выдачи необязательного токена результата. */
FREResult amf_read(Frame &frame, FVM_ExecutionWorkScope &work, ByteArray &bytes, FREObject *out)
{
    size_t used = 0;
    size_t remaining = frame.available;
    FVM_Value result;
    {
        fvm_avm2::ByteArrayReadAccess access(bytes);
        if (!access.available())
        {
            return FRE_ILLEGAL_STATE;
        }
        const unsigned char *data = access.data().begin() + bytes.position;
        const size_t limit = std::min(access.available(), static_cast<size_t>(FVM_SOL_MAX_BYTES));
        const FVM_Result status = bytes.encoding == FVM_AMF_ENCODING_0 ?
            fvm_sol::read_value(frame.owner, 0, data, limit, &result, &used, &work, &remaining) :
            fvm_avm2::read_amf3_data(frame.owner, work, data, access.available(), remaining, result, used);
        if (status != FVM_OK)
        {
            return fvm_fre_collections::result(status);
        }
    }
    const size_t before = frame.available;
    frame.available = remaining;
    if (out)
    {
        const FREResult status = frame.store(result, out, true);
        if (status != FRE_OK)
        {
            frame.available = before;
            return status;
        }
    }
    bytes.position += used;
    return FRE_OK;
}


/* [GC:] EN: Encode the rooted value before growing the destination, even
 * for a self snapshot. Reserve both wire payload and growth before mutation.
 * RU: Сначала кодировать удерживаемое значение, включая снимок самого
 * приёмника. Проверить место для записи и роста до изменения массива. */
FREResult amf_write(Frame &frame, FVM_ExecutionWorkScope &work, ByteArray &bytes,
    const FVM_Value &value, FREObject *out)
{
    const size_t limit = fvm_avm2::byte_array_limit(frame.owner);
    if (bytes.position >= limit)
    {
        return FRE_INSUFFICIENT_MEMORY;
    }
    fvm_avm2::Bytes wire;
    const size_t capacity = std::min(frame.available, limit - bytes.position);
    const FVM_Result encoded = bytes.encoding == FVM_AMF_ENCODING_0 ?
        fvm_sol::write_remoting(frame.owner, 1, &value,
            std::min(capacity, static_cast<size_t>(FVM_SOL_MAX_BYTES)), false, wire, &work, FVM_OUT_OF_MEMORY) :
        fvm_avm2::write_amf3_data(frame.owner, work, value, frame.available, limit - bytes.position, wire);
    if (encoded != FVM_OK)
    {
        return encoded == FVM_UNSUPPORTED ? FRE_TYPE_MISMATCH : fvm_fre_collections::result(encoded);
    }
    const size_t end = bytes.position + wire.size();
    const size_t prior = bytes.data.size();
    const size_t growth = end > prior ? end - prior : 0;
    if (wire.size() > frame.available || growth > frame.available - wire.size())
    {
        return FRE_INSUFFICIENT_MEMORY;
    }
    fvm_avm2::ByteArrayWriteAccess access(bytes);
    if (growth)
    {
        const FVM_Result status = access.resize(frame.owner, work, end);
        if (status != FVM_OK)
        {
            return fvm_fre_collections::result(status);
        }
    }
    std::memcpy(access.data().begin() + bytes.position, wire.begin(), wire.size());
    bytes.position = end;
    frame.available -= growth;
    if (out)
    {
        *out = 0;
    }
    return FRE_OK;
}


/* EN: Check the exact read or write arity and the current frame token.
 * Leave other encodings outside this callback-free subset.
 * RU: Проверить число аргументов чтения или записи и токен текущего кадра.
 * Поддерживаются AMF0 и AMF3 без вызова гостя. */
FREResult amf_method(Frame &frame, ByteArray &bytes, bool input, uint32_t argc,
    FREObject *argv, FREObject *out)
{
    if (argc != (input ? 0U : 1U))
    {
        return FRE_INVALID_ARGUMENT;
    }
    const FVM_Value *value = input ? 0 : frame.find(argv[0]);
    if (!input && !value)
    {
        return FRE_INVALID_OBJECT;
    }
    if (bytes.encoding != FVM_AMF_ENCODING_3 && bytes.encoding != FVM_AMF_ENCODING_0)
    {
        return FRE_NO_SUCH_NAME;
    }
    FVM_ExecutionWorkScope work(frame.owner);
    return input ? amf_read(frame, work, bytes, out) : amf_write(frame, work, bytes, *value, out);
}
