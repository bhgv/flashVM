/* Copyright (c) 2026 bhgv
 * EN: Stage method signatures and verify their types across class overrides.
 * RU: Подготовить сигнатуры и проверить типы при переопределении методов.
 */
#include "prepare.hpp"
#include "reader.hpp"
#include "external_classes.hpp"

namespace fvm_avm2
{


/* EN/RU: See prepare.hpp. / См. prepare.hpp. */
size_t plan_size(const FVM_AVM2Movie &movie)
{
    return movie.abc_blocks.size() * sizeof(FVM_AVM2BlockImage) +
        movie.entries.size() * sizeof(Entry) + movie.methods.size() * sizeof(Method) +
        movie.instructions.size() * sizeof(Instruction) + movie.parameters.size() * sizeof(Parameter) +
        movie.source_locations.size() * sizeof(SourceLocation) +
        movie.debug_locals.size() * sizeof(DebugLocal) +
        movie.slots.size() * sizeof(Slot) + movie.properties.size() * sizeof(Property) +
        movie.classes.size() * sizeof(Class) + movie.class_bytes + movie.member_names.size() * sizeof(TraitKey) +
        movie.fields.size() * sizeof(ClassField) + movie.activation_slots.size() * sizeof(ActivationSlot) +
        movie.handlers.size() * sizeof(ExceptionHandler) + movie.switch_targets.size() * sizeof(size_t) +
        movie.script_traits.size() * sizeof(fvm_detail::map<ScriptTraitKey, Property>::entry) +
        movie.exported_traits.size() * sizeof(fvm_detail::map<TraitKey, Property>::entry) +
        movie.protected_spaces.size() * sizeof(fvm_detail::map<size_t, size_t>::entry) +
        movie.symbols.size() * sizeof(fvm_detail::map<unsigned long, size_t>::entry);
}


/* EN/RU: See prepare.hpp. / См. prepare.hpp. */
FVM_Result prepare_signature(Block &block, Linker &linker, size_t index)
{
    FVM_AVM2Movie &movie = linker.movie;
    const size_t limit = linker.limit;
    const FVM_ABCMethod &encoded = block.signatures[index];
    if (encoded.name && encoded.name >= block.constants.strings.size())
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (encoded.flags & ~(FVM_ABC_METHOD_OPTIONAL | FVM_ABC_METHOD_NAMES |
                          FVM_ABC_METHOD_ACTIVATION | FVM_ABC_METHOD_DXNS | FVM_ABC_METHOD_ARG_LOCAL))
    {
        return FVM_UNSUPPORTED;
    }
    const size_t retained = plan_size(movie);
    if (retained > limit || encoded.parameters > (limit - retained) / sizeof(Parameter))
    {
        return FVM_OUT_OF_MEMORY;
    }
    Method &method = movie.methods[block.base + index];
    ScriptLink &script = block.scripts[method.entry - block.first_entry];
    fvm_value_undefined(&method.name);
    if (encoded.name)
    {
        method.name = block.constants.strings[encoded.name];
    }
    size_t pending_bytes = encoded.parameters * sizeof(Parameter);
    FVM_Result result = resolve_runtime_type(linker, block, script, encoded.return_type, pending_bytes,
                                             method.result, method.result_class);
    if (result != FVM_OK)
    {
        return result;
    }
    method.parameters = movie.parameters.size();
    method.parameter_count = encoded.parameters;
    method.required = encoded.parameters - encoded.optional;
    method.arguments_object = (encoded.flags & FVM_ABC_METHOD_ARGUMENTS) != 0;
    method.sets_dxns = (encoded.flags & FVM_ABC_METHOD_DXNS) != 0;
    method.rest = (encoded.flags & FVM_ABC_METHOD_REST) != 0;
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
        result = resolve_runtime_type(linker, block, script, name, pending_bytes, param.type, param.klass);
        if (result != FVM_OK || param.type == VoidType)
        {
            return result == FVM_OK ? FVM_INVALID_ARGUMENT : result;
        }
        param.namespace_initial = false;
        fvm_value_undefined(&param.initial);
        if (i >= method.required)
        {
            unsigned long value;
            unsigned int kind;
            if (!defaults.number(value) || !defaults.byte(kind))
            {
                return FVM_INVALID_ARGUMENT;
            }
            result = constant_value(block.constants, kind, value, param.initial, param.namespace_initial);
            if (result != FVM_OK)
            {
                return result;
            }
        }
        movie.parameters.push_back(param);
        pending_bytes -= sizeof(Parameter);
    }
    return FVM_OK;
}


/* EN/RU: See prepare.hpp. / См. prepare.hpp. */
FVM_Result verify_override(Linker &linker, size_t inherited, size_t overriding)
{
    const FVM_AVM2Movie &movie = linker.movie;
    const Block &base = *linker.blocks[movie.entries[movie.methods[inherited].entry].block];
    const Block &derived = *linker.blocks[movie.entries[movie.methods[overriding].entry].block];
    const FVM_ABCMethod &first = base.signatures[inherited - base.base];
    const FVM_ABCMethod &second = derived.signatures[overriding - derived.base];
    if (first.parameters != second.parameters || first.optional != second.optional ||
        ((first.flags ^ second.flags) & FVM_ABC_METHOD_REST))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_ABCReader base_types(base.source.data, base.source.size, first.parameter_types);
    FVM_ABCReader derived_types(derived.source.data, derived.source.size, second.parameter_types);
    unsigned long before = first.return_type, after = second.return_type;
    for (unsigned long i = 0; i <= first.parameters; ++i)
    {
        if (i && (!base_types.number(before) || !derived_types.number(after)))
        {
            return FVM_INVALID_ARGUMENT;
        }
        Type first_type, second_type;
        size_t first_class, second_class;
        const FVM_Result first_result = resolve_type(linker, base, before, first_type, first_class);
        if (first_result != FVM_OK && first_result != FVM_UNSUPPORTED)
        {
            return first_result;
        }
        const FVM_Result second_result = resolve_type(linker, derived, after, second_type, second_class);
        if (first_result == FVM_UNSUPPORTED && second_result == FVM_UNSUPPORTED)
        {
            ExternalBase first_definition = {0, FVM_AVM2_NO_CLASS};
            ExternalBase second_definition = {0, FVM_AVM2_NO_CLASS};
            FVM_Result result = resolve_external_definition(linker, base, before, first_definition);
            if (result == FVM_OK)
            {
                result = resolve_external_definition(linker, derived, after, second_definition);
            }
            if (result != FVM_OK)
            {
                return result == FVM_NOT_FOUND ? FVM_INVALID_ARGUMENT : result;
            }
            if (first_definition.movie != second_definition.movie || first_definition.index != second_definition.index)
            {
                return FVM_INVALID_ARGUMENT;
            }
            continue;
        }
        if (first_result != FVM_OK || second_result != FVM_OK)
        {
            return first_result != FVM_OK ? first_result : second_result;
        }
        if (first_type != second_type || first_class != second_class)
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    return FVM_OK;
}
}
