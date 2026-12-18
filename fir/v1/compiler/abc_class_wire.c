/* Copyright (c) 2026 bhgv
 * EN: Encode class activation, traits and bodies in ABC wire order.
 * RU: Записать активацию класса, члены и тела в порядке формата ABC.
 */
#include "abc_internal.h"
#include "abc_opcodes.h"
#include "fir_abc_names.h"
#include <stdlib.h>
#include <math.h>

#define ABC_CLASS_SEALED 1U        /* No dynamic instance slots. / Экземпляр без динамических полей. */
#define ABC_CLASS_FINAL 2U         /* No authored subclasses. / Запрет производных классов. */
#define ABC_CLASS_INTERFACE 4U     /* Abstract interface. / Абстрактный интерфейс. */
#define ABC_CLASS_PROTECTED 8U     /* Instance has protected namespace. / Есть пространство protected. */
#define ABC_TRAIT_SLOT 0U         /* Typed mutable field. / Изменяемое типизированное поле. */
#define ABC_TRAIT_METHOD 1U        /* Instance method. / Метод экземпляра. */
#define ABC_TRAIT_GETTER 2U        /* Read accessor. / Аксессор чтения. */
#define ABC_TRAIT_SETTER 3U        /* Write accessor. / Аксессор записи. */
#define ABC_TRAIT_FINAL 0x10U      /* Method disallows derived overrides. / Запрет переопределения. */
#define ABC_TRAIT_OVERRIDE 0x20U   /* Method replaces a base trait. / Переопределение. */
#define ABC_TRAIT_CLASS 4U         /* Script class declaration. / Декларация класса. */
#define ABC_TRAIT_CONST 6U         /* Read-only slot. / Поле только для чтения. */
#define ABC_CONSTANT_UNDEFINED 0x00U /* Immediate undefined. / Непосредственное undefined. */
#define ABC_CONSTANT_STRING 0x01U  /* UTF-8 pool default. / Начальное значение из пула UTF-8. */
#define ABC_CONSTANT_INT 0x03U     /* Signed pool default. / Начальное знаковое целое. */
#define ABC_CONSTANT_UINT 0x04U    /* Unsigned pool default. / Начальное беззнаковое целое. */
#define ABC_CONSTANT_DOUBLE 0x06U  /* Double pool default. / Начальное значение из пула double. */
#define ABC_CONSTANT_FALSE 0x0aU   /* Immediate false. / Непосредственное false. */
#define ABC_CONSTANT_TRUE 0x0bU    /* Immediate true. / Непосредственное true. */
#define ABC_CONSTANT_NULL 0x0cU    /* Immediate null. / Непосредственное null. */


/* EN: Fill the script initializer's owned instruction buffer with the scope
 * chain captured by newclass. Bind the resulting class on the script object.
 * RU: Записать в буфер инициализатора цепочку областей для newclass
 * и привязать созданный класс к объекту скрипта. */
static void class_activation(FirAbcBuffer *code, const FirAbcProgram *program)
{
    fir_abc_byte(code, ABC_THIS);
    fir_abc_byte(code, ABC_PUSH_SCOPE);
    fir_abc_byte(code, ABC_SCOPE_OBJECT);
    fir_abc_byte(code, 0);
    for (unsigned i = 0; i < program->class_scope_count; ++i)
    {
        fir_abc_operand(code, ABC_GET_LEX, program->class_scopes[i]);
        fir_abc_byte(code, ABC_PUSH_SCOPE);
    }
    if (program->base == FIR_ABC_INTERFACE)
    {
        fir_abc_byte(code, ABC_PUSH_NULL);
    }
    else
    {
        fir_abc_operand(code, ABC_GET_LEX, program->class_scopes[program->class_scope_count - 1]);
    }
    fir_abc_operand(code, ABC_NEW_CLASS, 0);
    for (unsigned i = 0; i < program->class_scope_count; ++i)
    {
        fir_abc_byte(code, ABC_POP_SCOPE);
    }
    fir_abc_operand(code, ABC_INIT_PROPERTY, program->exported);
    fir_abc_byte(code, ABC_RETURN);
}


