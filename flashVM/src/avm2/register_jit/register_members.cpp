/* Copyright (c) 2026 bhgv
 * [GC:] EN: Resolve and guard the shared instance storage and inlined dispatch of register regions.
 * RU: Разрешать и проверять хранилище экземпляров и встроенные вызовы регистровых участков.
 */
#include "register_members.hpp"
#ifdef FVM_AVM2_NATIVE_REGISTER_LOOPS
#include "register_lowering.hpp"
#include "../class_layout.hpp"
#include "../host_bindings.hpp"
#include "../instance.hpp"
#include <cstring>

namespace fvm_avm2
{


/* EN/RU: See register_lowering.hpp. / См. register_lowering.hpp. */
void prepare_register_fields(RegisterLoop &loop)
{
    fvm_detail::map<size_t, size_t> by_slot;
    for (size_t i = 0; i < loop.fields.size(); ++i)
    {
        const RegisterField &field = loop.fields[i];
        const fvm_detail::map<size_t, size_t>::iterator first = by_slot.find(field.slot);
        if (first == by_slot.end())
        {
            by_slot[field.slot] = field.home;
        }
        else
        {
            loop.homes[first->second].source = DirectFieldSource;
            loop.homes[field.home].source = DirectFieldSource;
        }
    }
}


namespace
{


/* [GC:] EN: Borrow a numeric cell or a typed default for a read-only home.
 * RU: Заимствовать число из ячейки либо из умолчания поля, которое участок только читает. */
FVM_Value *bind_field(FVM_AVM2Movie &movie, const Instance &instance, const RegisterField &field,
                      const unsigned char *homes)
{
    FVM_Value *value = stored_number_field(*instance.storage, field.slot);
    if (value)
    {
        return value;
    }
    RegisterHome home;
    std::memcpy(&home, homes + field.home * sizeof(home), sizeof(home));
    FVM_Value &initial = movie.fields[field.slot].slot.initial;
    if (home.written || initial.type != FVM_VALUE_NUMBER || initial.metatable ||
        stored_field(instance.storage, field.slot))
    {
        return 0;
    }
    return &initial;
}


/* [GC:] EN: Reject an extension shadow or an inherited declaration whose binding differs.
 * RU: Отклонить затенение расширением или унаследованное объявление с другой привязкой. */
bool check_field_use(Script &script, const RegisterField &field, const RegisterFieldUse &use,
                     size_t actual, const FVM_Value &receiver)
{
    const FVM_AVM2Movie &movie = script.movie;
    if (use.access == RegisterSlotAccess)
    {
        return actual == field.klass || typed_instance_slot(movie, actual, use.lexical, use.operand) == field.slot;
    }
    bool synthetic;
    if (script.owns(receiver) || extension_method_arity(script.context, receiver.object,
        movie.properties[use.operand].member, synthetic) != FVM_AVM2_NO_METHOD)
    {
        return false;
    }
    if (actual == field.klass)
    {
        return true;
    }
    const ClassMember *member = register_public_member(movie, actual, use.lexical,
        use.operand, use.access == RegisterFieldWrite);
    return member && member->binding == SlotBinding && member->target == field.slot;
}


/* [GC:] EN: Compare the virtual target and the actual class token before eliding a call frame.
 * RU: Сверить виртуальный метод и фактический объект класса перед пропуском кадра вызова. */
bool check_call(Script &script, const RegisterCall &call, const FVM_Value &receiver)
{
    const FVM_AVM2Movie &movie = script.movie;
    if (call.klass == FVM_AVM2_NO_CLASS)
    {
        return !receiver.metatable && receiver.type != FVM_VALUE_NULL && receiver.type != FVM_VALUE_UNDEFINED &&
            movie.methods[call.callee].entry == script.index;
    }
    const Instance target = register_instance(movie, receiver, call.klass);
    if (!target.storage || script.owns(receiver))
    {
        return false;
    }
    bool synthetic;
    if (call.getter && extension_method_arity(script.context, receiver.object,
        movie.properties[call.property].member, synthetic) != FVM_AVM2_NO_METHOD)
    {
        return false;
    }
    if (target.index != call.klass)
    {
        const ClassMember *member = register_public_member(movie, target.index, call.lexical, call.property, false);
        if (!member || member->binding != (call.getter ? GetterBinding : MethodBinding) || member->target != call.callee)
        {
            return false;
        }
    }
    const Method &callee = movie.methods[call.callee];
    const Class &declaring = movie.classes[callee.klass];
    FVM_Object *const token = instance_class_token(movie, target, callee.klass);
    return token && !declaring.scope.empty() && token == declaring.scope.back().object &&
        call.callee != declaring.static_init && call.callee != declaring.instance_init;
}
}


/* [GC:] EN/RU: See register_members.hpp. / См. register_members.hpp. */
bool bind_register_calls(Script &script, const FVM_Value *locals, const unsigned char *records, size_t count)
{
    for (size_t i = 0; i < count; ++i)
    {
        RegisterCall call;
        std::memcpy(&call, records + i * sizeof(call), sizeof(call));
        if (!check_call(script, call, locals[call.receiver]))
        {
            return false;
        }
    }
    return true;
}


/* [GC:] EN/RU: See register_members.hpp. / См. register_members.hpp. */
bool bind_register_members(Script &script, const FVM_Value *locals, const unsigned char *records,
                           const RegisterLoopHeader &header, RegisterBoundField *fields)
{
    const unsigned char *const layouts = records + header.homes * sizeof(RegisterHome);
    const unsigned char *cursor = layouts;
    for (size_t i = 0; i < header.fields; ++i)
    {
        RegisterField field;
        std::memcpy(&field, cursor, sizeof(field));
        cursor += sizeof(field);
        const Instance target = register_instance(script.movie, locals[field.receiver], field.klass);
        if (!target.storage)
        {
            return false;
        }
        fields[i].actual = target.index;
        fields[i].value = bind_field(script.movie, target, field, records);
        if (!fields[i].value)
        {
            return false;
        }
    }
    for (size_t i = 0; i < header.field_uses; ++i)
    {
        RegisterFieldUse use;
        std::memcpy(&use, cursor, sizeof(use));
        cursor += sizeof(use);
        RegisterField field;
        std::memcpy(&field, layouts + use.field * sizeof(field), sizeof(field));
        if (!check_field_use(script, field, use, fields[use.field].actual, locals[field.receiver]))
        {
            return false;
        }
    }
    if (!bind_register_calls(script, locals, cursor, header.calls))
    {
        return false;
    }
    cursor += header.calls * sizeof(RegisterCall);
    for (size_t i = 0; i < header.borrows; ++i)
    {
        RegisterBorrow borrow;
        std::memcpy(&borrow, cursor, sizeof(borrow));
        cursor += sizeof(borrow);
        FVM_Value value = locals[borrow.local];
        if (value.metatable || (borrow.type == StringType ? value.type != FVM_VALUE_STRING :
            value.type != FVM_VALUE_OBJECT || coerce_linked(script.movie, value, borrow.type, borrow.klass) != FVM_OK))
        {
            return false;
        }
    }
    return true;
}
}
#endif
