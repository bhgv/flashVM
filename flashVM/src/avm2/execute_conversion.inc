/* Copyright (c) 2026 bhgv
 * EN: Execute ABC value conversions and type comparisons in an activation.
 * RU: Выполнить преобразования значений и проверки типов ABC в активации.
 */


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::convert(const Instruction &ins)
{
    if (ins.opcode == Not)
    {
        FVM_Value operand = stack_.back();
        const FVM_Result result = coerce(script_.context, operand, BooleanType);
        if (result == FVM_OK)
        {
            fvm_value_boolean(&operand, !operand.boolean);
            stack_.set_back(operand);
        }
        return result;
    }
    if (ins.opcode == ConvertObject)
    {
        const FVM_ValueType kind = stack_.back().type;
        if (kind == FVM_VALUE_NULL)
        {
            return raise_error(script_.context, NativeTypeError, "Cannot access a null object", FVM_AVM2_NULL_PROPERTY_ERROR);
        }
        if (kind == FVM_VALUE_UNDEFINED)
        {
            return raise_error(script_.context, NativeTypeError, "Cannot access an undefined object", FVM_AVM2_UNDEFINED_PROPERTY_ERROR);
        }
        return FVM_OK;
    }
    if (ins.opcode == ConvertString || ins.opcode == Coerce)
    {
        FVM_Value operand = stack_.back();
        const FVM_Result result = ins.opcode == ConvertString ?
            coerce_operand(operand, StringType, FVM_AVM2_NO_CLASS, true) :
            coerce_operand(operand, static_cast<Type>(ins.index), ins.arguments);
        if (result == FVM_OK)
        {
            stack_.set_back(operand);
        }
        return result;
    }
    if (ins.opcode == InstanceOf)
    {
        bool matches;
        const FVM_Result result = prototype_membership(script_.movie, stack_[stack_.size() - 2],
            stack_.back(), script_.work, matches);
        if (result == FVM_OK)
        {
            stack_.pop_back();
            FVM_Value value;
            fvm_value_boolean(&value, matches);
            stack_.set_back(value);
        }
        return result;
    }
    size_t klass = ins.arguments;
    Type type = static_cast<Type>(ins.index);
    FVM_AVM2Movie *domain = &script_.movie;
    if (type == ApplicationClassType)
    {
        const FVM_Result result = resolve_application_class(script_, klass, available_, depth_ + 1, domain, klass);
        if (result != FVM_OK)
        {
            return result;
        }
        type = ClassInstanceType;
    }
    if (ins.opcode == IsTypeLate || ins.opcode == AsTypeLate)
    {
        const FVM_Value &target = stack_.back();
        if (target.type != FVM_VALUE_OBJECT || !target.object)
        {
            const bool missing = target.type == FVM_VALUE_UNDEFINED;
            return raise_error(script_.context, NativeTypeError,
                missing ? "Cannot access an undefined object" : "Cannot access a null object",
                missing ? FVM_AVM2_UNDEFINED_PROPERTY_ERROR : FVM_AVM2_NULL_PROPERTY_ERROR);
        }
        FVM_AVM2Movie *declaring = fvm_avm2_class_domain(script_.context, target);
        klass = declaring ? class_index(*declaring, target) : FVM_AVM2_NO_CLASS;
        type = ClassInstanceType;
        if (klass == FVM_AVM2_NO_CLASS)
        {
            const GlobalNative builtin = builtin_class_id(script_.context, target);
            type = core_class_type(builtin);
            if (builtin == NoNative)
            {
                const GlobalNative extension = installed_extension_class(script_.context, target.object);
                if (extension == NoNative)
                {
                    return raise_error(script_.context, NativeTypeError, "Right operand of is/as must be a class",
                        FVM_AVM2_TYPE_OPERAND_ERROR);
                }
                type = extension_class_type(extension);
            }
            if (type == AnyType)
            {
                return FVM_UNSUPPORTED;
            }
        }
        domain = declaring ? declaring : domain;
        stack_.pop_back();
    }
    FVM_Value value = stack_.back();
    const bool compatible = matches_type(*domain, value, type, klass);
    if (ins.opcode == IsType || ins.opcode == IsTypeLate)
    {
        fvm_value_boolean(&value, compatible);
        stack_.set_back(value);
    }
    else if (!compatible)
    {
        default_value(ObjectType, value);
        stack_.set_back(value);
    }
    return FVM_OK;
}
