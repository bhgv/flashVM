/* FlashVM: AsciiToChar/MBAsciiToChar over explicit rooted values. */
#include "support.hpp"
#include "string_operations.hpp"


/* EN: Write legacy character bytes as widened units. The signed Int32 value
 * selects one or two bytes; a preceding zero terminates the sequence.
 * RU: Записать старые байты символа как расширенные единицы. Знаковое Int32
 * определяет число байтов. Нулевой байт завершает последовательность. */
static size_t legacy_character(double number, FVM_AVM1StringMode mode, unsigned short *units)
{
    const unsigned long bits = (unsigned long)(long)number;
    const unsigned short last = (unsigned short)(bits & FVM_STRING_LEGACY_BYTE_MASK);
    if (mode == FVM_AVM1_STRING_MB_ACTION && number > FVM_STRING_LEGACY_BYTE_MASK)
    {
        units[0] = (unsigned short)((bits >> FVM_STRING_LEGACY_BYTE_BITS) & FVM_STRING_LEGACY_BYTE_MASK);
        units[1] = last;
        return units[0] ? (units[1] ? 2 : 1) : 0;
    }
    units[0] = last;
    return units[0] ? 1 : 0;
}


/* EN/RU: See string_operations.hpp. / См. string_operations.hpp. */
FVM_Result fvm_avm1_char_from_code(FVM_Context *c, FVM_AVM1StringMode mode, const FVM_Value *input, FVM_Value *out)
{
    if (!c || !out || fvm_validate_value(c, input) != FVM_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {


        /* [GC:] Keep the numeric-coercion receiver alive until the operation completes. */
        FVM_ExecutionRoots roots(c, FVM_STRING_UNARY_ROOT_COUNT);
        roots.values[FVM_STRING_UNARY_INPUT_ROOT] = *input;
        FVM_Value number;
        FVM_Result status = fvm_exec_to_number(c, 1, &roots.values[FVM_STRING_UNARY_INPUT_ROOT], &number);
        if (status != FVM_OK)
        {
            return status;
        }
        const bool legacy = c->swf_loaded && c->swf_info.version < FVM_SWF_VERSION_6;
        unsigned short units[2];
        size_t count = 0;
        if (legacy && mode != FVM_AVM1_STRING_API)
        {
            count = legacy_character(number.number, mode, units);
        }
        else
        {
            unsigned short code = (unsigned short)((unsigned long)(long)number.number & FVM_UTF16_UNIT_MASK);
            if (legacy && code >= FVM_UTF8_ASCII_LIMIT)
            {
                return FVM_UNSUPPORTED;
            }
            if ((mode == FVM_AVM1_STRING_API || !c->swf_loaded) &&
                code >= FVM_UNICODE_SURROGATE_MIN && code <= FVM_UNICODE_SURROGATE_MAX)
            {
                code = FVM_UNICODE_REPLACEMENT_CHARACTER;
            }
            units[0] = code;
            count = code ? 1 : 0;
        }
        FVM_Value result;
        status = fvm_value_string_utf16(c, units, count, &result);
        if (status == FVM_OK)
        {
            *out = result;
        }
        return status;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* EN/RU: See flashvm/execution.h. / См. flashvm/execution.h. */
extern "C" FVM_Result fvm_exec_char_from_code(FVM_Context *c, const FVM_Value *input, FVM_Value *out)
{
    return fvm_avm1_char_from_code(c, FVM_AVM1_STRING_API, input, out);
}
