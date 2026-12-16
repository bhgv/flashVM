/* Copyright (c) 2026 bhgv
 * EN: Index display-backed ABC classes, instance traits and SWF character bindings.
 * RU: Индексировать классы сцены ABC, члены экземпляров и привязки символов SWF.
 */
#include "proxy.hpp"
#include "amf_contracts.hpp"
#include "prepare.hpp"
#include "external_classes.hpp"
#include "foreign_interfaces.hpp"
#include "reader.hpp"
#include <cstring>

namespace fvm_avm2
{
namespace
{


/* EN: Reserve a method for one class. The script owner is assigned after reading script traits.
 * RU: Закрепить метод за классом. Скрипт-владелец назначается после чтения членов скрипта. */
FVM_Result own_method(FVM_AVM2Movie &movie, size_t index, size_t klass)
{
    Method &method = movie.methods[index];
    if (method.klass != FVM_AVM2_NO_CLASS)
    {
        return FVM_INVALID_ARGUMENT;
    }
    method.klass = klass;
    return FVM_OK;
}


/* EN: Build a public dotted name for a class definition that SymbolClass may reference.
 * RU: Построить публичное имя класса с точками, доступное для ссылок SymbolClass. */
FVM_Result index_class(Linker &linker, const Block &block, size_t index, const Name &name)
{
    const Namespace &space = block.constants.names.spaces[name.space];
    Class &klass = linker.movie.classes[index];
    klass.public_name = space.kind == FVM_ABC_PACKAGE_NS || name.public_member;
    if (space.uri)
    {
        klass.package = block.constants.strings[space.uri];
    }
    else
    {
        fvm_value_string(&klass.package, "");
    }
    if (!klass.public_name)
    {
        return FVM_OK;
    }
    const FVM_Value &text = block.constants.strings[name.text];
    const FVM_Value *uri = &klass.package;
    const size_t local = fvm_value_string_size(&text);
    const size_t prefix = fvm_value_string_size(uri);
    if (!local || std::memchr(text.string, 0, local) || (prefix && std::memchr(uri->string, 0, prefix)))
    {
        return FVM_INVALID_ARGUMENT;
    }
    typedef fvm_detail::map<fvm_detail::string, size_t> Classes;
    const size_t length = prefix + (prefix ? 1 : 0) + local;
    if (!linker.charge(sizeof(Classes::entry)) || length >= linker.limit || !linker.charge(length + 1))
    {
        return FVM_OUT_OF_MEMORY;
    }
    fvm_detail::vector<char> spelling(length);
    if (prefix)
    {
        std::memcpy(spelling.begin(), uri->string, prefix);
        spelling[prefix] = '.';
    }
    std::memcpy(spelling.begin() + length - local, text.string, local);
    const fvm_detail::string key(spelling.begin(), length);
    if (linker.class_names.find(key) != linker.class_names.end())
    {
        return FVM_INVALID_ARGUMENT;
    }
    linker.class_names[key] = index;
    return FVM_OK;
}


/* EN: Validate a paired class declaration and reserve its constructor and static initializer.
 * RU: Проверить парное объявление класса и закрепить конструктор и статический инициализатор. */
FVM_Result read_class(Linker &linker, Block &block, size_t index, const FVM_ABCInstance &instance,
                      const FVM_ABCClass &statics)
{
    const unsigned long initializer = statics.initializer;
    const Names &names = block.constants.names;
    const unsigned int flags = FVM_ABC_INSTANCE_SEALED | FVM_ABC_INSTANCE_FINAL |
        FVM_ABC_INSTANCE_INTERFACE | FVM_ABC_INSTANCE_PROTECTED;
    const bool interface_type = (instance.flags & FVM_ABC_INSTANCE_INTERFACE) != 0;
    if (!instance.name || instance.name >= names.values.size() ||
        instance.base >= names.values.size() || (instance.flags & ~flags) ||
        (interface_type ? instance.base != 0 : instance.base == 0) ||
        (interface_type && (instance.flags & (FVM_ABC_INSTANCE_FINAL | FVM_ABC_INSTANCE_PROTECTED))) ||
        ((instance.flags & FVM_ABC_INSTANCE_PROTECTED) && (!instance.protected_ns ||
            instance.protected_ns >= names.spaces.size() ||
            names.spaces[instance.protected_ns].kind != FVM_ABC_PROTECTED_NS)) || initializer == instance.initializer)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const Name &name = names.values[instance.name];
    const Name &base = names.values[instance.base];
    if (!name.qualified || !name.text)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if ((!interface_type && (!base.qualified || !base.text)) || (interface_type && statics.trait_count) ||
        block.signatures[initializer].parameters || (block.signatures[initializer].flags & FVM_ABC_METHOD_ARGUMENTS) ||
        (interface_type && (block.signatures[instance.initializer].parameters ||
                            (block.signatures[instance.initializer].flags & FVM_ABC_METHOD_ARGUMENTS))))
    {
        return FVM_UNSUPPORTED;
    }
    Class &klass = linker.movie.classes[index];
    klass.name = block.constants.strings[name.text];
    klass.entry = FVM_AVM2_NO_ENTRY;
    klass.hierarchy_depth = 0;
    klass.amf_interfaces = 0;
    klass.linking = false;
    klass.symbol = klass.symbol_frame = 0;
    klass.symbol_blocks = 0;
    klass.static_init = block.base + initializer;
    klass.instance_init = block.base + instance.initializer;
    klass.base_class = FVM_AVM2_NO_CLASS;
    klass.external_base.movie = 0;
    klass.external_base.index = FVM_AVM2_NO_CLASS;
    klass.base = interface_type ? NoNative : base.native;
    klass.interface_type = interface_type;
    klass.sealed = (instance.flags & FVM_ABC_INSTANCE_SEALED) != 0;
    klass.final_class = (instance.flags & FVM_ABC_INSTANCE_FINAL) != 0;
    klass.protected_namespace = instance.flags & FVM_ABC_INSTANCE_PROTECTED ?
        names.spaces[instance.protected_ns].id : 0;
    if (own_method(linker.movie, klass.static_init, index) != FVM_OK ||
        own_method(linker.movie, klass.instance_init, index) != FVM_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    block.class_names.push_back(instance.name);
    linker.movie.methods[klass.static_init].static_member = true;
    block.instances.push_back(instance);
    block.class_records.push_back(statics);
    if (klass.protected_namespace)
    {
        if (linker.movie.protected_spaces.find(klass.protected_namespace) != linker.movie.protected_spaces.end())
        {
            return FVM_INVALID_ARGUMENT;
        }
        const size_t retained = plan_size(linker.movie);
        if (retained > linker.limit || sizeof(fvm_detail::map<size_t, size_t>::entry) > linker.limit - retained)
        {
            return FVM_OUT_OF_MEMORY;
        }
        linker.movie.protected_spaces[klass.protected_namespace] = index;
    }
    return index_class(linker, block, index, name);
}


/* EN: Link one class recursively from its base, rejecting cycles and invalid final inheritance.
 * RU: Связать класс начиная с базы, отклоняя циклы и наследование от final. */
FVM_Result link_class(Linker &linker, size_t index, unsigned int distance)
{
    Class &klass = linker.movie.classes[index];
    if (klass.linking)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (distance >= FVM_AVM2_CLASS_DEPTH)
    {
        return FVM_UNSUPPORTED;
    }
    if (klass.hierarchy_depth)
    {
        return klass.hierarchy_depth <= FVM_AVM2_CLASS_DEPTH - distance ? FVM_OK : FVM_UNSUPPORTED;
    }
    klass.linking = true;
    Block &block = *linker.blocks[linker.movie.entries[klass.entry].block];
    const FVM_ABCInstance &declared = block.instances[index - block.first_class];
    FVM_Result result = FVM_OK;
    if (!klass.interface_type)
    {
        result = class_definition(linker, block, declared.base, klass.base_class);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    unsigned int hierarchy_depth = 1;
    if (klass.base_class != FVM_AVM2_NO_CLASS)
    {
        const Class &base = linker.movie.classes[klass.base_class];
        if (base.final_class || base.interface_type)
        {
            return FVM_INVALID_ARGUMENT;
        }
        result = link_class(linker, klass.base_class, distance + 1);
        if (result != FVM_OK)
        {
            return result;
        }
        hierarchy_depth += base.hierarchy_depth;
        klass.base = base.base;
        klass.amf_interfaces = base.amf_interfaces;
        result = inherit_interfaces(linker, klass, klass.base_class, false);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    else if (!klass.interface_type && klass.base == NoNative)
    {
        result = link_external_base(linker, block, declared.base, klass);
        if (result != FVM_OK)
        {
            return result;
        }
        const Class &base = klass.external_base.movie->classes[klass.external_base.index];
        if (base.hierarchy_depth >= FVM_AVM2_CLASS_DEPTH - distance)
        {
            return FVM_UNSUPPORTED;
        }
        hierarchy_depth += base.hierarchy_depth;
        klass.base = base.base;
        klass.amf_interfaces = base.amf_interfaces;
        linker.movie.external_bases = true;
        result = inherit_foreign_interfaces(linker, klass, klass.external_base, false);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    if (!klass.interface_type && !ordinary_base(klass.base) && klass.base != NativeShape && klass.base != NativeSprite &&
        klass.base != NativeMovieClip && klass.base != NativeSimpleButton && klass.base != NativeFont)
    {
        return FVM_UNSUPPORTED;
    }
    FVM_ABCReader names(block.source.data, block.source.size, declared.interface_names);
    for (unsigned long i = 0; i < declared.interfaces; ++i)
    {
        unsigned long ref;
        if (!names.number(ref) || !ref || ref >= block.constants.names.values.size() ||
            !block.constants.names.values[ref].text)
        {
            return FVM_INVALID_ARGUMENT;
        }
        size_t parent;
        result = class_definition(linker, block, ref, parent);
        if (result != FVM_OK)
        {
            return result;
        }
        const FVM_AVM2Movie &movie = linker.movie;
        const unsigned int amf = amf_contract(block.constants.names.values[ref].native);
        if (parent == FVM_AVM2_NO_CLASS && amf)
        {
            klass.amf_interfaces |= amf;
            continue;
        }
        if (parent == FVM_AVM2_NO_CLASS)
        {
            ExternalBase imported = {0, FVM_AVM2_NO_CLASS};
            result = resolve_external_definition(linker, block, ref, imported);
            if (result != FVM_OK)
            {
                return result == FVM_NOT_FOUND ? FVM_INVALID_ARGUMENT : result;
            }
            const Class &contract = imported.movie->classes[imported.index];
            if (!contract.interface_type)
            {
                return FVM_INVALID_ARGUMENT;
            }
            if (contract.hierarchy_depth >= FVM_AVM2_CLASS_DEPTH - distance)
            {
                return FVM_UNSUPPORTED;
            }
            result = inherit_foreign_interfaces(linker, klass, imported, true);
            if (result != FVM_OK)
            {
                return result;
            }
            klass.amf_interfaces |= contract.amf_interfaces;
            const unsigned int branch = 1 + contract.hierarchy_depth;
            if (branch > hierarchy_depth)
            {
                hierarchy_depth = branch;
            }
            continue;
        }
        if (!movie.classes[parent].interface_type ||
            movie.entries[movie.classes[parent].entry].frame > movie.entries[klass.entry].frame)
        {
            return FVM_INVALID_ARGUMENT;
        }
        result = link_class(linker, parent, distance + 1);
        if (result == FVM_OK)
        {
            klass.amf_interfaces |= movie.classes[parent].amf_interfaces;
            result = inherit_interfaces(linker, klass, parent, true);
        }
        if (result != FVM_OK)
        {
            return result;
        }
        const unsigned int branch = 1 + movie.classes[parent].hierarchy_depth;
        if (branch > hierarchy_depth)
        {
            hierarchy_depth = branch;
        }
    }
    const FVM_ABCClass &statics = block.class_records[index - block.first_class];
    ScriptLink &script = block.scripts[klass.entry - block.first_entry];
    result = link_members(linker, block, script, index, declared.traits, declared.trait_count, false);
    if (result == FVM_OK)
    {
        result = link_members(linker, block, script, index, statics.traits, statics.trait_count, true);
    }
    if (result == FVM_OK && !klass.interface_type)
    {
        result = bind_amf_contracts(linker, index);
        if (result == FVM_OK)
        {
            result = bind_interfaces(linker, index);
        }
        if (result == FVM_OK)
        {
            result = bind_foreign_interfaces(linker, index);
        }
    }
    if (result == FVM_OK)
    {
        klass.hierarchy_depth = hierarchy_depth;
        klass.linking = false;
    }
    return result;
}
}


/* EN/RU: See prepare.hpp. / См. prepare.hpp. */
FVM_Result read_classes(Linker &linker, Block &block)
{
    const FVM_AVM2BlockSource &abc = block.source;
    const size_t count = abc.layout.class_count;
    const size_t retained = plan_size(linker.movie);
    const size_t temporary = sizeof(FVM_ABCInstance) + sizeof(FVM_ABCClass) + sizeof(unsigned long);
    if (retained > linker.limit || count > (linker.limit - retained) / (sizeof(Class) + temporary) ||
        !linker.charge(count * temporary))
    {
        return FVM_OUT_OF_MEMORY;
    }
    linker.movie.classes.resize(block.first_class + count);
    size_t instance_offset = abc.layout.instances;
    size_t class_offset = abc.layout.classes;
    for (size_t i = 0; i < count; ++i)
    {
        FVM_ABCInstance instance;
        FVM_ABCClass statics;
        if (fvm_abc_read_instance(abc.data, abc.size, instance_offset, instance) != FVM_OK ||
            fvm_abc_read_class(abc.data, abc.size, class_offset, statics) != FVM_OK)
        {
            return FVM_INVALID_ARGUMENT;
        }
        const FVM_Result result = read_class(linker, block, block.first_class + i, instance, statics);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return FVM_OK;
}


/* EN/RU: See prepare.hpp. / См. prepare.hpp. */
FVM_Result link_classes(Linker &linker)
{
    for (size_t i = 0; i < linker.movie.classes.size(); ++i)
    {
        const FVM_Result result = link_class(linker, i, 0);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    for (size_t i = 0; i < linker.movie.entries.size(); ++i)
    {
        const Entry &entry = linker.movie.entries[i];
        Block &block = *linker.blocks[entry.block];
        ScriptLink &script = block.scripts[i - block.first_entry];
        for (size_t slot = 0; slot < entry.slot_count; ++slot)
        {
            const FVM_Result result = resolve_slot_type(linker, block, script, linker.movie.slots[entry.slots + slot], 0);
            if (result != FVM_OK)
            {
                return result;
            }
        }
    }
    return FVM_OK;
}


/* EN/RU: See prepare.hpp. / См. prepare.hpp. */
FVM_Result link_symbols(Linker &linker, const fvm_detail::vector<FVM_AVM2SymbolSource> &symbols)
{
    FVM_AVM2Movie &movie = linker.movie;
    for (size_t i = 0; i < symbols.size(); ++i)
    {
        const FVM_AVM2SymbolSource &symbol = symbols[i];
        const fvm_detail::map<fvm_detail::string, size_t>::const_iterator match = linker.class_names.find(symbol.name);
        if (match == linker.class_names.end())
        {
            return FVM_INVALID_ARGUMENT;
        }
        Class &klass = movie.classes[match->second];
        const bool imported = symbol.kind == FVM_AVM2_IMPORTED_SYMBOL;
        const bool compatible = ((imported || symbol.kind == FVM_AVM2_BUTTON_SYMBOL) && klass.base == NativeSimpleButton) ||
            ((imported || symbol.kind == FVM_AVM2_FONT_SYMBOL) && klass.base == NativeFont) ||
            ((imported || symbol.kind == FVM_AVM2_SPRITE_SYMBOL) &&
             (klass.base == NativeSprite || klass.base == NativeMovieClip));
        if (klass.symbol_frame || movie.symbols.find(symbol.id) != movie.symbols.end() || !compatible)
        {
            return FVM_INVALID_ARGUMENT;
        }
        for (size_t parent = match->second; parent != FVM_AVM2_NO_CLASS; parent = movie.classes[parent].base_class)
        {
            if (movie.entries[movie.classes[parent].entry].block >= symbol.blocks)
            {
                return FVM_INVALID_ARGUMENT;
            }
        }
        if (!symbol.id && symbol.frame != 1)
        {
            return FVM_UNSUPPORTED;
        }
        const Block &block = *linker.blocks[movie.entries[klass.entry].block];
        const FVM_ABCMethod &constructor = block.signatures[klass.instance_init - block.base];
        if (constructor.parameters != constructor.optional)
        {
            return FVM_UNSUPPORTED;
        }
        const size_t retained = plan_size(movie);
        if (retained > linker.limit || sizeof(fvm_detail::map<unsigned long, size_t>::entry) > linker.limit - retained)
        {
            return FVM_OUT_OF_MEMORY;
        }
        klass.symbol = symbol.id;
        klass.symbol_frame = symbol.frame;
        klass.symbol_blocks = symbol.blocks;
        movie.symbols[symbol.id] = match->second;
        if (!symbol.id)
        {
            movie.document_class = match->second;
        }
    }
    return FVM_OK;
}
}
