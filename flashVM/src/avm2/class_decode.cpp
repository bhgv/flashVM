/* Copyright (c) 2026 bhgv
 * EN: Verify class creation and constructor chaining operands in ABC.
 * RU: Проверять операнды создания классов и вызова их конструкторов в ABC.
 */
#include "instruction_decode.hpp"
#include "events.hpp"

namespace fvm_avm2
{


/* EN/RU: See instruction_decode.hpp. / См. instruction_decode.hpp. */
FVM_Result decode_class_instruction(FVM_ABCReader &reader, const FVM_ABCBody &body, Linker &linker,
                                    const Block &block, ScriptLink &script, const Method &method, Record &record)
{
    switch (record.op.opcode)
    {
    case ConstructSuper:
    {
        if (method.klass == FVM_AVM2_NO_CLASS || block.base + body.method != linker.movie.classes[method.klass].instance_init)
        {
            return FVM_UNSUPPORTED;
        }
        if (decode_arguments(reader, body, record) != FVM_OK)
        {
            return FVM_INVALID_ARGUMENT;
        }
        const Class &owner = linker.movie.classes[method.klass];
        const size_t parent = owner.base_class;
        if (parent == FVM_AVM2_NO_CLASS)
        {
            if (owner.external_base.movie)
            {
                const FVM_AVM2Movie &movie = *owner.external_base.movie;
                const Class &base = movie.classes[owner.external_base.index];
                const Method &constructor = movie.methods[base.instance_init];
                return record.op.arguments >= constructor.required &&
                    (constructor.rest || record.op.arguments <= constructor.parameter_count) ?
                    FVM_OK : FVM_INVALID_ARGUMENT;
            }
            if (event_constructor(owner.base))
            {
                const size_t required = owner.base == NativeEventDispatcher ? 0U : 1U;
                return record.op.arguments >= required && record.op.arguments <= event_constructor_arity(owner.base) ?
                    FVM_OK : FVM_INVALID_ARGUMENT;
            }
            return record.op.arguments && owner.base != NativeArray ? FVM_UNSUPPORTED : FVM_OK;
        }
        const Class &base = linker.movie.classes[parent];
        const Block &declaring = *linker.blocks[linker.movie.entries[base.entry].block];
        const FVM_ABCMethod &constructor = declaring.signatures[base.instance_init - declaring.base];
        return fvm_abc_accepts_arguments(constructor, record.op.arguments) ? FVM_OK : FVM_INVALID_ARGUMENT;
    }
    case NewClass:
    {
        unsigned long value;
        if (!reader.number(value))
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (value >= block.class_names.size() || linker.movie.classes[block.first_class + value].entry != script.entry ||
            block.base + body.method != linker.movie.entries[script.entry].method)
        {
            return FVM_INVALID_ARGUMENT;
        }
        record.op.index = block.first_class + value;
        record.pops = record.pushes = 1;
        return FVM_OK;
    }
    default:
        return FVM_UNSUPPORTED;
    }
}
}
