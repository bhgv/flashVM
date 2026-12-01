/* Copyright (c) 2026 bhgv
 * EN: Compute the established structural signatures for NC64 import/export linkage.
 * RU: Вычисление структурных сигнатур для импорта и экспорта NC64. */
#include "internal.h"
#include "native_md5.h"
#include <string.h>

typedef struct
{
    unsigned char text[8192];     /* Structural type spelling passed to MD5. */
    size_t used;                 /* Length, saturated on overflow. */
    const Type *seen[TYPE_LIMIT]; /* Previously numbered ADT layouts. */
    unsigned count;              /* Number of numbered ADTs in this signature. */
    int unsupported;             /* Composition has an unsupported linkage type. */
} Signature;


/* EN: Append one byte or retain the overflow marker.
 * RU: Добавить байт или сохранить отметку переполнения. */
static void signature_byte(Signature *signature, char byte)
{
    if (signature->used < sizeof(signature->text))
    {
        signature->text[signature->used++] = (unsigned char)byte;
    }
}


/* EN: Identify structurally equal finite ADTs, independent of their source names.
 * RU: Сравнить конечные структуры ADT независимо от их исходных имён. */
static int same_shape(const Type *left, const Type *right)
{
    unsigned index;
    if (left == right)
    {
        return 1;
    }
    if (left->kind != right->kind || left->count != right->count || left->kind == T_MODULE)
    {
        return 0;
    }
    if (left->element && !same_shape(left->element, right->element))
    {
        return 0;
    }
    for (index = 0; index < left->count; index++)
    {
        if ((left->kind == T_ADT && !token_equal(left->field_names[index], right->field_names[index])) ||
            !same_shape(left->fields[index], right->fields[index]))
        {
            return 0;
        }
    }
    return 1;
}


/* EN: Emit an ADT backreference if this structural layout has already been numbered.
 * RU: Записать ссылку на уже пронумерованную структурную раскладку ADT. */
static int backreference(Signature *signature, const Type *type)
{
    unsigned index;
    for (index = 0; index < signature->count; index++)
    {
        if (same_shape(signature->seen[index], type))
        {
            char digits[16];
            unsigned byte;
            int length = snprintf(digits, sizeof(digits), "%u", index + 1);
            signature_byte(signature, '@');
            for (byte = 0; byte < (unsigned)length; byte++)
            {
                signature_byte(signature, digits[byte]);
            }
            return 1;
        }
    }
    signature->seen[signature->count++] = type;
    return 0;
}


/* EN: Append the legacy type spelling, preserving named fields and tuple boundaries.
 * RU: Добавить представление типа в Dis, сохраняя имена полей и границы кортежей. */
static void signature_type(Signature *signature, const Type *type)
{
    unsigned index;
    if (signature->used == sizeof(signature->text))
    {
        return;
    }
    if (type->kind == T_MODULE)
    {
        signature->unsupported = 1;
        return;
    }
    if (type->kind == T_ADT && backreference(signature, type))
    {
        return;
    }
    signature_byte(signature, (char)type->kind);
    if (type->element)
    {
        signature_type(signature, type->element);
    }
    if (!type->count)
    {
        return;
    }
    signature_byte(signature, '(');
    for (index = 0; index < type->count; index++)
    {
        if (index)
        {
            signature_byte(signature, ',');
        }
        if (type->kind == T_ADT)
        {
            Token name = type->field_names[index];
            size_t byte;
            for (byte = 0; byte < name.size; byte++)
            {
                signature_byte(signature, name.text[byte]);
            }
            signature_byte(signature, ':');
        }
        signature_type(signature, type->fields[index]);
    }
    signature_byte(signature, ')');
}


/* EN: Fill the callable's linkage signature, or diagnose an unsupported ABI shape.
 * RU: Заполнить сигнатуру связывания либо указать неподдержанный тип ABI. */
int sign_function(Compiler *c, Site site, Prototype *fn)
{
    Signature signature = {0};
    unsigned index;
    signature_byte(&signature, 'f');
    if (fn->variadic)
    {
        signature_byte(&signature, '*');
    }
    signature_byte(&signature, '(');
    for (index = 0; index < fn->count; index++)
    {
        if (index)
        {
            signature_byte(&signature, ',');
        }
        signature_type(&signature, fn->formals[index]);
    }
    signature_byte(&signature, ')');
    signature_type(&signature, fn->result);
    if (signature.unsupported || signature.used == sizeof(signature.text))
    {
        compiler_error(c, site, "unsupported or oversized linkage type signature");
        return 0;
    }
    fn->signature = native_signature(signature.text, signature.used);
    return 1;
}
