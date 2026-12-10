/* Copyright (c) 2026 bhgv
 * EN: Stage fixed scalar method signatures and optional ABC constants.
 * RU: Подготовить скалярные сигнатуры методов и необязательные константы ABC.
 */
#include "prepare.hpp"
#include "reader.hpp"

namespace fvm_avm2
{


/* EN/RU: See prepare.hpp. / См. prepare.hpp. */
size_t plan_size(const FVM_AVM2Movie &movie)
{
    return movie.entries.size() * sizeof(Entry) + movie.methods.size() * sizeof(Method) +
        movie.instructions.size() * sizeof(Instruction) + movie.parameters.size() * sizeof(Parameter) +
        movie.slots.size() * sizeof(Slot) + movie.properties.size() * sizeof(Property) +
        movie.classes.size() * sizeof(Class) + movie.class_bytes + movie.member_names.size() * sizeof(TraitKey) +
        movie.symbols.size() * sizeof(fvm_detail::map<unsigned long, size_t>::entry);
}


/* EN/RU: See prepare.hpp. / См. prepare.hpp. */
FVM_Result prepare_signature(const Block &block, FVM_AVM2Movie &movie, size_t index, size_t limit)
{
    const FVM_ABCMethod &encoded = block.signatures[index];
    if (encoded.flags & ~(FVM_ABC_METHOD_OPTIONAL | FVM_ABC_METHOD_NAMES))
    {
        return FVM_UNSUPPORTED;
    }
    const size_t retained = plan_size(movie);
    if (retained > limit || encoded.parameters > (limit - retained) / sizeof(Parameter))
    {
        return FVM_OUT_OF_MEMORY;
    }
    Method &method = movie.methods[block.base + index];
    FVM_Result result = type_at(block.constants.names, encoded.return_type, method.result);
    if (result != FVM_OK)
    {
        return result;
    }
    method.parameters = movie.parameters.size();
    method.parameter_count = encoded.parameters;
    method.required = encoded.parameters - encoded.optional;
    FVM_ABCReader types(block.source.data, block.source.size, encoded.parameter_types);
    FVM_ABCReader defaults(block.source.data, block.source.size, encoded.option_data);
    for (size_t i = 0; i < method.parameter_count; ++i)
    {
        unsigned long name;
        Parameter param;
        if (!types.number(name))
        {
            return FVM_INVALID_ARGUMENT;
        }
        result = type_at(block.constants.names, name, param.type);
        if (result != FVM_OK || param.type == VoidType)
        {
            return result == FVM_OK ? FVM_INVALID_ARGUMENT : result;
        }
        fvm_value_undefined(&param.initial);
        if (i >= method.required)
        {
            unsigned long value;
            unsigned int kind;
            if (!defaults.number(value) || !defaults.byte(kind))
            {
                return FVM_INVALID_ARGUMENT;
            }
            result = constant_value(block.constants, kind, value, param.initial);
            if (result != FVM_OK)
            {
                return result;
            }
        }
        movie.parameters.push_back(param);
    }
    return FVM_OK;
}
}
