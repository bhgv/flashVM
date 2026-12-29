/* Copyright (c) 2026 bhgv
 * EN: Adapt counted VM strings to the scalar-only TextField layout.
 * RU: Преобразование строк VM заданной длины для скалярной раскладки TextField.
 */


/* [GC:] EN: Borrow already valid source or retain a normalized copy in context.
 * Combine adjacent high/low WTF-8 units; reject isolated units without publishing out.
 * max_bytes bounds canonical bytes, oversized selects the caller's prior limit status.
 * RU: Заимствовать правильную source или сохранить нормализованную копию в context.
 * Объединить соседние старшую/младшую единицы WTF-8; одиночные отклонить без записи out.
 * max_bytes ограничивает канонические байты, oversized задаёт исходный код превышения.
 */
static FVM_Result text_scalar_string(FVM_Context *context, const FVM_Value &source,
    size_t max_bytes, FVM_Result oversized, FVM_Value &out)
{
    if (source.type != FVM_VALUE_STRING || !source.string)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const size_t size = fvm_string_size(source);
    /* Two surrogate units consume six bytes instead of four; larger inputs cannot fit. */
    if (size > max_bytes + max_bytes / 2)
    {
        return oversized;
    }
    if (fvm_utf8_validate(source.string, size, 0) == FVM_UTF8_OK)
    {
        if (size > max_bytes)
        {
            return oversized;
        }
        out = source;
        return FVM_OK;
    }
    try
    {
        fvm_detail::vector<char> canonical;
        canonical.reserve(size < max_bytes ? size : max_bytes);
        for (size_t pos = 0; pos < size;)
        {
            unsigned long cp = 0;
            FVM_Result result = fvm_string_read(source.string, size, pos, cp);
            if (result != FVM_OK)
            {
                return result;
            }
            if (cp >= FVM_UTF16_HIGH_SURROGATE_BASE && cp <= FVM_UTF16_HIGH_SURROGATE_MAX)
            {
                unsigned long low = 0;
                if (fvm_string_read(source.string, size, pos, low) != FVM_OK ||
                    low < FVM_UTF16_LOW_SURROGATE_BASE || low > FVM_UTF16_LOW_SURROGATE_MAX)
                {
                    return FVM_INVALID_ARGUMENT;
                }
                cp = FVM_UTF16_SUPPLEMENTARY_OFFSET +
                    ((cp - FVM_UTF16_HIGH_SURROGATE_BASE) << FVM_UTF16_PAIR_PAYLOAD_BITS) +
                    (low - FVM_UTF16_LOW_SURROGATE_BASE);
            }
            else if (cp >= FVM_UTF16_LOW_SURROGATE_BASE && cp <= FVM_UTF16_LOW_SURROGATE_MAX)
            {
                return FVM_INVALID_ARGUMENT;
            }
            result = fvm_string_append(cp, canonical);
            if (result != FVM_OK)
            {
                return result;
            }
            if (canonical.size() > max_bytes)
            {
                return oversized;
            }
        }
        return fvm_text_owned_bytes(context, canonical.begin(), canonical.size(), out);
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}
