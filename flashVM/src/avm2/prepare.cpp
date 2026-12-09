/* Copyright (c) 2026 bhgv
 * EN: Build an ABC method table and link verified calls within that block.
 * RU: Построить таблицу методов ABC и связать проверенные вызовы внутри блока.
 */
#include "prepare.hpp"

using namespace fvm_avm2;


/* EN/RU: See initializer.hpp. / См. initializer.hpp. */
FVM_Result fvm_avm2_prepare(FVM_AVM2Movie &movie, unsigned int frame, const unsigned char *data,
                           size_t size, const FVM_ABCLayout &layout, bool lazy, const char *root_name,
                           size_t limit)
{
    if (!layout.script_count || layout.method_count != layout.body_count ||
        (layout.class_count && (layout.class_count != 1 || layout.script_count != 1 || !root_name || frame != 1)) ||
        (lazy && !layout.class_count))
    {
        return FVM_UNSUPPORTED;
    }
    if (layout.class_count && movie.document_class.entry != (size_t)-1)
    {
        return FVM_INVALID_ARGUMENT;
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
    const size_t names = block.constants.names.values.size();
    if (names > limit / sizeof(size_t))
    {
        return FVM_OUT_OF_MEMORY;
    }
    limit -= names * sizeof(size_t);
    block.linked_names.resize(names);
    block.link_budget = limit;
    at = layout.scripts;
    unsigned long initializer = 0;
    unsigned long trait_count = 0;
    size_t trait_offset = 0;
    for (unsigned long i = 0; i < layout.script_count; ++i)
    {
        if (fvm_abc_read_script(data, size, layout.method_count, at, initializer, &trait_count, &trait_offset) != FVM_OK ||
            block.queued[initializer] || block.signatures[initializer].parameters)
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (trait_count && layout.script_count != 1)
        {
            return FVM_UNSUPPORTED;
        }
        block.queued[initializer] = 1;
    }
    block.queued.resize(0);
    block.queued.resize(layout.method_count);
    block.script_init = initializer;
    if (layout.class_count)
    {
        result = read_document_class(data, size, layout, root_name, block, movie.document_class);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    const size_t first_slot = movie.slots.size();
    result = read_script_traits(data, size, trait_offset, trait_count, movie, block, limit);
    if (result != FVM_OK)
    {
        return result;
    }
    if (block.document_class)
    {
        if (movie.document_class.slot == (size_t)-1)
        {
            return FVM_INVALID_ARGUMENT;
        }
        movie.document_class.entry = movie.entries.size();
    }
    const size_t retained = plan_size(movie);
    if (retained > limit || sizeof(Entry) > limit - retained ||
        layout.method_count > (limit - retained - sizeof(Entry)) / sizeof(Method))
    {
        return FVM_OUT_OF_MEMORY;
    }
    limit -= sizeof(Entry);
    movie.methods.resize(block.base + layout.method_count);
    block.enqueue(initializer);
    for (size_t i = 0; i < block.pending.size(); ++i)
    {
        const size_t method = block.pending[i];
        result = prepare_signature(data, size, block, movie, method, limit);
        if (result == FVM_OK)
        {
            result = fvm_avm2_compile(movie, block, method, limit);
        }
        if (result != FVM_OK)
        {
            return result;
        }
    }
    /* Only the last script is eager. Multiple scripts currently require empty traits. */
    const Entry entry = {frame, block.base + initializer, first_slot, movie.slots.size() - first_slot};
    movie.entries.push_back(entry);
    return FVM_OK;
}
