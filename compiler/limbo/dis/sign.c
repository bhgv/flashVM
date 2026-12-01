/* Copyright (c) 2026 bhgv
 * EN: Compute the established structural signatures for NC64 import/export linkage.
 * RU: Вычисление структурных сигнатур для импорта и экспорта NC64. */
#include "internal.h"
#include "native_md5.h"
#include <string.h>

typedef struct
{
    Compiler *compiler;          /* Module interfaces referenced by callable values. */
    unsigned char text[8192];     /* Structural type spelling passed to MD5. */
    size_t used;                 /* Length, saturated on overflow. */
    const Type *seen[TYPE_LIMIT]; /* Previously numbered structural layouts. */
    unsigned count;              /* Number of assigned structural references. */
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


typedef struct ShapePair ShapePair;
struct ShapePair
{
    const Type *left;        /* First type in the current comparison. */
    const Type *right;       /* Second type in the current comparison. */
    const ShapePair *outer;  /* Comparisons enclosing this recursive descent. */
};

static int same_shape(Compiler *c, const Type *left, const Type *right, const ShapePair *path);


/* EN: Compare callable argument and result shapes independently of formal names.
 * RU: Сравнить типы параметров и результата функции без учёта имён параметров. */
static int same_prototype(Compiler *c, const Prototype *left, const Prototype *right, const ShapePair *path)
{
    unsigned index;
    if (left->count != right->count || left->variadic != right->variadic ||
        !same_shape(c, left->result, right->result, path))
    {
        return 0;
    }
    for (index = 0; index < left->count; index++)
    {
        if (!same_shape(c, left->formals[index], right->formals[index], path))
        {
            return 0;
        }
    }
    return 1;
}


/* EN: Compare complete module export sets in the same order used for linkage.
 * RU: Сравнить полные наборы экспортов в порядке двоичного интерфейса. */
static int same_modules(Compiler *c, Module *left, Module *right, const ShapePair *path)
{
    Import *a[IMPORT_LIMIT];
    Import *b[IMPORT_LIMIT];
    unsigned count;
    unsigned index;
    use_full_interface(c, left);
    use_full_interface(c, right);
    count = ordered_imports(c, left, a);
    if (c->error[0] || count != ordered_imports(c, right, b))
    {
        return 0;
    }
    for (index = 0; index < count; index++)
    {
        const Prototype *first = &a[index]->prototype;
        const Prototype *second = &b[index]->prototype;
        if (!token_equal(first->name, second->name) || !same_prototype(c, first, second, path))
        {
            return 0;
        }
    }
    return 1;
}


/* EN: Compare concrete field layouts without following a variant's parent link.
 * RU: Сравнить поля вариантов без перехода к родительскому ADT. */
static int same_fields(Compiler *c, const Type *left, const Type *right, const ShapePair *path)
{
    unsigned index;
    if (left->count != right->count)
    {
        return 0;
    }
    for (index = 0; index < left->count; index++)
    {
        if ((left->kind == T_ADT || left->kind == T_VARIANT) &&
            !token_equal(left->field_names[index], right->field_names[index]))
        {
            return 0;
        }
        if (!same_shape(c, left->fields[index], right->fields[index], path))
        {
            return 0;
        }
    }
    return 1;
}


/* EN: Check structural equality for backreferences, including recursive module signatures.
 * RU: Проверить равенство для обратных ссылок, включая рекурсивные сигнатуры модулей. */
static int same_shape(Compiler *c, const Type *left, const Type *right, const ShapePair *path)
{
    unsigned index;
    ShapePair pair = {left, right, path};
    if (left == right)
    {
        return 1;
    }
    if (!left || !right || left->kind != right->kind || left->tag_count != right->tag_count)
    {
        return 0;
    }
    if (left->kind == T_MODULE)
    {
        for (; path; path = path->outer)
        {
            if ((path->left == left && path->right == right) || (path->left == right && path->right == left))
            {
                return 1;
            }
        }
        return same_modules(c, left->module, right->module, &pair);
    }
    if (!same_fields(c, left, right, path) || !same_shape(c, left->element, right->element, path) ||
        !same_shape(c, left->parent, right->parent, path))
    {
        return 0;
    }
    for (index = 0; index < left->tag_count; index++)
    {
        if (!token_equal(left->tags[index].name, right->tags[index].name) ||
            !same_fields(c, left->tags[index].layout, right->tags[index].layout, path))
        {
            return 0;
        }
    }
    return 1;
}


/* EN: Emit a backreference if this structural layout has already been numbered.
 * RU: Записать ссылку на уже пронумерованную структурную раскладку. */
static int backreference(Signature *signature, const Type *type)
{
    unsigned index;
    for (index = 0; index < signature->count; index++)
    {
        if (same_shape(signature->compiler, signature->seen[index], type, NULL))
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


/* EN: Append a counted name in the legacy structural spelling.
 * RU: Добавить байты имени в структурную сигнатуру. */
static void signature_name(Signature *signature, Token name)
{
    size_t index;
    for (index = 0; index < name.size; index++)
    {
        signature_byte(signature, name.text[index]);
    }
}


static void signature_type(Signature *signature, const Type *type);


/* EN: Append a callable type, including a callable contained in a module type.
 * RU: Записать тип функции, в том числе внутри сигнатуры интерфейса модуля. */
static void signature_function(Signature *signature, const Prototype *fn)
{
    unsigned index;
    signature_byte(signature, 'f');
    if (fn->variadic)
    {
        signature_byte(signature, '*');
    }
    signature_byte(signature, '(');
    for (index = 0; index < fn->count; index++)
    {
        if (index)
        {
            signature_byte(signature, ',');
        }
        signature_type(signature, fn->formals[index]);
    }
    signature_byte(signature, ')');
    signature_type(signature, fn->result);
}


/* EN: Spell the complete ordered interface, allowing references back to it.
 * RU: Записать полный упорядоченный интерфейс с возможностью обратной ссылки. */
static void signature_module(Signature *signature, Module *module)
{
    Import *ordered[IMPORT_LIMIT];
    unsigned index;
    unsigned count;
    use_full_interface(signature->compiler, module);
    count = ordered_imports(signature->compiler, module, ordered);
    signature_byte(signature, '{');
    for (index = 0; index < count; index++)
    {
        const Prototype *member = &ordered[index]->prototype;
        signature_name(signature, member->name);
        signature_byte(signature, ':');
        signature_function(signature, member);
        signature_byte(signature, ';');
    }
    signature_byte(signature, '}');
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
    if ((type->kind == T_ADT || type->kind == T_VARIANT || type->kind == T_TUPLE ||
        type->kind == T_MODULE) && backreference(signature, type))
    {
        return;
    }
    signature_byte(signature, (char)type->kind);
    if (type->kind == T_MODULE)
    {
        signature_module(signature, type->module);
        return;
    }
    if (type->element)
    {
        signature_type(signature, type->element);
    }
    if (!type->count && !type->tag_count && !type->parent)
    {
        return;
    }
    signature_byte(signature, '(');
    {
        unsigned first = type->parent ? type->parent->count : 0;
        for (index = first; index < type->count; index++)
        {
            if (index != first)
            {
                signature_byte(signature, ',');
            }
            if (type->kind == T_ADT || type->kind == T_VARIANT)
            {
                signature_name(signature, type->field_names[index]);
                signature_byte(signature, ':');
            }
            signature_type(signature, type->fields[index]);
        }
    }
    for (index = 0; index < type->tag_count; index++)
    {
        const PickTag *tag = &type->tags[index];
        signature_byte(signature, ',');
        signature_name(signature, tag->name);
        signature_byte(signature, '=');
        signature_byte(signature, '>');
        signature_type(signature, tag->layout);
    }
    signature_byte(signature, ')');
    if (type->parent)
    {
        signature_type(signature, type->parent);
    }
}


/* EN: Fill the callable's linkage signature, or diagnose an unsupported ABI shape.
 * RU: Заполнить сигнатуру связывания либо указать неподдержанный тип ABI. */
int sign_function(Compiler *c, Site site, Prototype *fn)
{
    Signature signature = {.compiler = c};
    signature_function(&signature, fn);
    if (c->error[0] || signature.used == sizeof(signature.text))
    {
        compiler_error(c, site, "unsupported or oversized linkage type signature");
        return 0;
    }
    fn->signature = native_signature(signature.text, signature.used);
    return 1;
}
