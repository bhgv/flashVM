/* Copyright (c) 2027 bhgv
 * [GC:] EN: Bounded FRE text transfers with the AVM2 charset table.
 * RU: Ограниченная передача текста FRE с таблицей кодировок AVM2.
 */


/* [GC:] EN: Peek a complete string including any length prefix. Use the
 * AVM2 BOM/NUL convention and require valid UTF-8 for the FRE result.
 * The current frame copies the borrowed bytes before the cursor advances.
 * RU: Проверить всю строку вместе с длиной. Применить правила BOM/NUL AVM2
 * и требовать корректный UTF-8 для FRE. Скопировать строку в текущий кадр
 * до изменения позиции. */
FREResult read_text(Frame &frame, FVM_ExecutionWorkScope &work, ByteArray &bytes,
    const fields::Member &method, const FVM_Value *argument, FREObject *out)
{
    fvm_avm2::ByteArrayReadAccess access(bytes);
    const size_t prefix = method.codec == fields::UTF ? FVM_AVM2_UTF_PREFIX_WIDTH : 0;
    uint32_t count = 0;
    if (prefix)
    {
        if (access.available() < prefix)
        {
            return FRE_ILLEGAL_STATE;
        }
        count = static_cast<uint32_t>(fvm_avm2::read_byte_word(
            access.data().begin()+bytes.position, prefix, bytes.little));
    }
    else if (!argument || !fvm_avm2::exact_byte_integer(*argument, false, count))
    {
        return FRE_TYPE_MISMATCH;
    }
    if (count > access.available()-prefix || fvm_avm2::charge_byte_array(work, count) != FVM_OK)
    {
        return FRE_ILLEGAL_STATE;
    }
    size_t size = count;
    const char *text = count ? reinterpret_cast<const char *>(access.data().begin()+bytes.position+prefix) : "";
    fields::utf8_span(text, size);
    if (fvm_utf8_validate(text, size, 0) != FVM_UTF8_OK)
    {
        return FRE_INVALID_ARGUMENT;
    }
    if (out)
    {
        FVM_Value value;
        if (fvm_value_string_bytes(&value, text, size) != FVM_OK)
        {
            return FRE_INVALID_ARGUMENT;
        }
        const FREResult status = frame.store(value, out);
        if (status != FRE_OK)
        {
            return status;
        }
    }
    bytes.position += prefix+count;
    return FRE_OK;
}


/* [GC:] EN: Read a byte count at the receiver cursor with encoding,
 * or the entire buffer without moving the cursor when encoding is null.
 * Copy the string into frame before publishing optional out and position.
 * RU: Прочитать count байт с курсора в кодировке encoding, а при нулевом
 * encoding весь массив без смены курсора. Скопировать строку в frame
 * до публикации необязательного out и позиции. */
FREResult decode_field(Frame &frame, FVM_ExecutionWorkScope &work, ByteArray &bytes,
    uint32_t count, const FVM_Value *encoding, FREObject *out)
{
    fvm_avm2::ByteArrayReadAccess access(bytes);
    const fvm_avm2::Bytes &data = access.data();
    FVM_Value text;
    FVM_Result status;
    if (!encoding)
    {
        const char *input = data.empty() ? "" : reinterpret_cast<const char *>(data.begin());
        status = fields::decode_bytes(frame.owner,work,input,data.size(),true,text);
    }
    else
    {
        if (count > access.available() || fvm_avm2::charge_byte_array(work,count) != FVM_OK)
        {
            return FRE_ILLEGAL_STATE;
        }
        const unsigned char *input = count ? data.begin()+bytes.position : 0;
        status = fields::decode_multibyte(frame.owner,*encoding,input,count,text);
    }
    if (status != FVM_OK)
    {
        return fvm_fre_collections::result(status);
    }
    if (out)
    {
        const FREResult saved = frame.store(text,out);
        if (saved != FRE_OK)
        {
            return saved;
        }
    }
    if (encoding)
    {
        bytes.position += count;
    }
    return FRE_OK;
}


/* [GC:] EN: Validate both counted values before any write. Read consumes
 * a uint32 length, write accepts a string. Debit frame only for growth
 * after the complete encoded bytes fit. The cursor and out commit together.
 * RU: Проверить оба аргумента до записи. Для чтения value задаёт длину
 * uint32, для записи строку. Списать из frame только успешный прирост.
 * Курсор и out изменяются вместе. */
FREResult multibyte(Frame &frame, FVM_ExecutionWorkScope &work, ByteArray &bytes,
    bool read, const FVM_Value &value, FREObject charset, FREObject *out)
{
    const FVM_Value *encoding = frame.find(charset);
    if (!encoding)
    {
        return FRE_INVALID_OBJECT;
    }
    if (encoding->type != FVM_VALUE_STRING)
    {
        return FRE_TYPE_MISMATCH;
    }
    if (read)
    {
        uint32_t count = 0;
        if (!fvm_avm2::exact_byte_integer(value,false,count))
        {
            return FRE_TYPE_MISMATCH;
        }
        return decode_field(frame,work,bytes,count,encoding,out);
    }
    if (value.type != FVM_VALUE_STRING)
    {
        return FRE_TYPE_MISMATCH;
    }
    const size_t limit = fvm_avm2::byte_array_limit(frame.owner);
    if (bytes.position > limit)
    {
        return FRE_INSUFFICIENT_MEMORY;
    }
    if (fvm_avm2::charge_byte_array(work,fvm_value_string_size(&value)) != FVM_OK)
    {
        return FRE_ILLEGAL_STATE;
    }
    fvm_avm2::Bytes encoded;
    const FVM_Result result = fields::encode_multibyte(*encoding,value,limit-bytes.position,encoded);
    if (result != FVM_OK)
    {
        return fvm_fre_collections::result(result);
    }
    if (!encoded.empty())
    {
        const size_t end = bytes.position+encoded.size();
        const size_t growth = end > bytes.data.size() ? end-bytes.data.size() : 0;
        if (growth > frame.available)
        {
            return FRE_INSUFFICIENT_MEMORY;
        }
        fvm_avm2::ByteArrayWriteAccess access(bytes);
        if (growth)
        {
            const FVM_Result status = access.resize(frame.owner,work,end);
            if (status != FVM_OK)
            {
                return fvm_fre_collections::result(status);
            }
        }
        std::memcpy(access.data().begin()+bytes.position,encoded.begin(),encoded.size());
        bytes.position = end;
        frame.available -= growth;
    }
    if (out)
    {
        *out = 0;
    }
    return FRE_OK;
}
