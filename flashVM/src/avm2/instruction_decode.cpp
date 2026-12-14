/* Copyright (c) 2026 bhgv
 * EN: Decode checked ABC instruction operands and classify stack effects.
 * RU: Читать проверенные операнды ABC и определять изменения стеков.
 */
#include "instruction_decode.hpp"
#include "host_bindings.hpp"
#include "flashvm/execution.h"

namespace fvm_avm2
{
namespace
{


/* EN: Retain a relative S24 target, or the end sentinel if it leaves the bytecode.
 * RU: Сохранить цель перехода S24 или признак выхода за границы кода. */
bool branch(FVM_ABCReader &reader, size_t size, size_t &target)
{
    long delta;
    if (!reader.signed24(delta))
    {
        return false;
    }
    const long position = (long)reader.offset() + delta;
    target = position < 0 || (size_t)position >= size ? size : (size_t)position;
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


/* EN: Resolve a slot ID from script, or retain it for an explicit managed receiver.
 * RU: Разрешить номер слота script или сохранить его для явного управляемого получателя. */
FVM_Result slot(FVM_ABCReader &reader, const ScriptLink &script, bool receiver_slots, Record &record)
{
    unsigned long slot_id;
    if (!reader.number(slot_id) || !slot_id)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const Opcode opcode = record.op.opcode;
    const bool explicit_receiver = opcode == GetSlot || opcode == SetSlot;
    const fvm_detail::map<unsigned long, size_t>::const_iterator found = script.slot_ids.find(slot_id);
    if (found == script.slot_ids.end() && (!explicit_receiver || !receiver_slots))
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
    record.op.offset = static_cast<unsigned int>(record.offset);
    record.op.source = 0;
    fvm_value_undefined(&record.op.literal);
    record.pops = 0;
    record.pushes = 0;
    record.scope_delta = 0;
    record.needs_with = false;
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
    if (is_relative_branch(record.op.opcode))
    {
        if (opcode != Jump)
        {
            record.pops = opcode == IfTrue || opcode == IfFalse ? 1 : 2;
        }
        return branch(reader, body.code_size, record.op.index) ? FVM_OK : FVM_INVALID_ARGUMENT;
    }
    const unsigned int arity = scalar_arity(record.op.opcode);
    if (arity)
    {
        record.pops = arity;
        record.pushes = 1;
        return FVM_OK;
    }
    unsigned int byte;
    unsigned long value;
    switch (opcode)
    {
    case Nop:
    case Label:
    case ReturnVoid:
        return FVM_OK;
    case LookUpSwitch:
        return decode_switch(reader, body, linker, temporary, record);
    case ReturnValue:
    case Throw:
        record.pops = 1;
        return FVM_OK;
    case Debug:
    {
        unsigned long extra;
        unsigned int kind;
        if (!reader.byte(kind) || !reader.number(value) || value >= constants.strings.size() ||
            !reader.byte(byte) || !reader.number(extra))
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (kind == FVM_ABC_DEBUG_LOCAL && value && byte + 1U < body.local_count)
        {
            record.op.index = value;
            record.op.arguments = byte + 1U; /* The compressed register operand omits the receiver. */
        }
        return FVM_OK;
    }
    case DebugLine:
    case DebugFile:
        if (!reader.number(value) || (opcode == DebugFile && (!value || value >= constants.strings.size())))
        {
            return FVM_INVALID_ARGUMENT;
        }
        record.op.index = value;
        return FVM_OK;
    case HasNext:
    case NextName:
    case NextValue:
    case In:
        record.pops = 2;
        record.pushes = 1;
        return FVM_OK;
    case HasNext2:
    {
        unsigned long cursor;
        if (!reader.number(value) || !reader.number(cursor) || value >= body.local_count ||
            cursor >= body.local_count || value == cursor)
        {
            return FVM_INVALID_ARGUMENT;
        }
        record.op.index = value;
        record.op.arguments = cursor;
        record.pushes = 1;
        return FVM_OK;
    }
    case CoerceAny:
    case TypeOf:
    case ConvertObject:
    case Not:
        record.pops = record.pushes = 1;
        return FVM_OK;
    case PopScope:
        record.scope_delta = -1;
        return FVM_OK;
    case PushWith:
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
        if (!reader.number(value, FVM_ABC_U32_FINAL_MASK))
        {
            return FVM_INVALID_ARGUMENT;
        }
        value &= FVM_ABC_SHORT_VALUE_MASK;
        fvm_value_number(&record.op.literal, (long)value -
            ((value & FVM_ABC_SHORT_SIGN_BIT) ? FVM_ABC_SHORT_MODULUS : 0L));
        record.pushes = 1;
        return FVM_OK;
    case Dxns:
    {
        if (!method.sets_dxns || !reader.number(value) || (value && value >= block.constants.strings.size()))
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (value)
        {
            record.op.literal = block.constants.strings[value];
        }
        else
        {
            fvm_value_string(&record.op.literal, "");
        }
        return FVM_OK;
    }
    case DxnsLate:
        record.pops = 1;
        return method.sets_dxns ? FVM_OK : FVM_INVALID_ARGUMENT;
    case PushNamespace:
    {
        const Names &names = block.constants.names;
        if (!reader.number(value) || !value || value >= names.spaces.size())
        {
            return FVM_INVALID_ARGUMENT;
        }
        const Namespace &space = names.spaces[value];
        if (space.kind != FVM_ABC_NAMESPACE && space.kind != FVM_ABC_PACKAGE_NS && space.kind != FVM_ABC_EXPLICIT_NS)
        {
            return FVM_UNSUPPORTED;
        }
        if (space.uri)
        {
            record.op.literal = block.constants.strings[space.uri];
        }
        else
        {
            fvm_value_string(&record.op.literal, "");
        }
        record.pushes = 1;
        return FVM_OK;
    }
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
        if (!reader.number(value) || value >= block.bodies.size() || !block.bodies[value].code ||
            !reader.number(arguments) || arguments >= body.max_stack)
        {
            return FVM_INVALID_ARGUMENT;
        }
        const FVM_ABCMethod &callee = block.signatures[value];
        if (!fvm_abc_accepts_arguments(callee, arguments))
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
    case IncLocal:
    case DecLocal:
    case IncLocalInt:
    case DecLocalInt:
        if (!reader.number(value) || value >= body.local_count)
        {
            return FVM_INVALID_ARGUMENT;
        }
        record.op.index = (size_t)value;
        record.pops = opcode == SetLocal;
        record.pushes = opcode == GetLocal;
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
        if (opcode != Coerce && type == AnyType)
        {
            return FVM_INVALID_ARGUMENT;
        }
        record.op.index = type;
        record.pops = record.pushes = 1;
        return FVM_OK;
    }
    case AsTypeLate:
    case IsTypeLate:
    case InstanceOf:
        record.pops = 2;
        record.pushes = 1;
        return FVM_OK;
    case CheckFilter:
    case EscapeXmlElement:
    case EscapeXmlAttribute:
        record.pops = record.pushes = 1;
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
        return slot(reader, script, !linker.movie.classes.empty() || body.trait_count || body.exception_count ||
                    method.enclosing != FVM_AVM2_NO_METHOD, record);
    case NewCatch:
        if (!reader.number(value) || value >= body.exception_count)
        {
            return FVM_INVALID_ARGUMENT;
        }
        record.op.index = value;
        record.pushes = 1;
        return FVM_OK;
    case NewFunction:
        if (!reader.number(value) || value >= block.bodies.size() || !block.bodies[value].code)
        {
            return FVM_INVALID_ARGUMENT;
        }
        record.op.index = block.base + value;
        record.op.arguments = block.bodies[value].initial_scope;
        record.pushes = 1;
        return FVM_OK;
    case NewActivation:
        if (!(block.signatures[body.method].flags & FVM_ABC_METHOD_ACTIVATION))
        {
            return FVM_INVALID_ARGUMENT;
        }
        record.pushes = 1;
        return FVM_OK;
    case NewObject:
    case NewArray:
    {
        const unsigned int width = opcode == NewObject ? 2 : 1;
        if (!reader.number(value) || value > FVM_EXEC_MAX_LITERAL_ENTRIES || value > body.max_stack / width)
        {
            return FVM_INVALID_ARGUMENT;
        }
        record.op.arguments = value;
        record.pops = static_cast<unsigned int>(value) * width;
        record.pushes = 1;
        return FVM_OK;
    }
    case Call:
    case Construct:
        return decode_arguments(reader, body, record);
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
        const size_t parent = linker.movie.classes[method.klass].base_class;
        if (parent == FVM_AVM2_NO_CLASS)
        {
            return record.op.arguments ? FVM_UNSUPPORTED : FVM_OK;
        }
        const Class &base = linker.movie.classes[parent];
        const Block &declaring = *linker.blocks[linker.movie.entries[base.entry].block];
        const FVM_ABCMethod &constructor = declaring.signatures[base.instance_init - declaring.base];
        return fvm_abc_accepts_arguments(constructor, record.op.arguments) ? FVM_OK : FVM_INVALID_ARGUMENT;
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
    case GetDescendants:
    case DeleteProperty:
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
        return decode_property(reader, body, linker, block, script, record, temporary);
    case GetSuper:
    case SetSuper:
    case CallSuper:
    case CallSuperVoid:
        if (method.klass == FVM_AVM2_NO_CLASS || block.base + body.method == linker.movie.classes[method.klass].static_init)
        {
            return FVM_INVALID_ARGUMENT;
        }
        return decode_property(reader, body, linker, block, script, record, temporary);
    default:
        return FVM_UNSUPPORTED;
    }
}



}
