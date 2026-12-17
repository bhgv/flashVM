/* Copyright (c) 2026 bhgv
 * [GC:] EN: Read a complete SOL file and return staged class initializers.
 * RU: Прочитать целый SOL и вернуть подготовленные инициализаторы классов.
 */


/* [GC:] EN: Validate the file envelope and read its top-level named data.
 * RU: Проверить заголовок файла и прочитать именованные данные верхнего уровня. */
FVM_Object *Reader::record(bool accept_amf3)
{
    require(integer(2) == signature && integer(4) == size_ - envelope_size);
    require(!std::memcmp(take(sizeof(magic)), magic, sizeof(magic)));
    const size_t name_length = integer(2);
    text(name_length);
    const unsigned long mode = integer(4);
    if (mode == encoding_amf3 && accept_amf3)
    {
        FVM_Object *out = 0;
        const FVM_Result result = fvm_avm2::read_amf3_sol_fields(context_, bytes_ + pos_, size_ - pos_, &out);
        require(result == FVM_OK, result);
        return out;
    }
    require(mode == encoding, FVM_UNSUPPORTED);
    FVM_Object *out = object();
    if (adobe_)
    {
        add_reference(0); /* Adobe reserves the implicit data object's slot. */
    }
    while (pos_ < size_)
    {
        const size_t length = integer(2);
        const char *key = text(length);
        property(out, fvm_detail::string(key, length), value(0));
        require(integer(1) == 0);
    }
    return out;
}


/* [GC:] EN/RU: See sol.hpp. / См. sol.hpp. */
FVM_Result read(FVM_Context *context, FVM_Object *factories, FVM_Object *registry, unsigned int version, const void *input,
                size_t size, FVM_Object **out, Initializers &initializers, bool accept_amf3)
{
    if (!context || !input || !size || size > FVM_SOL_MAX_BYTES || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        FVM_NativeCallGuard guard(context);
        Initializers staged;
        Reader reader(context, factories, input, size, version, &staged, registry);
        *out = reader.record(accept_amf3);
        initializers.swap(staged);
        return FVM_OK;
    }
    catch (const Failure &error)
    {
        return error.result;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}
