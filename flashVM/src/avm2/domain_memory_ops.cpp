/* Copyright (c) 2026 bhgv
 * EN: Execute checked little-endian AVM2 domain-memory instructions.
 * RU: Исполнять проверенные little-endian инструкции памяти домена AVM2.
 */
#include "activation.hpp"
#include "byte_array.hpp"
#include "byte_array_shared.hpp"
#include "byte_array_ids.h"
#include "domain_memory.hpp"
#include "host_bindings.hpp"
#include "../core/numeric_words.hpp"
#include <cstring>
#include <limits>
#include <cmath>

namespace fvm_avm2
{
namespace
{


/* EN: Return the exact width of a verified memory opcode.
 * RU: Вернуть точный размер проверенной инструкции памяти. */
size_t width(Opcode opcode)
{
    switch (opcode)
    {
    case LoadInt8:
    case StoreInt8:
        return 1U;
    case LoadInt16:
    case StoreInt16:
        return 2U;
    case LoadInt32:
    case StoreInt32:
    case LoadFloat32:
    case StoreFloat32:
        return 4U;
    default:
        return 8U;
    }
}


/* EN: Interpret a valid little-endian word according to the load opcode.
 * RU: Интерпретировать корректное little-endian слово согласно инструкции чтения. */
double loaded_number(Opcode opcode, uint64_t bits)
{
    if (opcode == LoadInt32)
    {
        return fvm_numeric_signed_word(static_cast<unsigned long>(bits));
    }
    if (opcode == LoadFloat32)
    {
        const uint32_t word = static_cast<uint32_t>(bits);
        float value;
        std::memcpy(&value, &word, sizeof(value));
        return value;
    }
    if (opcode == LoadFloat64)
    {
        double value;
        std::memcpy(&value, &bits, sizeof(value));
        return value;
    }
    return static_cast<double>(bits);
}


/* EN: Narrow the IEEE Number, explicitly dealing with values outside binary32.
 * Overflow is rounded to infinity at the round-to-nearest midpoint.
 * RU: Привести IEEE Number, отдельно обработав выход за диапазон binary32.
 * Переполнение округляется в бесконечность от середины интервала. */
float binary32(double number)
{
    const double limit = std::numeric_limits<float>::max();
    if (number != number)
    {
        return std::numeric_limits<float>::quiet_NaN();
    }
    if (number > limit || number < -limit)
    {
        const double magnitude = number < 0 ? -number : number;
        const double midpoint = limit + std::ldexp(1.0, std::numeric_limits<float>::max_exponent -
            std::numeric_limits<float>::digits - 1);
        const float narrowed = magnitude >= midpoint ? std::numeric_limits<float>::infinity() :
            std::numeric_limits<float>::max();
        return number < 0 ? -narrowed : narrowed;
    }
    return static_cast<float>(number);
}


/* EN: Encode a coerced Number as the bits required by the store opcode.
 * RU: Закодировать преобразованное число битами инструкции записи. */
uint64_t stored_word(Opcode opcode, double number)
{
    if (opcode == StoreFloat32)
    {
        const float narrowed = binary32(number);
        uint32_t word;
        std::memcpy(&word, &narrowed, sizeof(word));
        return word;
    }
    if (opcode == StoreFloat64)
    {
        uint64_t bits;
        std::memcpy(&bits, &number, sizeof(bits));
        return bits;
    }
    return fvm_numeric_word(number);
}
}


/* [GC:] EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::memory(const Instruction &ins)
{
    const Opcode opcode = ins.opcode;
    const bool store = memory_arity(opcode) == 2;
    const bool float_access = opcode == LoadFloat32 || opcode == LoadFloat64 ||
        opcode == StoreFloat32 || opcode == StoreFloat64;
    if (float_access && (sizeof(float) != 4 || sizeof(double) != 8 ||
        !std::numeric_limits<float>::is_iec559 || !std::numeric_limits<double>::is_iec559))
    {
        return FVM_UNSUPPORTED;
    }

    /* EN: Coercion can run guest code, so finish it before resolving the buffer.
     * RU: Преобразование может вызвать AS3, поэтому сначала выполнить его. */
    FVM_Value address = stack_.back();
    FVM_Result status = coerce_operand(address, IntType, FVM_AVM2_NO_CLASS);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_Value value;
    if (store)
    {
        value = stack_[stack_.size() - 2];
        status = coerce_operand(value, float_access ? NumberType : IntType, FVM_AVM2_NO_CLASS);
        if (status != FVM_OK)
        {
            return status;
        }
    }

    ByteArray *bytes = 0;
    status = current_domain_memory(script_, bytes);
    if (status != FVM_OK)
    {
        return status;
    }
    const size_t count = width(opcode);
    /* EN: No unchecked addition, pointer arithmetic or guest calls before bounds checks.
     * RU: До проверки границ не складывать смещение с длиной и не вычислять указатель. */
    bool outside;
    double loaded = 0;
    {
        ByteArrayWriteAccess access(*bytes);
        Bytes &storage = access.data();
        outside = address.number < 0 || storage.size() < count ||
            address.number > static_cast<double>(storage.size() - count);
        if (!outside)
        {
            unsigned char *data = storage.begin() + static_cast<size_t>(address.number);
            if (store)
            {
                write_byte_word(data, count, true, stored_word(opcode, value.number));
            }
            else
            {
                loaded = loaded_number(opcode, read_byte_word(data, count, true));
            }
        }
    }
    if (outside)
    {
        return raise_error(script_.context, NativeRangeError, "Domain memory address is out of bounds",
            FVM_AVM2_BYTES_RANGE_ERROR);
    }
    if (store)
    {
        stack_.pop_back();
        stack_.pop_back();
    }
    else
    {
        stack_.set_number(stack_.size() - 1, loaded);
    }
    return FVM_OK;
}
}
