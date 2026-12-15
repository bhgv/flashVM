/* Copyright (c) 2026 bhgv
 * EN: Lower native AS3 parameters and copy optional literals from Coco/R tokens.
 * RU: Понижать параметры AS3 и сохранять литералы умолчаний из токенов Coco/R.
 */
#include "fir_string_literal.h"


/* EN/RU: See source_project.h. / См. source_project.h. */
void source_abc_annotation(const char *name, FirAbcType *type, SourceMark at)
{
    if (!strcmp(name, "int"))
    {
        type->kind = T_I32;
    }
    else if (!strcmp(name, "uint"))
    {
        type->kind = T_ABC_UINT;
    }
    else if (!strcmp(name, "String"))
    {
        type->kind = T_STRING;
    }
    else if (!strcmp(name, "Number"))
    {
        type->kind = T_F64;
    }
    else if (!strcmp(name, "Boolean"))
    {
        type->kind = T_BOOL;
    }
    else
    {
        source_project_class_type(name, type, at, 0);
    }
}


/* EN/RU: See source_project.h. / См. source_project.h. */
void source_abc_parameter(int name, const FirAbcType *type, int rest)
{
    const unsigned slot = source_project_parameter(type, rest, location);
    if (!slot || failed || source_class_interface_parameter(name, slot, location))
    {
        return;
    }
    const FirType operand = fir_abc_parameter_value(type->kind);
    const int value = table_value(operand);
    if (failed)
    {
        return;
    }
    fprintf(destination, "    %%v%d: %s = abc.param %u\n", value, operand == T_F64 ? "f64" : "any", slot);
    if (fir_abc_boxed_local(type->kind))
    {
        source_abc_declare_box(name, value, 0, type, 1);
    }
    else
    {
        source_declare(name, value, 0, type->kind);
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
void source_abc_qualified_default(FirType type, const char *qualifier, SourceMark at)
{
    static const struct
    {
        const char *owner; /* Built-in class used as the qualifier. */
        const char *name;  /* Exact static constant name. */
        double number;   /* Value written to the ABC constant pool. */
    } constants[] = {
        {"int", "MIN_VALUE", INT32_MIN}, {"int", "MAX_VALUE", INT32_MAX},
        {"uint", "MIN_VALUE", 0}, {"uint", "MAX_VALUE", UINT32_MAX},
        {"Number", "MIN_VALUE", DBL_MIN * DBL_EPSILON}, {"Number", "MAX_VALUE", DBL_MAX},
        {"Number", "NEGATIVE_INFINITY", -INFINITY}, {"Number", "POSITIVE_INFINITY", INFINITY},
        {"Number", "NaN", NAN}
    }; /* Flash Player 9 numeric constants accepted by the source grammar. */
    if (source_project_claims_name(qualifier))
    {
        reject("AS3 default parameter requires a built-in numeric constant");
        return;
    }
    for (size_t i = 0; !failed && i < sizeof(constants) / sizeof(*constants); ++i)
    {
        if (!strcmp(qualifier, constants[i].owner) && !strcmp(token, constants[i].name))
        {
            FirAbcDefault value = {0};
            value.kind = FIR_ABC_DEFAULT_NUMBER;
            value.number = constants[i].number;
            if (!fir_abc_default_matches(type, value.kind) || !fir_abc_default_number_fits(type, value.number))
            {
                reject("AS3 default Number does not fit the declared type");
                return;
            }
            source_project_default(&value, at);
            return;
        }
    }
    reject("AS3 default parameter requires a literal constant");
}


/* EN/RU: See source_project.h. / См. source_project.h. */
void source_abc_slot_default(FirAbcClassMember *slot, const FirAbcType *type, FirAbcDefaultKind kind, int negative)
{
    if (slot)
    {
        if (slot->constant_member && kind == FIR_ABC_DEFAULT_NONE)
        {
            reject("AS3 const field requires an initializer");
            return;
        }
        slot->type = *type;
        slot->initial = source_abc_default_literal(type->kind, kind, negative);
        if (!failed && slot->initializer)
        {
            fclose(slot->initializer);
            slot->initializer = NULL;
        }
    }
}
