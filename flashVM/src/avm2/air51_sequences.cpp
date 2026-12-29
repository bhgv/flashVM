/* Copyright (c) 2026 bhgv
 * [GC:] EN: AIR 51 string affixes and loose-equality collection queries.
 * RU: Префиксы/суффиксы строк и поиск в коллекциях по нестрогому равенству AIR 51.
 */
#include "air51_sequences.hpp"
#include "activation.hpp"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "domain_resource.hpp"
#include "array_instance.hpp"
#include "string_ranges.hpp"
#include "vector_value.hpp"
#include "../swf/air_profile.hpp"

namespace fvm_avm2
{

/* EN/RU: See air51_sequences.hpp. / См. air51_sequences.hpp. */
bool air51_string_key(const FVM_Value &key)
{
    return core_name(key, "startsWith") || core_name(key, "endsWith");
}


/* EN/RU: See air51_sequences.hpp. / См. air51_sequences.hpp. */
bool air51_collection_key(const FVM_Value &key)
{
    return core_name(key, "includes") || core_name(key, "isEmpty");
}


/* EN/RU: See air51_sequences.hpp. / См. air51_sequences.hpp. */
size_t air51_sequence_arity(FVM_Context *context, const FVM_Value &key, bool string)
{
    const FVM_AVM2Movie *caller = context ? fvm_avm2_domain_plan(context->avm2_calling_movie) : 0;
    if (!caller || caller->swf_version != fvm_air::Air51Header ||
        !(string ? air51_string_key(key) : air51_collection_key(key)))
    {
        return FVM_AVM2_NO_METHOD;
    }
    return core_name(key, "isEmpty") ? 0U : 1U;
}


/* [GC:] EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::air51_string(const FVM_Value &receiver, const FVM_Value &key,
                                    size_t count, const FVM_Value *args, FVM_Value &out)
{
    if (air51_sequence_arity(script_.context, key, true) == FVM_AVM2_NO_METHOD)
    {
        return raise_error(script_.context, NativeReferenceError, "String affix requires AIR 51",
            FVM_AVM2_SEALED_READ_ERROR);
    }
    if (count != 1)
    {
        return raise_error(script_.context, NativeArgumentError, "Wrong String affix argument count",
            FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    fvm_detail::vector<FVM_Value> values(2);
    values[0] = receiver;
    values[1] = args[0];
    FVM_ValueVectorRootScope roots(script_.context, values);
    const size_t limit = available_ / sizeof(unsigned int);
    Units text, needle;
    FVM_Result status = decode_text(script_, values[0], limit, text);
    if (status == FVM_OK)
    {
        status = coerce_operand(values[1], StringType, FVM_AVM2_NO_CLASS, true);
    }
    if (status == FVM_OK)
    {
        status = decode_text(script_, values[1], limit - text.size(), needle);
    }
    if (status != FVM_OK)
    {
        return status;
    }
    bool match = needle.size() <= text.size();
    if (match)
    {
        const size_t start = core_name(key, "startsWith") ? 0 : text.size() - needle.size();
        for (size_t i = 0; i < needle.size() && match; ++i)
        {
            status = script_.work.step();
            if (status != FVM_OK)
            {
                return status;
            }
            match = text[start + i] == needle[i];
        }
    }
    fvm_value_boolean(&out, match);
    return FVM_OK;
}


/* [GC:] EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::air51_collection(const FVM_Value &receiver, const FVM_Value &key,
                                        size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = script_.context;
    const size_t arity = air51_sequence_arity(context, key, false);
    if (arity == FVM_AVM2_NO_METHOD)
    {
        return raise_error(context, NativeReferenceError, "Collection query requires AIR 51",
            FVM_AVM2_SEALED_READ_ERROR);
    }
    if (count != arity)
    {
        return raise_error(context, NativeArgumentError, "Wrong collection query argument count",
            FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    VectorValue *vector = vector_value(context, receiver);
    if (!vector && !array_receiver(context, receiver))
    {
        return raise_error(context, NativeTypeError, "Expected Array or Vector", FVM_AVM2_COERCION_ERROR);
    }
    fvm_detail::vector<FVM_Value> values(4);
    values[0] = receiver;
    if (count)
    {
        values[1] = args[0];
    }
    FVM_ValueVectorRootScope roots(context, values);
    unsigned long length = 0;
    FVM_Result status = FVM_OK;
    if (vector)
    {
        length = static_cast<unsigned long>(vector->elements.size());
    }
    else
    {
        status = array_scan_length(values[0], length);
    }
    if (status != FVM_OK)
    {
        return status;
    }
    if (!arity)
    {
        fvm_value_boolean(&out, length == 0);
        return FVM_OK;
    }
    /* [GC:] EN: Keep the current value across == (which can run guest code).
     * Use the original length bound but never retain a dense element reference.
     * RU: Удерживать текущее значение при == (может выполнить гостевой код).
     * Использовать исходную длину, не сохраняя ссылок на плотные элементы. */
    for (unsigned long i = 0; i < length; ++i)
    {
        status = script_.work.step();
        if (status != FVM_OK)
        {
            return status;
        }
        if (vector)
        {
            if (i >= vector->elements.size())
            {
                break;
            }
            values[2] = vector->elements[i];
        }
        else
        {
            status = array_scan_element(values[0], i, values[2]);
            if (status != FVM_OK)
            {
                return status;
            }
        }
        status = scalar_pair(Equals, values[2], values[1], values[3]);
        if (status != FVM_OK)
        {
            return status;
        }
        if (values[3].boolean)
        {
            fvm_value_boolean(&out, 1);
            return FVM_OK;
        }
    }
    fvm_value_boolean(&out, 0);
    return FVM_OK;
}
}
