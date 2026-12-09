/* Copyright (c) 2026 bhgv
 * EN: Resolve the root SymbolClass name to a paired ABC class and its initializers.
 * RU: Сопоставить имя корневого SymbolClass с классом ABC и его инициализаторами.
 */
#include "prepare.hpp"
#include "abc_ids.h"
#include <cstring>

namespace fvm_avm2
{
namespace
{


/* EN: Match the SWF package-dot-class spelling against a counted public QName.
 * RU: Сопоставить имя SWF вида пакет.класс с публичным QName с длинами. */
bool matches_document(const Constants &constants, const Name &name, const char *root_name)
{
    if (!name.qualified || !name.text)
    {
        return false;
    }
    const Namespace &space = constants.names.spaces[name.space];
    if (space.kind != FVM_ABC_PACKAGE_NS && !name.public_member)
    {
        return false;
    }
    const FVM_Value &text = constants.strings[name.text];
    const size_t local = fvm_value_string_size(&text);
    const size_t length = std::strlen(root_name);
    if (!local || local > length || std::memcmp(root_name + length - local, text.string, local) != 0)
    {
        return false;
    }
    const size_t prefix = length - local;
    if (!space.uri || name.public_member)
    {
        return prefix == 0;
    }
    const FVM_Value &uri = constants.strings[space.uri];
    return prefix && root_name[prefix - 1] == '.' && fvm_value_string_size(&uri) == prefix - 1 &&
        std::memcmp(root_name, uri.string, prefix - 1) == 0;
}
}


/* EN/RU: See prepare.hpp. / См. prepare.hpp. */
FVM_Result read_document_class(const unsigned char *data, size_t size, const FVM_ABCLayout &layout,
                               const char *root_name, Block &block, DocumentClass &document)
{
    FVM_ABCInstance instance;
    size_t instance_offset = layout.instances;
    size_t class_offset = layout.classes;
    unsigned long initializer, static_traits;
    if (fvm_abc_read_instance(data, size, instance_offset, instance) != FVM_OK ||
        fvm_abc_read_class(data, size, class_offset, initializer, static_traits) != FVM_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const Names &names = block.constants.names;
    const unsigned int flags = FVM_ABC_INSTANCE_SEALED | FVM_ABC_INSTANCE_FINAL |
        FVM_ABC_INSTANCE_INTERFACE | FVM_ABC_INSTANCE_PROTECTED;
    if (!instance.name || instance.name >= names.values.size() || !instance.base ||
        instance.base >= names.values.size() || (instance.flags & ~flags) ||
        ((instance.flags & FVM_ABC_INSTANCE_PROTECTED) && (!instance.protected_ns ||
            instance.protected_ns >= names.spaces.size() ||
            names.spaces[instance.protected_ns].kind != FVM_ABC_PROTECTED_NS)) ||
        initializer == instance.initializer || initializer == block.script_init ||
        instance.initializer == block.script_init)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const Name &base = names.values[instance.base];
    if (!matches_document(block.constants, names.values[instance.name], root_name))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!base.qualified || (base.native != NativeSprite && base.native != NativeMovieClip) ||
        instance.interfaces || instance.trait_count || static_traits ||
        (instance.flags & FVM_ABC_INSTANCE_INTERFACE) || block.signatures[initializer].parameters ||
        block.signatures[instance.initializer].parameters)
    {
        return FVM_UNSUPPORTED;
    }
    block.document_class = true;
    block.class_name = instance.name;
    document.base = base.native;
    document.static_init = block.base + initializer;
    document.instance_init = block.base + instance.initializer;
    document.slot = (size_t)-1;
    block.enqueue(initializer);
    block.enqueue(instance.initializer);
    return FVM_OK;
}
}