/* EN/RU: See abc_internal.h. / См. abc_internal.h. */
int fir_abc_formals(FirAbcProgram *program, unsigned *names, const FirAbcType *types, unsigned total)
{
    if (total > FIR_AS_ARGUMENTS)
    {
        return 0;
    }
    for (unsigned i = 0; i < total; ++i)
    {
        switch (types[i].kind)
        {
        case T_F64:
            names[i] = program->number;
            break;
        case T_BOOL:
            names[i] = fir_abc_qname(program, "Boolean");
            break;
        case T_STRING:
            names[i] = fir_abc_qname(program, "String");
            break;
        case T_I32:
            names[i] = fir_abc_qname(program, "int");
            break;
        case T_ABC_UINT:
            names[i] = fir_abc_qname(program, "uint");
            break;
        case T_ABC_CLASS:
            if (!memchr(types[i].name, 0, FIR_TEXT) || !fir_abc_name(types[i].name))
            {
                return 0;
            }
            names[i] = fir_abc_qname(program, types[i].name);
            break;
        case T_ANY:
            names[i] = 0;
            break;
        default:
            return 0;
        }
    }
    return 1;
}


/* EN/RU: See abc_internal.h. / См. abc_internal.h. */
int fir_abc_defaults(FirAbcProgram *program, FirAbcEncodedDefaults *options,
    const FirAbcType *types, unsigned total, unsigned count, const FirAbcDefault *values)
{
    if (count > total || total > FIR_AS_ARGUMENTS)
    {
        return 0;
    }
    options->count = count;
    for (unsigned i = 0; i < count; ++i)
    {
        const FirAbcDefault *value = &values[i];
        const FirType type = types[total - count + i].kind;
        if (!fir_abc_default_matches(type, value->kind) ||
            (value->kind == FIR_ABC_DEFAULT_NUMBER && !fir_abc_default_number_fits(type, value->number)))
        {
            return 0;
        }
        options->values[i] = 0;
        switch (value->kind)
        {
        case FIR_ABC_DEFAULT_NUMBER:
            if (type == T_I32)
            {
                options->kinds[i] = ABC_CONSTANT_INT;
                fir_abc_uint(&program->ints, (uint32_t)(int32_t)value->number);
                options->values[i] = ++program->int_count;
            }
            else if (type == T_ABC_UINT)
            {
                options->kinds[i] = ABC_CONSTANT_UINT;
                fir_abc_uint(&program->uints, (uint32_t)value->number);
                options->values[i] = ++program->uint_count;
            }
            else
            {
                options->kinds[i] = ABC_CONSTANT_DOUBLE;
                options->values[i] = fir_abc_double(program, value->number);
            }
            break;
        case FIR_ABC_DEFAULT_STRING:
            if (!memchr(value->text, 0, sizeof(value->text)))
            {
                return 0;
            }
            options->kinds[i] = ABC_CONSTANT_STRING;
            options->values[i] = fir_abc_string(program, value->text);
            break;
        case FIR_ABC_DEFAULT_FALSE:
            options->kinds[i] = ABC_CONSTANT_FALSE;
            break;
        case FIR_ABC_DEFAULT_TRUE:
            options->kinds[i] = ABC_CONSTANT_TRUE;
            break;
        case FIR_ABC_DEFAULT_NULL:
            options->kinds[i] = ABC_CONSTANT_NULL;
            break;
        case FIR_ABC_DEFAULT_UNDEFINED:
            options->kinds[i] = ABC_CONSTANT_UNDEFINED;
            break;
        default:
            return 0;
        }
    }
    return 1;
}


/* EN/RU: See abc_internal.h. / См. abc_internal.h. */
void fir_abc_method_options(FirAbcBuffer *file, const FirAbcEncodedDefaults *options, unsigned body_flags)
{
    const unsigned has_optional = 0x08U; /* ABC method_info HAS_OPTIONAL. */
    fir_abc_byte(file, body_flags | (options->count ? has_optional : 0));
    if (options->count)
    {
        fir_abc_uint(file, options->count);
        for (unsigned i = 0; i < options->count; ++i)
        {
            fir_abc_uint(file, options->values[i]);
            fir_abc_byte(file, options->kinds[i]);
        }
    }
}


