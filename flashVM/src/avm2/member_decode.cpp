/* Copyright (c) 2026 bhgv
 * EN: Resolve static ABC member references and the operand shape of calls.
 * RU: Разрешать статические ссылки ABC на члены и форму операндов вызова.
 */
#include "proxy.hpp"
#include "instruction_decode.hpp"
#include "class_layout.hpp"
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
    if (block.constants.names.values[name].late_member)
    {
        switch (record.op.opcode)
        {
        case GetProperty:
            record.op.opcode = GetPublicLate;
            record.pops = 2;
            record.pushes = 1;
            return FVM_OK;
        case SetProperty:
        case InitProperty:
            record.op.opcode = SetPublicLate;
            record.pops = 3;
            return FVM_OK;
        case DeleteProperty:
            record.op.opcode = DeletePublicLate;
            record.pops = 2;
            record.pushes = 1;
            return FVM_OK;
        case CallProperty:
        case CallPropVoid:
        {
            const bool discard = record.op.opcode == CallPropVoid;
            const FVM_Result result = decode_arguments(reader, body, record);
            if (result != FVM_OK || record.pops >= body.max_stack)
            {
                return result == FVM_OK ? FVM_INVALID_ARGUMENT : result;
            }
            record.op.opcode = discard ? CallPublicLateVoid : CallPublicLate;
            ++record.pops;
            return FVM_OK;
        }
        default:
            return FVM_UNSUPPORTED;
        }
    }
    const FVM_Result result = link_property(linker, block, script, name, record.op.index, temporary);
    if (result != FVM_OK)
    {
        return result;
    }
    const FVM_AVM2Movie &movie = linker.movie;
    const Property &binding = movie.properties[record.op.index];
    const Opcode opcode = record.op.opcode;
    const bool xml_update = binding.xml_attribute && (opcode == SetProperty || opcode == InitProperty || opcode == DeleteProperty);
    const bool lexical = opcode == FindProperty || opcode == FindPropStrict || opcode == GetLex;
    if ((binding.xml_only && opcode != GetProperty && opcode != GetDescendants && !xml_update && !lexical) ||
        (opcode == GetDescendants && binding.member.type != FVM_VALUE_STRING))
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
                (binding.binding == NoBinding && binding.native == NoNative))
            {
                return FVM_UNSUPPORTED;
            }
        }
        else if (opcode != FindProperty && binding.binding == NoBinding && binding.native == NoNative &&
                 !body.trait_count && !body.exception_count && method.enclosing == FVM_AVM2_NO_METHOD)
        {
            if (klass == FVM_AVM2_NO_CLASS)
            {
                if (binding.member.type != FVM_VALUE_STRING)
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
            if (!member && (method.static_member || (!dynamic && (ordinary_base(owner.base) ||
                (!has_display_property(0, binding.member, owner.base == NativeMovieClip) && !has_display_method(0, binding.member))))))
            {
                if (binding.member.type != FVM_VALUE_STRING)
                {
                    return FVM_UNSUPPORTED;
                }
                record.needs_with = true;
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
