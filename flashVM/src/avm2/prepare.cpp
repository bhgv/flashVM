/* Copyright (c) 2026 bhgv
 * EN: Build an ABC method table and link verified calls within that block.
 * RU: Построить таблицу методов ABC и связать проверенные вызовы внутри блока.
 */
#include "prepare.hpp"
#include "reader.hpp"

namespace
{
using namespace fvm_avm2;


/* EN: Require plain signatures with wildcard parameters and wildcard or void results.
 * RU: Проверить сигнатуры с параметрами * и возвращаемым типом * или void. */
FVM_Result signature(const unsigned char *data, size_t size, const Block &block, const FVM_ABCMethod &method)
{
    if (method.return_type >= block.constants.public_names.size() && method.return_type)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (method.flags || (method.return_type && block.constants.public_names[method.return_type] != VoidName))
    {
        return FVM_UNSUPPORTED;
    }
    FVM_ABCReader types(data, size, method.parameter_types);
    for (unsigned long i = 0; i < method.parameters; ++i)
    {
        unsigned long type;
        if (!types.number(type) || (type && type >= block.constants.public_names.size()))
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (type)
        {
            return FVM_UNSUPPORTED;
        }
    }
    return FVM_OK;
}
}


/* EN/RU: See initializer.hpp. / См. initializer.hpp. */
FVM_Result fvm_avm2_prepare(FVM_AVM2Movie &movie, unsigned int frame, const unsigned char *data,
                           size_t size, const FVM_ABCLayout &layout, size_t limit)
{
    if (!layout.script_count || layout.class_count || layout.method_count != layout.body_count)
    {
        return FVM_UNSUPPORTED;
    }
    const size_t width = sizeof(FVM_ABCBody) + sizeof(FVM_ABCMethod) + sizeof(unsigned char) + sizeof(size_t);
    if (layout.method_count > limit / width)
    {
        return FVM_OUT_OF_MEMORY;
    }
    limit -= (size_t)layout.method_count * width;
    Block block(layout.method_count, movie.methods.size());
    FVM_Result result = read_constants(data, size, layout, limit, block.constants);
    if (result != FVM_OK)
    {
        return result;
    }
    size_t methods = layout.methods;
    size_t at = layout.bodies;
    for (size_t i = 0; i < block.bodies.size(); ++i)
    {
        FVM_ABCBody body;
        if (fvm_abc_read_method(data, size, methods, block.signatures[i]) != FVM_OK ||
            fvm_abc_read_body(data, size, layout.method_count, at, body) != FVM_OK || block.bodies[body.method].code)
        {
            return FVM_INVALID_ARGUMENT;
        }
        block.bodies[body.method] = body;
    }
    at = layout.scripts;
    unsigned long initializer = 0;
    for (unsigned long i = 0; i < layout.script_count; ++i)
    {
        unsigned long traits;
        if (fvm_abc_read_script(data, size, layout.method_count, at, initializer, &traits) != FVM_OK ||
            block.queued[initializer] || block.signatures[initializer].parameters)
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (traits)
        {
            return FVM_UNSUPPORTED;
        }
        block.queued[initializer] = 1;
    }
    block.queued.resize(0);
    block.queued.resize(layout.method_count);
    const size_t retained = movie.entries.size() * sizeof(Entry) + movie.instructions.size() * sizeof(Instruction);
    const size_t method_slots = limit >= retained ? (limit - retained) / sizeof(Method) : 0;
    if (block.base > method_slots || layout.method_count > method_slots - block.base)
    {
        return FVM_OUT_OF_MEMORY;
    }
    movie.methods.resize(block.base + layout.method_count);
    block.enqueue(initializer);
    for (size_t i = 0; i < block.pending.size(); ++i)
    {
        const size_t method = block.pending[i];
        result = signature(data, size, block, block.signatures[method]);
        if (result == FVM_OK)
        {
            result = fvm_avm2_compile(movie, block, method, limit);
        }
        if (result != FVM_OK)
        {
            return result;
        }
    }
    /* Only the last script is eager. The other scripts have no exports in this profile. */
    const Entry entry = {frame, block.base + initializer};
    movie.entries.push_back(entry);
    return FVM_OK;
}
