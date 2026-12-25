/* Copyright (c) 2026 bhgv
 * EN: Register all script declarations in a movie, then verify reachable ABC methods.
 * RU: Зарегистрировать все объявления фильма и проверить достижимые методы ABC.
 */
#include "prepare.hpp"
#include "vector_types.hpp"
#include "abc_ids.h"
#include "../swf/format_constants.h"
#include <cstring>

namespace fvm_avm2
{


/* EN/RU: See prepare.hpp. / См. prepare.hpp. */
Linker::Linker(FVM_AVM2Movie &plan, size_t allowance, FVM_Object *application)
    : movie(plan), scope(application), limit(allowance), lookup_budget(allowance), next_namespace(1)
{
}


/* EN/RU: See prepare.hpp. / См. prepare.hpp. */
Linker::~Linker()
{
    for (size_t i = 0; i < blocks.size(); ++i)
    {
        delete blocks[i];
    }
}


/* EN/RU: See prepare.hpp. / См. prepare.hpp. */
bool Linker::charge(size_t bytes)
{
    const size_t retained = plan_size(movie);
    if (retained > limit || bytes > limit - retained)
    {
        return false;
    }
    limit -= bytes;
    return true;
}


/* EN/RU: See prepare.hpp. / См. prepare.hpp. */
void Linker::enqueue(size_t method, size_t entry)
{
    if (movie.methods[method].entry == FVM_AVM2_NO_ENTRY)
    {
        movie.methods[method].entry = entry;
    }
    if (!queued[method])
    {
        pending.push_back(method);
        queued[method] = 1;
    }
}

namespace
{


/* EN: Set the lexical owner of an initializer once, before verification.
 * RU: Один раз назначить владельца инициализатора до проверки. */
FVM_Result declare_initializer(FVM_AVM2Movie &movie, size_t method, size_t entry)
{
    if (movie.methods[method].entry != FVM_AVM2_NO_ENTRY || movie.methods[method].klass != FVM_AVM2_NO_CLASS)
    {
        return FVM_INVALID_ARGUMENT;
    }
    movie.methods[method].entry = entry;
    return FVM_OK;
}


/* EN: Assign each script in the block an entry and resolve the document trait's owner.
 * RU: Назначить каждому скрипту блока запись и разрешить владельца класса документа. */
FVM_Result declare_scripts(Linker &linker, Block &block, size_t block_id)
{
    FVM_AVM2Movie &movie = linker.movie;
    const FVM_AVM2BlockSource &abc = block.source;
    size_t cursor = abc.layout.scripts;
    const size_t end = block.first_entry + block.scripts.size();
    for (size_t i = 0; i < block.scripts.size(); ++i)
    {
        unsigned long initializer, count;
        size_t traits;
        if (fvm_abc_read_script(abc.data, abc.size, abc.layout.method_count, cursor, initializer, &count, &traits) != FVM_OK ||
            block.signatures[initializer].parameters ||
            (block.signatures[initializer].flags & FVM_ABC_METHOD_ARGUMENTS))
        {
            return FVM_INVALID_ARGUMENT;
        }
        ScriptLink &script = block.scripts[i];
        script.entry = movie.entries.size();
        const size_t method = block.base + initializer;
        const FVM_Result declared = declare_initializer(movie, method, script.entry);
        if (declared != FVM_OK)
        {
            return declared;
        }
        const size_t first_slot = movie.slots.size();
        const FVM_Result bound = read_script_traits(linker, block, script, traits, count);
        if (bound != FVM_OK)
        {
            return bound;
        }
        Entry entry;
        entry.frame = abc.frame;
        entry.block = block_id;
        entry.visible = end;
        entry.method = method;
        entry.slots = first_slot;
        entry.slot_count = movie.slots.size() - first_slot;
        entry.eager = !abc.lazy && i + 1 == block.scripts.size();
        if (sizeof(Entry) > linker.limit - plan_size(movie))
        {
            return FVM_OUT_OF_MEMORY;
        }
        movie.entries.push_back(entry);
    }
    for (size_t i = 0; i < block.class_names.size(); ++i)
    {
        const Class &klass = movie.classes[block.first_class + i];
        if (klass.entry < block.first_entry || klass.entry >= end)
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    for (size_t i = block.base; i < block.base + block.bodies.size(); ++i)
    {
        Method &method = movie.methods[i];
        if (method.klass != FVM_AVM2_NO_CLASS)
        {
            method.entry = movie.classes[method.klass].entry;
        }
    }
    return FVM_OK;
}


/* EN: Index one copied block and account for all temporary tables it retains.
 * RU: Индексировать скопированный блок и учесть память его временных таблиц. */
FVM_Result declare_block(Linker &linker, const FVM_AVM2BlockSource &abc, size_t block_id)
{
    FVM_AVM2Movie &movie = linker.movie;
    const FVM_ABCLayout &layout = abc.layout;
    if (!layout.script_count)
    {
        return FVM_UNSUPPORTED;
    }
    if (layout.body_count > layout.method_count)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const size_t method_width = sizeof(FVM_ABCBody) + sizeof(FVM_ABCMethod) + sizeof(Method) +
        sizeof(size_t) + sizeof(unsigned char);
    const size_t retained = plan_size(movie);
    if (retained > linker.limit || layout.method_count > (linker.limit - retained) / method_width ||
        !linker.charge(layout.method_count * (method_width - sizeof(Method))) ||
        layout.script_count > (linker.limit - retained) / sizeof(ScriptLink) ||
        !linker.charge(layout.script_count * sizeof(ScriptLink)) ||
        !linker.charge(sizeof(Block)) ||
        layout.method_count > (linker.limit - retained) / sizeof(Method))
    {
        return FVM_OUT_OF_MEMORY;
    }
    linker.blocks[block_id] = new Block(abc, movie.methods.size(), movie.entries.size(), movie.classes.size());
    Block &block = *linker.blocks[block_id];
    movie.methods.resize(block.base + layout.method_count);
    size_t available = linker.limit - plan_size(movie);
    const size_t initial = available;
    FVM_Result result = read_constants(abc.data, abc.size, layout, available, block.constants);
    if (result != FVM_OK)
    {
        return result;
    }
    linker.limit -= initial - available;
    if (movie.swf_version < FVM_SWF_VERSION_10)
    {
        const Names &names = block.constants.names;
        for (size_t i = 1; i < names.values.size(); ++i)
        {
            if (names.values[i].generic_base || vector_class_id(names.values[i].native) ||
                names.values[i].native == NativeProjection || names.values[i].native == NativeUtils3D ||
                names.values[i].native == NativeVector3D || names.values[i].native == NativeMatrix3D ||
                names.values[i].native == NativeOrientation3D)
            {
                return FVM_UNSUPPORTED;
            }
        }
    }
    bind_vector_names(block.constants.names);
    result = link_packages(linker, block);
    if (result != FVM_OK)
    {
        return result;
    }
    size_t methods = layout.methods;
    size_t at = layout.bodies;
    for (size_t i = 0; i < block.signatures.size(); ++i)
    {
        if (fvm_abc_read_method(abc.data, abc.size, methods, block.signatures[i]) != FVM_OK)
        {
            return FVM_INVALID_ARGUMENT;
        }
        movie.methods[block.base + i].entry = FVM_AVM2_NO_ENTRY;
        movie.methods[block.base + i].klass = FVM_AVM2_NO_CLASS;
        movie.methods[block.base + i].enclosing = FVM_AVM2_NO_METHOD;
    }
    for (size_t i = 0; i < layout.body_count; ++i)
    {
        FVM_ABCBody body;
        if (fvm_abc_read_body(abc.data, abc.size, layout.method_count, at, body) != FVM_OK || block.bodies[body.method].code)
        {
            return FVM_INVALID_ARGUMENT;
        }
        block.bodies[body.method] = body;
    }
    if (layout.class_count)
    {
        result = read_classes(linker, block);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return declare_scripts(linker, block, block_id);
}


/* EN: Seed the worklist with entry points, then verify callees in their declaring blocks.
 * RU: Поместить точки входа в очередь и проверять вызываемые методы в их блоках. */
FVM_Result verify_scripts(Linker &linker)
{
    FVM_AVM2Movie &movie = linker.movie;
    linker.queued.resize(movie.methods.size());
    linker.pending.reserve(movie.methods.size());
    for (size_t i = 0; i < movie.entries.size(); ++i)
    {
        linker.enqueue(movie.entries[i].method, i);
    }
    for (size_t i = 0; i < linker.blocks.size(); ++i)
    {
        Block &block = *linker.blocks[i];
        const fvm_detail::map<TraitKey, Property> &traits = block.traits;
        for (fvm_detail::map<TraitKey, Property>::const_iterator trait = traits.begin(); trait != traits.end(); ++trait)
        {
            if (trait->second.binding == MethodBinding)
            {
                linker.enqueue(trait->second.target, trait->second.entry);
            }
        }
        for (size_t j = 0; j < block.bodies.size(); ++j)
        {
            const size_t index = block.base + j;
            const Method &method = movie.methods[index];
            const Class *klass = method.klass == FVM_AVM2_NO_CLASS ? 0 : &movie.classes[method.klass];
            if (klass && klass->interface_type && index != klass->static_init)
            {
                if (block.bodies[j].code)
                {
                    return FVM_INVALID_ARGUMENT;
                }
                const FVM_Result result = prepare_signature(block, linker, j);
                if (result != FVM_OK)
                {
                    return result;
                }
                if (index == klass->instance_init && method.result != AnyType && method.result != VoidType)
                {
                    return FVM_INVALID_ARGUMENT;
                }
            }
            else if (!block.bodies[j].code)
            {
                return FVM_INVALID_ARGUMENT;
            }
            else if (klass)
            {
                linker.enqueue(index, method.entry);
            }
        }
    }
    for (size_t i = 0; i < linker.pending.size(); ++i)
    {
        const size_t method = linker.pending[i];
        const Entry &owner = movie.entries[movie.methods[method].entry];
        Block &block = *linker.blocks[owner.block];
        const size_t relative = method - block.base;
        FVM_Result result = prepare_signature(block, linker, relative);
        if (result == FVM_OK)
        {
            result = fvm_avm2_compile(linker, block, relative);
        }
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return FVM_OK;
}


/* EN: Save local QName bindings for late lookup. Transfer exports after
 * verification, when the linker no longer needs its temporary map.
 * RU: Сохранить локальные QName для динамического поиска. После верификации
 * передать таблицу экспорта, когда линкеру больше не нужна её временная копия. */
FVM_Result retain_script_traits(Linker &linker)
{
    FVM_AVM2Movie &movie = linker.movie;
    typedef fvm_detail::map<ScriptTraitKey, Property> LocalTraits;
    for (size_t i = 0; i < linker.blocks.size(); ++i)
    {
        const Block &block = *linker.blocks[i];
        const fvm_detail::map<TraitKey, Property> &traits = block.traits;
        const size_t retained = plan_size(movie);
        if (retained > linker.limit || traits.size() > (linker.limit - retained) / sizeof(LocalTraits::entry))
        {
            return FVM_OUT_OF_MEMORY;
        }
        for (fvm_detail::map<TraitKey, Property>::const_iterator j = traits.begin(); j != traits.end(); ++j)
        {
            const size_t space = block.constants.names.spaces[j->first.space].id;
            const ScriptTraitKey key = {i, {space, j->first.text, j->first.length}};
            movie.script_traits[key] = j->second;
        }
    }
    movie.exported_traits.swap(linker.exports);
    return FVM_OK;
}
}
}


/* EN/RU: See initializer.hpp. / См. initializer.hpp. */
FVM_Result fvm_avm2_prepare(FVM_AVM2Movie &movie, const fvm_detail::vector<FVM_AVM2BlockSource> &sources,
                           const fvm_detail::vector<FVM_AVM2SymbolSource> &symbols, size_t limit, FVM_Object *scope)
{
    size_t copied = 0;
    for (size_t i = 0; i < sources.size(); ++i)
    {
        if (sources[i].size > limit - copied)
        {
            return FVM_OUT_OF_MEMORY;
        }
        copied += sources[i].size;
    }
    limit -= copied;
    if (sources.size() > limit / (sizeof(fvm_avm2::Block *) + sizeof(FVM_AVM2BlockImage)))
    {
        return FVM_OUT_OF_MEMORY;
    }
    movie.abc_bytes.resize(copied);
    movie.abc_blocks.reserve(sources.size());
    fvm_avm2::Linker linker(movie, limit - sources.size() * sizeof(fvm_avm2::Block *), scope);
    linker.blocks.resize(sources.size());
    size_t offset = 0;
    for (size_t i = 0; i < sources.size(); ++i)
    {
        FVM_AVM2BlockSource abc = sources[i];
        const FVM_AVM2BlockImage image = {abc.size, abc.frame, abc.lazy};
        movie.abc_blocks.push_back(image);
        unsigned char *destination = movie.abc_bytes.begin() + offset;
        std::memcpy(destination, abc.data, abc.size);
        abc.data = destination;
        const FVM_Result result = fvm_avm2::declare_block(linker, abc, i);
        if (result != FVM_OK)
        {
            return result;
        }
        offset += abc.size;
    }
    FVM_Result result = fvm_avm2::link_classes(linker);
    if (result == FVM_OK)
    {
        result = fvm_avm2::link_symbols(linker, symbols);
    }
    if (result == FVM_OK)
    {
        result = fvm_avm2::verify_scripts(linker);
    }
    return result == FVM_OK ? fvm_avm2::retain_script_traits(linker) : result;
}