/* EN: Append authored method signatures after the initializer signatures.
 * RU: Записать сигнатуры методов вслед за сигнатурами инициализаторов. */
static void method_signatures(FirAbcBuffer *file, const FirAbcProgram *program)
{
    const unsigned char signature[] = {0, 0, 0, 0}; /* Parameters, result, name and flags. */
    fir_abc_uint(file, ABC_DOCUMENT_INITIALIZERS + program->method_count);
    fir_abc_bytes(file, signature, sizeof(signature));
    const FirAbcEncodedDefaults none = {0};
    fir_abc_uint(file, 0);
    fir_abc_uint(file, 0);
    fir_abc_uint(file, 0);
    fir_abc_method_options(file, &none, program->class_init.flags);
    fir_abc_uint(file, program->constructor_parameters);
    fir_abc_uint(file, 0);
    for (unsigned i = 0; i < program->constructor_parameters; ++i)
    {
        fir_abc_uint(file, program->root_parameters[i]);
    }
    fir_abc_byte(file, 0);
    fir_abc_method_options(file, &program->root_defaults, program->root.flags);
    for (size_t i = 0; program->document && i < program->document->count; ++i)
    {
        const FirAbcClassMember *member = &program->document->members[i];
        if (member->body || member->abstract_member)
        {
            fir_abc_uint(file, member->parameters);
            fir_abc_uint(file, program->members[i].type);
            for (unsigned param = 0; param < member->parameters; ++param)
            {
                fir_abc_uint(file, program->members[i].parameters[param]);
            }
            fir_abc_uint(file, program->members[i].label);
            const unsigned flags = program->members[i].body.flags;
            fir_abc_method_options(file, &program->members[i].defaults,
                flags | (member->rest_parameter ? ABC_METHOD_NEED_REST : 0U));
        }
    }
}


/* EN: Append one trait table with checked indices and typed slot defaults.
 * RU: Записать таблицу членов с проверенными индексами и начальными значениями. */
static void member_traits(FirAbcBuffer *file, const FirAbcProgram *program, int statics)
{
    const size_t count = program->document ? program->document->count : 0;
    uint32_t included = 0;
    for (size_t i = 0; i < count; ++i)
    {
        if (program->document->members[i].static_member == statics && !program->document->members[i].closure_member)
        {
            ++included;
        }
    }
    fir_abc_uint(file, included);
    for (size_t i = 0; i < count; ++i)
    {
        const FirAbcClassMember *member = &program->document->members[i];
        if (member->static_member != statics || member->closure_member)
        {
            continue;
        }
        const FirAbcEncodedMember *encoded = &program->members[i];
        const unsigned metadata_flag = member->metadata.count ? ABC_TRAIT_METADATA : 0U;
        fir_abc_uint(file, encoded->name);
        if (member->body || member->abstract_member)
        {
            const unsigned trait = member->accessor == FIR_ABC_ACCESSOR_GET ? ABC_TRAIT_GETTER :
                member->accessor == FIR_ABC_ACCESSOR_SET ? ABC_TRAIT_SETTER : ABC_TRAIT_METHOD;
            fir_abc_byte(file, trait | metadata_flag | (member->override_member ? ABC_TRAIT_OVERRIDE : 0U) |
                (member->final_member ? ABC_TRAIT_FINAL : 0U));
            fir_abc_uint(file, 0); /* Automatic dispatch id. / Автоматический идентификатор. */
            fir_abc_uint(file, encoded->index);
        }
        else
        {
            fir_abc_byte(file, metadata_flag | (member->constant_member ? ABC_TRAIT_CONST : ABC_TRAIT_SLOT));
            fir_abc_uint(file, encoded->index);
            fir_abc_uint(file, encoded->type);
            fir_abc_uint(file, encoded->default_value);
            if (encoded->default_value)
            {
                fir_abc_byte(file, encoded->default_kind);
            }
        }
        fir_abc_write_trait_metadata(file, member->metadata);
    }
}


/* EN: Append one class and its script trait after serializing method signatures.
 * RU: Записать класс и член скрипта после сигнатур методов. */
