/* Copyright (c) 2026 bhgv
 * EN: Lower native AS3 parameters and copy optional literals from Coco/R tokens.
 * RU: Понижать параметры AS3 и сохранять литералы умолчаний из токенов Coco/R.
 */
#include "fir_string_literal.h"


/* EN/RU: See source_project.h. / См. source_project.h. */
FirType source_abc_parameter_annotation(void)
{
    if (!strcmp(token, "int"))
    {
        return T_I32;
    }
    if (!strcmp(token, "uint"))
    {
        return T_ABC_UINT;
    }
    return !strcmp(token, "String") ? T_STRING : source_annotation();
}


/* EN/RU: See source_project.h. / См. source_project.h. */
void source_abc_parameter(int name, FirType type)
{
    const unsigned slot = source_project_parameter(type, location);
    if (!slot || failed || source_class_interface_parameter(name, slot, location))
    {
        return;
    }
    const FirType operand = fir_abc_parameter_value(type);
    const int value = table_value(operand);
    if (failed)
    {
        return;
    }
    fprintf(destination, "    %%v%d: %s = abc.param %u\n", value, operand == T_F64 ? "f64" : "any", slot);
    if (fir_abc_boxed_local(type))
    {
        source_abc_declare_box(name, value, 0, type, 1);
    }
    else
    {
        source_declare(name, value, 0, type);
    }
}


/* EN/RU: See source_project.h. / См. source_project.h. */
FirAbcDefaultKind source_abc_named_default(void)
{
    if (!strcmp(token, "true"))
    {
        return FIR_ABC_DEFAULT_TRUE;
    }
    if (!strcmp(token, "false"))
    {
        return FIR_ABC_DEFAULT_FALSE;
    }
    if (!strcmp(token, "null"))
    {
        return FIR_ABC_DEFAULT_NULL;
    }
    if (!strcmp(token, "undefined"))
    {
        return FIR_ABC_DEFAULT_UNDEFINED;
    }
    reject("AS3 default parameter requires a literal constant");
    return FIR_ABC_DEFAULT_NONE;
}


/* EN: Decode the consumed default token for a field or formal of type.
 * RU: Декодировать последний токен значения поля или параметра типа type. */
static FirAbcDefault source_abc_default_literal(FirType type, FirAbcDefaultKind kind, int negative)
{
    FirAbcDefault value = {0};
    if (failed)
    {
        return value;
    }
    value.kind = kind;
    if (kind != FIR_ABC_DEFAULT_NONE && !fir_abc_default_matches(type, kind))
    {
        reject("AS3 default literal does not match the declared type");
        return value;
    }
    if (kind == FIR_ABC_DEFAULT_NUMBER)
    {
        value.number = source_real_literal(token, negative);
        if (!failed && !fir_abc_default_number_fits(type, value.number))
        {
            reject("AS3 default Number is outside the declared integer type");
        }
    }
    else if (kind == FIR_ABC_DEFAULT_STRING)
    {
        fir_unquote(token, value.text);
    }
    return value;
}


/* EN/RU: See source_project.h. / См. source_project.h. */
void source_abc_parameter_default(FirType type, FirAbcDefaultKind kind, int negative, SourceMark at)
{
    const FirAbcDefault value = source_abc_default_literal(type, kind, negative);
    if (!failed)
    {
        source_project_default(&value, at);
    }
}


/* EN/RU: See source_project.h. / См. source_project.h. */
void source_abc_slot_default(FirAbcClassMember *slot, FirType type, FirAbcDefaultKind kind, int negative)
{
    if (slot)
    {
        slot->type = type;
        slot->initial = source_abc_default_literal(type, kind, negative);
    }
}
