/* Copyright (c) 2026 bhgv
 * EN: Resolve static ABC member references and the operand shape of calls.
 * RU: Разрешать статические ссылки ABC на члены и форму операндов вызова.
 */
#include "proxy.hpp"
#include "instruction_decode.hpp"
#include "array_instance.hpp"
#include "class_layout.hpp"
#include "core_members.hpp"
#include "builtin_version.hpp"
#include "event_members.hpp"
#include "host_bindings.hpp"

namespace fvm_avm2
{


/* EN: Read a call's argument count, including room for its target on the stack.
 * RU: Прочитать число аргументов с учётом цели вызова на стеке. */
FVM_Result decode_arguments(FVM_ABCReader &reader, const FVM_ABCBody &body, Record &record)
{
    unsigned long count;
    const unsigned int extra = record.op.opcode == Call ? 2 : 1;
    if (!reader.number(count) || count > body.max_stack || extra > body.max_stack - count)
    {
        return FVM_INVALID_ARGUMENT;
    }
    record.op.arguments = count;
    record.pops = extra + (unsigned int)count;
    record.pushes = record.op.opcode != CallPropVoid && record.op.opcode != CallSuperVoid &&
        record.op.opcode != ConstructSuper;
    return FVM_OK;
}


namespace
{
/* EN: Reserve one late name with its static XML components and exact linked namespace.
 * RU: Сохранить динамическое имя, его статические части XML и связанное пространство. */
FVM_Result link_late(Linker &linker, const Block &block, ScriptLink &script,
                    unsigned long index, size_t temporary, size_t &target)
{
    const fvm_detail::map<unsigned long, size_t>::const_iterator cached = script.names.find(index);
    if (cached != script.names.end())
    {
        target = cached->second;
        return FVM_OK;
    }
    const Names &names = block.constants.names;
    const Name &name = names.values[index];
    Property binding = Property();
    binding.entry = FVM_AVM2_NO_ENTRY;
    binding.runtime_namespace = name.late_namespace;
    binding.runtime_name = name.late_member;
    binding.runtime_public = name.public_member;
    binding.xml_attribute = binding.xml_name.attribute = name.xml_attribute;
    if (!name.late_member)
    {
        if (name.text)
        {
            binding.xml_name.local = block.constants.strings[name.text];
        }
        else
        {
            fvm_value_string(&binding.xml_name.local, "*");
        }
    }
    const NamespaceSet none = {0, 0, false};
    const NamespaceSet &set = name.late_namespace || name.xml_any_namespace ? none : names.sets[name.space];
    if (name.xml_any_namespace)
    {
        binding.xml_name.uri.type = FVM_VALUE_NULL;
    }
    else if (!name.late_namespace && !set.count)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (set.count == 1 && !name.public_member)
    {
        const Namespace &space = names.spaces[names.namespace_members[set.first]];
        if (space.kind == FVM_ABC_NAMESPACE || space.kind == FVM_ABC_EXPLICIT_NS ||
            space.kind == FVM_ABC_PACKAGE_NS)
        {
            binding.xml_name.uri = space.uri ? block.constants.strings[space.uri] : empty_xml_uri();
        }
    }
    const size_t retained = plan_size(linker.movie);
    const size_t width = sizeof(Property) + sizeof(fvm_detail::map<unsigned long, size_t>::entry);
    if (retained > linker.limit || temporary > linker.limit - retained ||
        width > linker.limit - retained - temporary ||
        set.count > (linker.limit - retained - temporary - width) / sizeof(TraitKey))
    {
        return FVM_OUT_OF_MEMORY;
    }
    target = linker.movie.properties.size();
    binding.names = linker.movie.member_names.size();
    binding.name_count = set.count;
    binding.xml_count = set.count;
    for (size_t i = 0; i < set.count; ++i)
    {
        const Namespace &space = names.spaces[names.namespace_members[set.first + i]];
        const TraitKey key = {space.id, "", 0};
        linker.movie.member_names.push_back(key);
    }
    linker.movie.properties.push_back(binding);
    script.names[index] = target;
    linker.limit -= sizeof(fvm_detail::map<unsigned long, size_t>::entry);
    return FVM_OK;
}


/* EN: Validate the complete receiver, namespace, name and argument stack layout.
 * RU: Проверить размещение получателя, пространства, имени и аргументов на стеке. */
FVM_Result decode_late(FVM_ABCReader &reader, const FVM_ABCBody &body, Linker &linker,
                      const Block &block, ScriptLink &script, unsigned long index,
                      size_t temporary, Record &record)
{
    const Name &name = block.constants.names.values[index];
    const Opcode opcode = record.op.opcode;
    const bool simple = name.public_member && !name.late_namespace && !name.xml_attribute &&
        block.constants.names.sets[name.space].count == 1;
    record.pops = 1;
    record.pushes = 1;
    switch (opcode)
    {
    case GetProperty:
        record.op.opcode = simple ? GetPublicLate : GetQualifiedLate;
        break;
    case GetSuper:
        record.op.opcode = GetSuperLate;
        break;
    case SetSuper:
    case SetProperty:
    case InitProperty:
        record.op.opcode = opcode == SetSuper ? SetSuperLate : (simple ? SetPublicLate : SetQualifiedLate);
        record.op.arguments = opcode == InitProperty; /* Initialization uses the complete multiname. */
        record.pops = 2;
        record.pushes = 0;
        break;
    case DeleteProperty:
        record.op.opcode = simple ? DeletePublicLate : DeleteQualifiedLate;
        break;
    case FindProperty:
    case FindPropStrict:
        record.op.opcode = opcode == FindProperty ? FindQualifiedLate : FindQualifiedStrictLate;
        record.pops = 0;
        break;
    case GetDescendants:
        record.op.opcode = DescendantsLate;
        break;
    case ConstructProp:
    case CallProperty:
    case CallPropVoid:
    case CallSuper:
    case CallSuperVoid:
    {
        const FVM_Result status = decode_arguments(reader, body, record);
        if (status != FVM_OK)
        {
            return status;
        }
        if (opcode == ConstructProp)
        {
            record.op.opcode = ConstructQualifiedLate;
        }
        else if (opcode == CallPropVoid)
        {
            record.op.opcode = simple ? CallPublicLateVoid : CallQualifiedLateVoid;
        }
        else if (opcode == CallSuper || opcode == CallSuperVoid)
        {
            record.op.opcode = opcode == CallSuper ? CallSuperLate : CallSuperLateVoid;
        }
        else
        {
            record.op.opcode = simple ? CallPublicLate : CallQualifiedLate;
        }
        break;
    }
    default:
        return FVM_UNSUPPORTED;
    }
    const unsigned int extra = static_cast<unsigned int>(name.late_member) + static_cast<unsigned int>(name.late_namespace);
    if (record.pops > body.max_stack || extra > body.max_stack - record.pops)
    {
        return FVM_INVALID_ARGUMENT;
    }
    record.pops += extra;
    if (record.op.opcode >= GetQualifiedLate)
    {
        return link_late(linker, block, script, index, temporary, record.op.index);
    }
    return FVM_OK;
}
}

/* EN: Resolve a static property or verify a public runtime key on the stack.
 * RU: Разрешить имя статического свойства либо проверить публичный ключ на стеке. */
FVM_Result decode_property(FVM_ABCReader &reader, const FVM_ABCBody &body, Linker &linker, const Block &block,
                    ScriptLink &script, Record &record, size_t temporary)
{
    unsigned long name;
    if (!reader.number(name) || !name || name >= block.constants.names.values.size())
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (block.constants.names.values[name].late_member || block.constants.names.values[name].late_namespace)
    {
        return decode_late(reader, body, linker, block, script, name, temporary, record);
    }
    if (block.constants.names.values[name].generic_base &&
        record.op.opcode != GetLex && record.op.opcode != FindPropStrict &&
        record.op.opcode != FindProperty && record.op.opcode != FindDefinition &&
        record.op.opcode != ConstructProp && record.op.opcode != CallProperty &&
        record.op.opcode != CallPropLex && record.op.opcode != CallPropVoid)
    {
        return FVM_UNSUPPORTED;
    }
    const FVM_Result result = link_property(linker, block, script, name, record.op.index, temporary);
    if (result != FVM_OK)
    {
        return result;
    }
    const FVM_AVM2Movie &movie = linker.movie;
    const Property &binding = movie.properties[record.op.index];
    const Opcode opcode = record.op.opcode;
    const bool xml_update = binding.xml_only && (opcode == SetProperty || opcode == InitProperty || opcode == DeleteProperty);
    const bool lexical = opcode == FindProperty || opcode == FindPropStrict || opcode == GetLex;
    if ((binding.xml_only && opcode != GetProperty && opcode != GetDescendants && !xml_update && !lexical) ||
        (opcode == GetDescendants && binding.xml_name.local.type != FVM_VALUE_STRING))
    {
        return FVM_UNSUPPORTED;
    }
    switch (opcode)
    {
    case FindProperty:
    case FindPropStrict:
    case FindDefinition:
    case GetLex:
    {
        if (binding.xml_only)
        {
            record.needs_with = true;
            record.pushes = 1;
            return FVM_OK;
        }
        const Method &method = movie.methods[block.base + body.method];
        const size_t klass = method.klass;
        if (opcode == FindDefinition)
        {
            if ((binding.binding != NoBinding && !binding.exported) ||
                (binding.binding == NoBinding && binding.native == NoNative && !application_import(binding)))
            {
                return FVM_UNSUPPORTED;
            }
        }
        else if (opcode != FindProperty && binding.binding == NoBinding && binding.native == NoNative &&
                 !application_import(binding) && !body.trait_count && !body.exception_count && method.enclosing == FVM_AVM2_NO_METHOD)
        {
            if (klass == FVM_AVM2_NO_CLASS)
            {
                if (binding.xml_name.local.type != FVM_VALUE_STRING)
                {
                    return FVM_UNSUPPORTED;
                }
                record.needs_with = true;
                record.pushes = 1;
                return FVM_OK;
            }
            const Class &owner = movie.classes[klass];
            const ClassMember *member = 0;
            if (!method.static_member && find_member(movie, klass, klass, binding, AnyMember, member) != FVM_OK)
            {
                return FVM_INVALID_ARGUMENT;
            }
            for (size_t type = klass; !member && type != FVM_AVM2_NO_CLASS; type = movie.classes[type].base_class)
            {
                if (find_member(movie, type, klass, binding, AnyMember, member, true) != FVM_OK)
                {
                    return FVM_INVALID_ARGUMENT;
                }
            }
            const bool dynamic = !owner.sealed && binding.member.type == FVM_VALUE_STRING;
            const bool inherited = !method.static_member && ((owner.base == NativeProxy && proxy_trait(movie, binding)) ||
                (owner.base == NativeArray && array_native_member(core_member_key(movie, binding),
                    native_api_level(movie.swf_version, movie.api_profile))) ||
                event_native_member(owner.base, binding.member));
            if (!member && !inherited && (method.static_member || (!dynamic && (ordinary_base(owner.base) ||
                (!has_display_property(0, binding.member, owner.base == NativeMovieClip, movie.swf_version) && !has_display_method(0, binding.member, movie.swf_version))))))
            {
                if (binding.xml_name.local.type != FVM_VALUE_STRING)
                {
                    return FVM_UNSUPPORTED;
                }
                // EN: A class can capture an authored instance beyond the script global.
                // RU: Класс может захватить авторский экземпляр за пределами глобальной области.
                record.needs_with = body.initial_scope <= 1;
            }
        }
        record.pushes = 1;
        return FVM_OK;
    }
    case DeleteProperty:
    case GetDescendants:
    case GetProperty:
    case GetSuper:
        record.pops = record.pushes = 1;
        return FVM_OK;
    case SetProperty:
    case InitProperty:
    case SetSuper:
        record.pops = 2;
        return FVM_OK;
    default:
        return decode_arguments(reader, body, record);
    }
}
}