static void declarations(FirAbcBuffer *file, const FirAbcProgram *program)
{
    method_signatures(file, program);
    fir_abc_write_metadata(file, program);
    fir_abc_uint(file, 1); /* One instance and one class. / Один экземпляр и класс. */
    fir_abc_uint(file, program->exported);
    const int interface_type = program->base == FIR_ABC_INTERFACE;
    fir_abc_uint(file, interface_type ? 0 : program->class_scopes[program->class_scope_count - 1]);
    fir_abc_byte(file, (program->dynamic_class ? 0 : ABC_CLASS_SEALED) | (interface_type ? ABC_CLASS_INTERFACE :
        program->final_class ? ABC_CLASS_FINAL : 0) | (program->protected_space ? ABC_CLASS_PROTECTED : 0));
    if (program->protected_space)
    {
        fir_abc_uint(file, program->protected_space);
    }
    fir_abc_uint(file, program->interface_count);
    for (unsigned i = 0; i < program->interface_count; ++i)
    {
        fir_abc_uint(file, program->interfaces[i]);
    }
    fir_abc_uint(file, ABC_INSTANCE_INITIALIZER);
    member_traits(file, program, 0);
    fir_abc_uint(file, ABC_CLASS_INITIALIZER);
    member_traits(file, program, 1);
    fir_abc_uint(file, 1); /* One script. / Один скрипт. */
    fir_abc_uint(file, ABC_SCRIPT_INITIALIZER);
    fir_abc_uint(file, 1); /* One exported class trait. / Один экспортируемый член. */
    fir_abc_uint(file, program->exported);
    const FirAbcMetadataRange metadata = program->metadata ? program->metadata->exported : (FirAbcMetadataRange){0};
    fir_abc_byte(file, ABC_TRAIT_CLASS | (metadata.count ? ABC_TRAIT_METADATA : 0U));
    fir_abc_uint(file, 1); /* Slot in the script object. / Ячейка объекта скрипта. */
    fir_abc_uint(file, 0); /* Class table index. / Индекс в таблице классов. */
    fir_abc_write_trait_metadata(file, metadata);
}


/* EN/RU: See abc_internal.h. / См. abc_internal.h. */
void fir_abc_class(FirAbcBuffer *file, const FirAbcProgram *program)
{
    FirAbcBuffer entry = {0};
    class_activation(&entry, program);
    if (entry.failed)
    {
        file->failed = 1;
    }
    declarations(file, program);
    const unsigned char class_init[] = {ABC_RETURN}; /* Empty static initializer. / Пустой инициализатор. */
    const unsigned script_depth = 1 + program->class_scope_count;
    const unsigned instance_depth = script_depth + 1;
    const int interface_type = program->base == FIR_ABC_INTERFACE;
    fir_abc_uint(file, interface_type ? 2 : ABC_DOCUMENT_INITIALIZERS + program->method_count);
    fir_abc_body(file, ABC_SCRIPT_INITIALIZER, 2, 1, 0, script_depth, entry.data, entry.size, NULL);
    const FirAbcBody *initialization = &program->class_init;
    fir_abc_body(file, ABC_CLASS_INITIALIZER, initialization->stack, initialization->code.size ? initialization->locals : 1,
        script_depth, script_depth, initialization->code.size ? initialization->code.data : class_init,
        initialization->code.size ? initialization->code.size : sizeof(class_init), &initialization->tables);
    if (!interface_type)
    {
        fir_abc_body(file, ABC_INSTANCE_INITIALIZER, program->root.stack, program->root.locals,
            instance_depth, instance_depth + 1, program->root.code.data, program->root.code.size, &program->root.tables);
    }
    for (size_t i = 0; program->document && i < program->document->count; ++i)
    {
        const FirAbcEncodedMember *encoded = &program->members[i];
        const FirAbcBody *body = &encoded->body;
        if (body->code.size)
        {
            const unsigned closure = program->document->members[i].closure_member != 0;
            fir_abc_body(file, encoded->index, body->stack, body->locals,
                instance_depth + closure, instance_depth + 1, body->code.data, body->code.size, &body->tables);
        }
    }
    free(entry.data);
}
