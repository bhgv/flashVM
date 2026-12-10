/* Copyright (c) 2026 bhgv
 * EN: Decode checked ABC instruction operands and classify stack effects.
 * RU: Читать проверенные операнды ABC и определять изменения стеков.
 */
#include "instruction_decode.hpp"
#include "host_bindings.hpp"
#include "class_layout.hpp"

namespace fvm_avm2
{
namespace
{


/* EN: Read a relative S24 branch and retain the target byte offset.
 * RU: Прочитать относительный переход S24 и сохранить смещение цели. */
bool branch(FVM_ABCReader &reader, size_t size, size_t &target)
{
    unsigned int low, middle, high;
    if (!reader.byte(low) || !reader.byte(middle) || !reader.byte(high))
    {
        return false;
    }
    const long raw = (long)low | ((long)middle << 8) | ((long)high << 16);
    const long delta = raw < 0x800000L ? raw : raw - 0x1000000L;
    const long position = (long)reader.offset() + delta;
    if (position < 0 || (size_t)position >= size)
    {
        return false;
    }
    target = (size_t)position;
    return true;
}


/* EN: Read a nonzero constant index in pool and copy its scalar value.
 * RU: Прочитать ненулевой индекс в pool и скопировать скалярное значение. */
bool literal(FVM_ABCReader &reader, const fvm_detail::vector<FVM_Value> &pool, FVM_Value &value)
{
    unsigned long index;
    if (!reader.number(index) || !index || index >= pool.size())
    {
        return false;
    }
    value = pool[index];
    return true;
}


/* EN: Normalize scalar conversion opcodes to one typed instruction.
 * RU: Нормализовать скалярные преобразования в одну типизированную инструкцию. */
void conversion(Record &record)
{
    const Opcode opcode = record.op.opcode;
    record.op.opcode = opcode == ConvertString ? ConvertString : Coerce;
    record.pops = record.pushes = 1;
    switch (opcode)
    {
    case ConvertInt:
    case CoerceInt:
        record.op.index = IntType;
        break;
    case ConvertUInt:
    case CoerceUInt:
        record.op.index = UIntType;
        break;
    case ConvertNumber:
    case CoerceNumber:
        record.op.index = NumberType;
        break;
    case ConvertBoolean:
    case CoerceBoolean:
        record.op.index = BooleanType;
        break;
    case CoerceObject:
        record.op.index = ObjectType;
        break;
    default:
        record.op.index = StringType;
        break;
    }
}


/* EN: Resolve an explicit slot ID inherited from this script's fixed address space.
 * RU: Разрешить номер слота в фиксированном пространстве слотов скрипта. */
FVM_Result slot(FVM_ABCReader &reader, const ScriptLink &script, bool instance_slots, Record &record)
{
    unsigned long slot_id;
    if (!reader.number(slot_id) || !slot_id)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const Opcode opcode = record.op.opcode;
    const bool explicit_receiver = opcode == GetSlot || opcode == SetSlot;
    const fvm_detail::map<unsigned long, size_t>::const_iterator found = script.slot_ids.find(slot_id);
    if (found == script.slot_ids.end() && (!explicit_receiver || !instance_slots))
    {
        return FVM_INVALID_ARGUMENT;
    }
    record.op.arguments = found == script.slot_ids.end() ? FVM_AVM2_NO_SLOT : found->second;
    record.op.index = explicit_receiver ? slot_id : found->second;
    const bool read = opcode == GetSlot || opcode == GetGlobalSlot;
    record.pops = (unsigned int)explicit_receiver + (unsigned int)!read;
    record.pushes = (unsigned int)read;
    return FVM_OK;
}


/* EN: Read a call's argument count, including room for its target on the stack.
 * RU: Прочитать число аргументов с учётом цели вызова на стеке. */
FVM_Result arguments(FVM_ABCReader &reader, const FVM_ABCBody &body, Record &record)
{
    unsigned long count;
    if (!reader.number(count) || count >= body.max_stack)
    {
        return FVM_INVALID_ARGUMENT;
    }
    record.op.arguments = count;
    record.pops = 1 + (unsigned int)count;
    record.pushes = record.op.opcode != CallPropVoid && record.op.opcode != CallSuperVoid &&
        record.op.opcode != ConstructSuper;
    return FVM_OK;
}


/* EN: Resolve a static property and determine its operand stack effect.
 * RU: Разрешить статическое свойство и определить изменение стека операндов. */
FVM_Result property(FVM_ABCReader &reader, const FVM_ABCBody &body, Linker &linker, const Block &block,
                    ScriptLink &script, Record &record, size_t temporary)
{
    unsigned long name;
    if (!reader.number(name))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const FVM_Result result = link_property(linker, block, script, name, record.op.index, temporary);
    if (result != FVM_OK)
    {
        return result;
    }
    const FVM_AVM2Movie &movie = linker.movie;
    const Property &binding = movie.properties[record.op.index];
    const Opcode opcode = record.op.opcode;
    switch (opcode)
    {
    case FindProperty:
    case FindPropStrict:
    case FindDefinition:
    case GetLex:
    {
        const size_t klass = movie.methods[block.base + body.method].klass;
        if (opcode == FindDefinition)
        {
            if ((binding.binding != NoBinding && !binding.exported) ||
                (binding.binding == NoBinding && binding.native == NoNative))
            {
                return FVM_UNSUPPORTED;
            }
        }
        else if (opcode != FindProperty && binding.binding == NoBinding && binding.native == NoNative)
        {
            if (klass == FVM_AVM2_NO_CLASS)
            {
                return FVM_UNSUPPORTED;
            }
            const Class &owner = movie.classes[klass];
            const InstanceMember *member = 0;
            if (find_member(movie, klass, klass, binding, AnyMember, member) != FVM_OK)
            {
                return FVM_INVALID_ARGUMENT;
            }
            if (!member && (owner.base == NativeObject ||
                (!has_display_property(binding.member, owner.base == NativeMovieClip) && !has_display_method(binding.member))))
            {
                return FVM_UNSUPPORTED;
            }
        }
        record.pushes = 1;
        return FVM_OK;
    }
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
        return arguments(reader, body, record);
    }
}
}


/* EN/RU: See instruction_decode.hpp. / См. instruction_decode.hpp. */
FVM_Result decode_instruction(FVM_ABCReader &reader, const FVM_ABCBody &body,
                              Linker &linker, const Block &block, ScriptLink &script,
                              size_t temporary, Record &record)
{
    const Constants &constants = block.constants;
    const Method &method = linker.movie.methods[block.base + body.method];
    unsigned int opcode;
    record.offset = reader.offset();
    if (!reader.byte(opcode))
    {
        return FVM_INVALID_ARGUMENT;
    }
    record.op.opcode = static_cast<Opcode>(opcode);
    record.op.index = 0;
    record.op.arguments = 0;
    fvm_value_undefined(&record.op.literal);
    record.pops = 0;
    record.pushes = 0;
    record.scope_delta = 0;
    if (opcode >= GetLocal0 && opcode <= GetLocal3)
    {
        record.op.index = opcode - GetLocal0;
        record.op.opcode = GetLocal;
        record.pushes = 1;
        return record.op.index < body.local_count ? FVM_OK : FVM_INVALID_ARGUMENT;
    }
    if (opcode >= SetLocal0 && opcode <= SetLocal3)
    {
        record.op.index = opcode - SetLocal0;
        record.op.opcode = SetLocal;
        record.pops = 1;
        return record.op.index < body.local_count ? FVM_OK : FVM_INVALID_ARGUMENT;
    }
    unsigned int byte;
    unsigned long value;
    switch (opcode)
    {
    case Nop:
    case Label:
    case ReturnVoid:
        return FVM_OK;
    case ReturnValue:
    case Throw:
        record.pops = 1;
        return FVM_OK;
    case DebugLine:
    case DebugFile:
        if (!reader.number(value) || (opcode == DebugFile && (!value || value >= constants.strings.size())))
        {
            return FVM_INVALID_ARGUMENT;
        }
        record.op.opcode = Nop;
        return FVM_OK;
    case CoerceAny:
    case Not:
        record.pops = record.pushes = 1;
        return FVM_OK;
    case Jump:
    case IfTrue:
    case IfFalse:
        record.pops = opcode != Jump;
        return branch(reader, body.code_size, record.op.index) ? FVM_OK : FVM_INVALID_ARGUMENT;
    case PopScope:
        record.scope_delta = -1;
        return FVM_OK;
    case PushScope:
        record.pops = 1;
        record.scope_delta = 1;
        return FVM_OK;
    case PushNull:
    case PushUndefined:
    case PushTrue:
    case PushFalse:
    case PushNaN:
        record.pushes = 1;
        return FVM_OK;
    case PushByte:
        if (!reader.byte(byte))
        {
            return FVM_INVALID_ARGUMENT;
        }
        fvm_value_number(&record.op.literal, byte < 128 ? (int)byte : (int)byte - 256);
        record.pushes = 1;
        return FVM_OK;
    case PushShort:
        if (!reader.number(value))
        {
            return FVM_INVALID_ARGUMENT;
        }
        value &= 0xffffUL;
        fvm_value_number(&record.op.literal, (long)value - ((value & 0x8000UL) ? 65536L : 0L));
        record.pushes = 1;
        return FVM_OK;
    case PushString:
        record.pushes = 1;
        return literal(reader, constants.strings, record.op.literal) ? FVM_OK : FVM_INVALID_ARGUMENT;
    case PushInt:
        record.pushes = 1;
        return literal(reader, constants.integers, record.op.literal) ? FVM_OK : FVM_INVALID_ARGUMENT;
    case PushUInt:
        record.pushes = 1;
        return literal(reader, constants.uints, record.op.literal) ? FVM_OK : FVM_INVALID_ARGUMENT;
    case PushDouble:
        record.pushes = 1;
        return literal(reader, constants.doubles, record.op.literal) ? FVM_OK : FVM_INVALID_ARGUMENT;
    case Pop:
        record.pops = 1;
        return FVM_OK;
    case Dup:
        record.pops = 1;
        record.pushes = 2;
        return FVM_OK;
    case Swap:
        record.pops = record.pushes = 2;
        return FVM_OK;
    case GetGlobalScope:
        record.pushes = 1;
        return FVM_OK;
    case GetOuterScope:
        if (!reader.number(value) || value >= body.initial_scope)
        {
            return FVM_INVALID_ARGUMENT;
        }
        record.op.index = value;
        record.pushes = 1;
        return FVM_OK;
    case GetScopeObject:
        if (!reader.byte(byte))
        {
            return FVM_INVALID_ARGUMENT;
        }
        record.op.index = byte;
        record.pushes = 1;
        return FVM_OK;
    case CallStatic:
    {
        unsigned long arguments;
        if (!reader.number(value) || value >= block.signatures.size() ||
            !reader.number(arguments) || arguments >= body.max_stack)
        {
            return FVM_INVALID_ARGUMENT;
        }
        const FVM_ABCMethod &callee = block.signatures[value];
        if (arguments < callee.parameters - callee.optional || arguments > callee.parameters)
        {
            return FVM_INVALID_ARGUMENT;
        }
        record.op.index = value;
        record.op.arguments = arguments;
        record.pops = 1 + (unsigned int)arguments;
        record.pushes = 1;
        return FVM_OK;
    }
    case GetLocal:
    case SetLocal:
    case Kill:
        if (!reader.number(value) || value >= body.local_count)
        {
            return FVM_INVALID_ARGUMENT;
        }
        record.op.index = (size_t)value;
        record.pops = opcode == SetLocal;
        record.pushes = opcode == GetLocal;
        return FVM_OK;
    case IncrementInt:
    case DecrementInt:
        record.pops = record.pushes = 1;
        return FVM_OK;
    case Add:
    case AddInt:
    case SubtractInt:
    case MultiplyInt:
    case Subtract:
    case Multiply:
    case LessThan:
        record.pops = 2;
        record.pushes = 1;
        return FVM_OK;
    case Coerce:
    case AsType:
    case IsType:
    {
        Type type;
        if (!reader.number(value))
        {
            return FVM_INVALID_ARGUMENT;
        }
        const FVM_Result result = resolve_type(linker, block, value, type, record.op.arguments);
        if (result != FVM_OK || type == VoidType)
        {
            return result == FVM_OK ? FVM_INVALID_ARGUMENT : result;
        }
        if (opcode != Coerce && type != ClassInstanceType)
        {
            return FVM_UNSUPPORTED;
        }
        record.op.index = type;
        record.pops = record.pushes = 1;
        return FVM_OK;
    }
    case AsTypeLate:
    case IsTypeLate:
        record.pops = 2;
        record.pushes = 1;
        return FVM_OK;
    case ConvertString:
    case ConvertInt:
    case ConvertUInt:
    case ConvertNumber:
    case ConvertBoolean:
    case CoerceBoolean:
    case CoerceInt:
    case CoerceNumber:
    case CoerceString:
    case CoerceUInt:
    case CoerceObject:
        conversion(record);
        return FVM_OK;
    case GetSlot:
    case SetSlot:
    case GetGlobalSlot:
    case SetGlobalSlot:
        return slot(reader, script, !linker.movie.classes.empty(), record);
    case Construct:
        return arguments(reader, body, record);
    case ConstructSuper:
    {
        if (method.klass == FVM_AVM2_NO_CLASS || block.base + body.method != linker.movie.classes[method.klass].instance_init)
        {
            return FVM_UNSUPPORTED;
        }
        if (arguments(reader, body, record) != FVM_OK)
        {
            return FVM_INVALID_ARGUMENT;
        }
        const size_t parent = linker.movie.classes[method.klass].base_class;
        if (parent == FVM_AVM2_NO_CLASS)
        {
            return record.op.arguments ? FVM_UNSUPPORTED : FVM_OK;
        }
        const Class &base = linker.movie.classes[parent];
        const Block &declaring = *linker.blocks[linker.movie.entries[base.entry].block];
        const FVM_ABCMethod &constructor = declaring.signatures[base.instance_init - declaring.base];
        return record.op.arguments >= constructor.parameters - constructor.optional &&
            record.op.arguments <= constructor.parameters ? FVM_OK : FVM_INVALID_ARGUMENT;
    }
    case NewClass:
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
    case FindProperty:
    case FindPropStrict:
    case FindDefinition:
    case GetLex:
    case GetProperty:
    case SetProperty:
    case InitProperty:
    case ConstructProp:
    case CallProperty:
    case CallPropLex:
    case CallPropVoid:
        return property(reader, body, linker, block, script, record, temporary);
    case GetSuper:
    case SetSuper:
    case CallSuper:
    case CallSuperVoid:
        if (method.klass == FVM_AVM2_NO_CLASS || block.base + body.method == linker.movie.classes[method.klass].static_init)
        {
            return FVM_INVALID_ARGUMENT;
        }
        return property(reader, body, linker, block, script, record, temporary);
    default:
        return FVM_UNSUPPORTED;
    }
}



}
