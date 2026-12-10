/* Copyright (c) 2026 bhgv
 * EN: Index display-backed ABC classes, instance traits and SWF character bindings.
 * RU: Индексировать классы сцены ABC, члены экземпляров и привязки символов SWF.
 */
#include "prepare.hpp"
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
    if (space.kind != FVM_ABC_PACKAGE_NS && !name.public_member)
    {
        return FVM_OK;
    }
    const FVM_Value &text = block.constants.strings[name.text];
    const FVM_Value *uri = space.uri ? &block.constants.strings[space.uri] : 0;
    const size_t local = fvm_value_string_size(&text);
    const size_t prefix = uri ? fvm_value_string_size(uri) : 0;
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


/* EN: Add a typed field or verified method reference, retaining its exact QName.
 * RU: Добавить типизированное поле или ссылку на метод с точным QName. */
FVM_Result read_member(Linker &linker, const Block &block, size_t klass_index, const FVM_ABCTrait &trait,
                       fvm_detail::vector<unsigned long> &automatic)
{
    const Names &names = block.constants.names;
    if (!trait.name || trait.name >= names.values.size())
    {
        return FVM_INVALID_ARGUMENT;
    }
    const Name &name = names.values[trait.name];
    if (!name.qualified || !name.text)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (trait.flags & ~(FVM_ABC_TRAIT_KIND_MASK | FVM_ABC_TRAIT_METADATA | FVM_ABC_TRAIT_FINAL))
    {
        return FVM_UNSUPPORTED;
    }
    const FVM_Value &text = block.constants.strings[name.text];
    const TraitKey key = {names.spaces[name.space].id, text.string, fvm_value_string_size(&text)};
    if (key.length >= linker.lookup_budget)
    {
        return FVM_OUT_OF_MEMORY;
    }
    linker.lookup_budget -= key.length + 1;
    Class &klass = linker.movie.classes[klass_index];
    if (!key.length || klass.members.find(key) != klass.members.end())
    {
        return FVM_INVALID_ARGUMENT;
    }
    const unsigned int kind = trait.flags & FVM_ABC_TRAIT_KIND_MASK;
    InstanceMember member;
    if (kind == FVM_ABC_TRAIT_SLOT || kind == FVM_ABC_TRAIT_CONST)
    {
        Slot slot;
        const FVM_Result result = read_slot(block.constants, trait, slot);
        if (result != FVM_OK)
        {
            return result;
        }
        if (trait.id && klass.slot_ids.find(trait.id) != klass.slot_ids.end())
        {
            return FVM_INVALID_ARGUMENT;
        }
        member.binding = SlotBinding;
        member.target = klass.fields.size();
        klass.fields.push_back(slot);
        if (trait.id)
        {
            klass.slot_ids[trait.id] = member.target;
        }
        else
        {
            automatic.push_back(static_cast<unsigned long>(member.target));
        }
    }
    else if (kind == FVM_ABC_TRAIT_METHOD)
    {
        if (trait.target >= block.signatures.size())
        {
            return FVM_INVALID_ARGUMENT;
        }
        member.binding = MethodBinding;
        member.target = block.base + trait.target;
        const FVM_Result result = own_method(linker.movie, member.target, klass_index);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    else
    {
        return FVM_UNSUPPORTED;
    }
    klass.members[key] = member;
    return FVM_OK;
}


/* EN: Retain the verified instance traits and finish explicit and automatic slot numbering.
 * RU: Сохранить члены экземпляра и завершить явную и автоматическую нумерацию слотов. */
FVM_Result read_members(Linker &linker, const Block &block, size_t index, const FVM_ABCInstance &instance)
{
    const size_t width = sizeof(Slot) + sizeof(fvm_detail::map<TraitKey, InstanceMember>::entry) +
        sizeof(fvm_detail::map<unsigned long, size_t>::entry) + sizeof(unsigned long);
    const size_t retained = plan_size(linker.movie);
    if (retained > linker.limit || instance.trait_count > (linker.limit - retained) / width)
    {
        return FVM_OUT_OF_MEMORY;
    }
    linker.movie.class_bytes += instance.trait_count * width;
    fvm_detail::vector<unsigned long> automatic;
    size_t cursor = instance.traits;
    for (unsigned long i = 0; i < instance.trait_count; ++i)
    {
        FVM_ABCTrait trait;
        FVM_Result result = fvm_abc_read_trait(block.source.data, block.source.size, cursor, trait);
        if (result == FVM_OK)
        {
            result = read_member(linker, block, index, trait, automatic);
        }
        if (result != FVM_OK)
        {
            return result;
        }
    }
    Class &klass = linker.movie.classes[index];
    unsigned long id = 1;
    for (size_t i = 0; i < automatic.size(); ++i)
    {
        while (klass.slot_ids.find(id) != klass.slot_ids.end())
        {
            ++id;
        }
        klass.slot_ids[id++] = automatic[i];
    }
    return FVM_OK;
}


/* EN: Validate a paired class declaration and reserve its constructor and static initializer.
 * RU: Проверить парное объявление класса и закрепить конструктор и статический инициализатор. */
FVM_Result read_class(Linker &linker, Block &block, size_t index, const FVM_ABCInstance &instance,
                      unsigned long initializer, unsigned long static_traits)
{
    const Names &names = block.constants.names;
    const unsigned int flags = FVM_ABC_INSTANCE_SEALED | FVM_ABC_INSTANCE_FINAL |
        FVM_ABC_INSTANCE_INTERFACE | FVM_ABC_INSTANCE_PROTECTED;
    if (!instance.name || instance.name >= names.values.size() || !instance.base ||
        instance.base >= names.values.size() || (instance.flags & ~flags) ||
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
    if (!base.qualified || (base.native != NativeSprite && base.native != NativeMovieClip) ||
        instance.interfaces || static_traits || (instance.flags & FVM_ABC_INSTANCE_INTERFACE) ||
        block.signatures[initializer].parameters)
    {
        return FVM_UNSUPPORTED;
    }
    Class &klass = linker.movie.classes[index];
    klass.entry = FVM_AVM2_NO_ENTRY;
    klass.static_init = block.base + initializer;
    klass.instance_init = block.base + instance.initializer;
    klass.base = base.native;
    if (own_method(linker.movie, klass.static_init, index) != FVM_OK ||
        own_method(linker.movie, klass.instance_init, index) != FVM_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    block.class_names.push_back(instance.name);
    const FVM_Result result = index_class(linker, block, index, name);
    return result == FVM_OK ? read_members(linker, block, index, instance) : result;
}
}


/* EN/RU: See prepare.hpp. / См. prepare.hpp. */
FVM_Result read_classes(Linker &linker, Block &block)
{
    const FVM_AVM2BlockSource &abc = block.source;
    const size_t count = abc.layout.class_count;
    const size_t retained = plan_size(linker.movie);
    if (retained > linker.limit || count > (linker.limit - retained) / (sizeof(Class) + sizeof(unsigned long)) ||
        !linker.charge(count * sizeof(unsigned long)))
    {
        return FVM_OUT_OF_MEMORY;
    }
    linker.movie.classes.resize(block.first_class + count);
    size_t instance_offset = abc.layout.instances;
    size_t class_offset = abc.layout.classes;
    for (size_t i = 0; i < count; ++i)
    {
        FVM_ABCInstance instance;
        unsigned long initializer, static_traits;
        if (fvm_abc_read_instance(abc.data, abc.size, instance_offset, instance) != FVM_OK ||
            fvm_abc_read_class(abc.data, abc.size, class_offset, initializer, static_traits) != FVM_OK)
        {
            return FVM_INVALID_ARGUMENT;
        }
        const FVM_Result result = read_class(linker, block, block.first_class + i, instance, initializer, static_traits);
        if (result != FVM_OK)
        {
            return result;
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
        if (movie.entries[klass.entry].block >= symbol.blocks || klass.symbol_frame ||
            movie.symbols.find(symbol.id) != movie.symbols.end())
        {
            return FVM_INVALID_ARGUMENT;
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
        movie.symbols[symbol.id] = match->second;
        if (!symbol.id)
        {
            movie.document_class = match->second;
        }
    }
    return FVM_OK;
}
}
