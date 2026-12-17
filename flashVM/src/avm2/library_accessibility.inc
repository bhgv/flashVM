/* Copyright (c) 2026 bhgv
 * EN: Expose the neutral Player 9 AccessibilityImplementation base methods.
 * RU: Предоставить стандартное поведение базовых методов AccessibilityImplementation Player 9.
 */
enum AccessibilityResult
{
    NoText,   /* A name, value, selection, child list or position is unavailable on the base object. */
    NoAction, /* The base object performs no selection or action. */
    NoFocus,  /* No child has accessibility focus. */
    NoLabel,  /* No label intersects the query. */
    NoRole,   /* A custom implementation must supply the role. */
    NoState   /* A custom implementation must supply the state. */
};

struct AccessibilityMethod
{
    const char *name;          /* Public SDK spelling. */
    unsigned int arity;        /* Exact parameter count. */
    Type operand;             /* Type of each nonoptional parameter. */
    AccessibilityResult result; /* Default base result before overriding. */
};

const AccessibilityMethod AccessibilityMethods[] = {
    {"get_accName", 1, UIntType, NoText},
    {"get_accValue", 1, UIntType, NoText},
    {"get_accDefaultAction", 1, UIntType, NoText},
    {"get_accSelection", 0, AnyType, NoText},
    {"getChildIDArray", 0, AnyType, NoText},
    {"accLocation", 1, UIntType, NoText},
    {"accDoDefaultAction", 1, UIntType, NoAction},
    {"accSelect", 2, UIntType, NoAction},
    {"get_accFocus", 0, AnyType, NoFocus},
    {"isLabeledBy", 1, RectangleType, NoLabel},
    {"get_accRole", 1, UIntType, NoRole},
    {"get_accState", 1, UIntType, NoState}
}; /* Declared methods with the behavior of the base class. */
#define FVM_AVM2_ACCESSIBILITY_ROLE_ERROR 2143 /* Override get_accRole to provide the role. */
#define FVM_AVM2_ACCESSIBILITY_STATE_ERROR 2144 /* Override get_accState to provide the state. */


/* EN: Match an allowed member without consulting guest-defined properties.
 * RU: Распознать открытый член без чтения свойств пользовательского кода. */
const AccessibilityMethod *accessibility_method(const FVM_Value &name)
{
    for (size_t i = 0; i < sizeof(AccessibilityMethods) / sizeof(*AccessibilityMethods); ++i)
    {
        if (core_name(name, AccessibilityMethods[i].name))
        {
            return AccessibilityMethods + i;
        }
    }
    return 0;
}


/* [GC:] EN: Validate the signature before returning the SDK base value or error.
 * RU: Проверить сигнатуру и вернуть исходное значение или ошибку базового класса SDK. */
FVM_Result call_accessibility(FVM_Context *context, const FVM_Value &name, size_t count,
    const FVM_Value *args, FVM_Value &out)
{
    const AccessibilityMethod *method = accessibility_method(name);
    if (!method)
    {
        return FVM_NOT_FOUND;
    }
    if (count != method->arity)
    {
        return raise_error(context, NativeArgumentError, "Invalid accessibility arguments", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    for (size_t i = 0; i < count; ++i)
    {
        FVM_Value operand = args[i];
        const FVM_Result result = coerce(context, operand, method->operand);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    switch (method->result)
    {
    case NoText:
        out = object(0);
        break;
    case NoAction:
        fvm_value_undefined(&out);
        break;
    case NoFocus:
        out = number(0);
        break;
    case NoLabel:
        fvm_value_boolean(&out, false);
        break;
    case NoRole:
        return raise_error(context, NativeError, "Override get_accRole", FVM_AVM2_ACCESSIBILITY_ROLE_ERROR);
    case NoState:
        return raise_error(context, NativeError, "Override get_accState", FVM_AVM2_ACCESSIBILITY_STATE_ERROR);
    }
    return FVM_OK;
}
