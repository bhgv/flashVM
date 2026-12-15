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


/* EN/RU: See source_project.h. / См. source_project.h. */
void source_abc_default_atom(FirAbcDefaultKind kind, int negative, FirAbcDefault *value)
{
    if (failed)
    {
        return;
    }
    value->kind = kind;
    if (kind == FIR_ABC_DEFAULT_NUMBER)
    {
        value->number = source_real_literal(token, negative);
    }
    else if (kind == FIR_ABC_DEFAULT_STRING)
    {
        fir_unquote(token, value->text);
    }
}


/* EN: Check the completed default against the declared type and report its source position.
 * RU: Проверить готовое значение по объявленному типу с привязкой ошибки к исходнику. */
static int default_fits(FirType type, const FirAbcDefault *value)
{
    if (failed)
    {
        return 0;
    }
    if (value->kind != FIR_ABC_DEFAULT_NONE && !fir_abc_default_matches(type, value->kind))
    {
        reject("AS3 default literal does not match the declared type");
        return 0;
    }
    if (value->kind == FIR_ABC_DEFAULT_NUMBER && !fir_abc_default_number_fits(type, value->number))
    {
        reject("AS3 default Number is outside the declared integer type");
        return 0;
    }
    return 1;
}


/* EN/RU: See source_project.h. / См. source_project.h. */
void source_abc_parameter_default(FirType type, const FirAbcDefault *value, SourceMark at)
{
    if (default_fits(type, value))
    {
        source_project_default(value, at);
    }
}


/* EN/RU: See source_project.h. / См. source_project.h. */
void source_abc_qualified_default(const char *qualifier, FirAbcDefault *value)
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
        {"Number", "NaN", NAN},
        {"Math", "E", 2.718281828459045}, {"Math", "LN2", 0.6931471805599453},
        {"Math", "LN10", 2.302585092994046}, {"Math", "LOG2E", 1.4426950408889634},
        {"Math", "LOG10E", 0.4342944819032518}, {"Math", "PI", 3.141592653589793},
        {"Math", "SQRT1_2", 0.7071067811865476}, {"Math", "SQRT2", 1.4142135623730951}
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
            value->kind = FIR_ABC_DEFAULT_NUMBER;
            value->number = constants[i].number;
            return;
        }
    }
    reject("AS3 default parameter requires a literal constant");
}


/* EN/RU: See source_project.h. / См. source_project.h. */
void source_abc_default_binary(FirAbcDefault *left, int op, const FirAbcDefault *right, SourceMark at)
{
    if (failed)
    {
        return;
    }
    if (left->kind != FIR_ABC_DEFAULT_NUMBER || right->kind != FIR_ABC_DEFAULT_NUMBER)
    {
        source_restore(at);
        reject("AS3 default arithmetic requires numeric constants");
        return;
    }
    const double a = left->number, b = right->number;
    switch (op)
    {
    case '+':
        left->number = a + b;
        break;
    case '-':
        left->number = a - b;
        break;
    case '*':
        left->number = a * b;
        break;
    case '/':
        if (b == 0)
        {
            left->number = a == 0 || isnan(a) ? NAN : (signbit(a) != signbit(b) ? -INFINITY : INFINITY);
        }
        else
        {
            left->number = a / b;
        }
        break;
    case '%':
        left->number = b == 0 || isinf(a) ? NAN : fmod(a, b);
        break;
    }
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
        source_abc_default_atom(kind, negative, &slot->initial);
        if (default_fits(type->kind, &slot->initial) && slot->initializer)
        {
            fclose(slot->initializer);
            slot->initializer = NULL;
        }
    }
}
