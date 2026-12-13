/* Copyright (c) 2026 bhgv
 * EN: Encode the AVM2 declaration and activation of a native AS3 document class.
 * RU: Записать декларацию и активацию класса документа нативного AS3 в AVM2.
 */
#include "abc_internal.h"
#include "abc_class_lookup.h"
#include "fir_abc_names.h"
#include "abc_opcodes.h"
#include "fir_abc_display.h"
#include "source_line.h"
#include <math.h>
#include <stdlib.h>

#define ABC_CLASS_SEALED 1U        /* No dynamic instance slots. / Экземпляр без динамических полей. */
#define ABC_CLASS_FINAL 2U         /* No authored subclasses. / Запрет производных классов. */
#define ABC_CLASS_INTERFACE 4U     /* Abstract interface. / Абстрактный интерфейс. */
#define ABC_TRAIT_NUMBER_SLOT 0U   /* Typed mutable field. / Изменяемое типизированное поле. */
#define ABC_TRAIT_METHOD 1U        /* Instance method. / Метод экземпляра. */
#define ABC_TRAIT_OVERRIDE 0x20U   /* Method replaces a base trait. / Переопределение. */
#define ABC_TRAIT_CLASS 4U         /* Script class declaration. / Декларация класса. */
#define ABC_CONSTANT_DOUBLE 0x06U  /* Double pool default. / Начальное значение из пула double. */
#define ABC_SCRIPT_INITIALIZER 0U  /* Script method index. / Индекс метода скрипта. */
#define ABC_CLASS_INITIALIZER 1U   /* Static initialization. / Статический инициализатор. */
#define ABC_INSTANCE_INITIALIZER 2U /* Document constructor. / Конструктор документа. */
#define ABC_DOCUMENT_INITIALIZERS 3U /* Script, class and instance initializers. / Три инициализатора. */


/* EN/RU: See abc_internal.h. / См. abc_internal.h. */
int fir_abc_class_names(FirAbcProgram *program, const FirAbcClassSource *source)
{
    if (program->base == FIR_ABC_INTERFACE)
    {
        return source && !source->parent && !program->final_class;
    }
    const char *names[FIR_ABC_DISPLAY_DEPTH] = {
        "Object", "flash.events.EventDispatcher", "flash.display.DisplayObject",
        "flash.display.InteractiveObject", "flash.display.DisplayObjectContainer",
        "flash.display.Sprite", "flash.display.MovieClip"
    };
    program->class_scope_count = program->base == FIR_ABC_OBJECT ? 1 :
        FIR_ABC_DISPLAY_DEPTH - (program->base == FIR_ABC_SPRITE);
    for (unsigned i = 0; i < program->class_scope_count; ++i)
    {
        program->class_scopes[i] = fir_abc_qname(program, names[i]);
    }
    const FirAbcClassSource *ancestors[FIR_ABC_CLASS_SCOPES];
    unsigned count = 0;
    for (const FirAbcClassSource *parent = source ? source->parent : NULL; parent; parent = parent->parent)
    {
        if (program->class_scope_count + count + 2U >= FIR_ABC_CLASS_SCOPES ||
            !parent->qualified_name || !fir_abc_name(parent->qualified_name) || !fir_abc_class_table(parent))
        {
            return 0;
        }
        ancestors[count++] = parent;
    }
    while (count)
    {
        program->class_scopes[program->class_scope_count++] =
            fir_abc_qname(program, ancestors[--count]->qualified_name);
    }
    return 1;
}


/* EN/RU: See abc_internal.h. / См. abc_internal.h. */
unsigned fir_abc_member_index(FirAbcProgram *program, const char *name)
{
    const FirAbcClassMember *member = fir_abc_class_member(program->document, name);
    if (member)
    {
        return program->members[member - program->document->members].name;
    }
    return fir_abc_inherited_member(program->document, name) ? fir_abc_qname(program, name) : 0;
}


/* EN: Check each override against the linked public declaration once per class.
 * RU: Проверить переопределения по публичным объявлениям баз один раз на класс. */
static int overrides(const FirAbcClassSource *source, FirSourceDiagnostic *diagnostic,
    char *error, size_t capacity)
{
    for (size_t i = 0; i < source->count; ++i)
    {
        const FirAbcClassMember *member = &source->members[i];
        const FirAbcClassMember *parent = member->private_member ? NULL :
            fir_abc_inherited_member(source, member->name);
        if (member->override_member ?
            (!parent || !parent->body || !member->body || member->type != parent->type ||
                member->parameters != parent->parameters) : parent != NULL)
        {
            diagnostic->kind = FIR_DIAG_SEMANTIC;
            diagnostic->has_location = member->line != 0;
            diagnostic->line = member->line;
            if (error && capacity)
            {
                snprintf(error, capacity, "%s: %s", member->override_member ?
                    "invalid AS3 override" : "AS3 base member requires a matching override", member->name);
            }
            return 0;
        }
    }
    return 1;
}


/* EN: Allocate all trait pool indices before lowering references to the class.
 * The table lends its names and streams. Return zero on malformed declarations.
 * RU: Сформировать индексы членов до трансляции ссылок на класс.
 * Таблица заимствуется. Вернуть ноль при неверных декларациях. */
static int member_names(FirAbcProgram *program, const char *class_name, const FirAbcClassSource *source)
{
    if (!fir_abc_class_table(source))
    {
        return 0;
    }
    program->document = source;
    if (!source->count)
    {
        return 1;
    }
    program->members = calloc(source->count, sizeof(*program->members));
    if (!program->members)
    {
        return 0;
    }
    program->number = fir_abc_qname(program, "Number");
    program->void_type = fir_abc_qname(program, "void");
    const int interface_type = program->base == FIR_ABC_INTERFACE;
    const unsigned interface_space = interface_type ? fir_abc_interface_space(program, class_name) : 0;
    unsigned private_space = 0, slots = 0;
    for (size_t i = 0; i < source->count; ++i)
    {
        const FirAbcClassMember *member = &source->members[i];
        FirAbcEncodedMember *encoded = &program->members[i];
        const int method = member->body != NULL || member->abstract_member;
        if (!memchr(member->name, 0, sizeof(member->name)) || !fir_abc_member_name(member->name) ||
            fir_abc_class_member(source, member->name) != member ||
            (interface_type != !!member->abstract_member) ||
            (interface_type && (member->body || member->private_member || member->override_member)) ||
            (method ? (member->type != T_F64 && member->type != T_VOID) ||
                member->parameters > FIR_AS_ARGUMENTS || member->has_default :
                member->type != T_F64 || member->parameters ||
                    (member->has_default && !isfinite(member->default_number))))
        {
            return 0;
        }
        if (interface_type)
        {
            encoded->name = fir_abc_name_in(program, member->name, interface_space);
        }
        else if (member->private_member)
        {
            if (!private_space)
            {
                private_space = fir_abc_private_space(program, class_name);
            }
            encoded->name = fir_abc_name_in(program, member->name, private_space);
        }
        else
        {
            encoded->name = fir_abc_qname(program, member->name);
        }
        if (method)
        {
            encoded->label = fir_abc_string(program, member->name);
            encoded->index = ABC_DOCUMENT_INITIALIZERS + program->method_count++;
        }
        else
        {
            encoded->index = source->parent ? 0 : ++slots;
            if (member->has_default)
            {
                encoded->default_value = fir_abc_double(program, member->default_number);
            }
        }
    }
    return 1;
}


/* EN: Lower one already verified body and transfer its code into its final owner.
 * RU: Выпустить проверенное тело и передать его код окончательному владельцу. */
static int capture_body(FirAbcProgram *program, FirAbcBody *body, const FirModule *module,
    char *error, size_t capacity)
{
    program->branch_count = 0;
    program->stack = 2;
    if (!fir_abc_lower(program, module, error, capacity))
    {
        return 0;
    }
    body->code = program->code;
    body->stack = program->stack;
    body->locals = (unsigned)module->value_count + 1 + program->parameters;
    memset(&program->code, 0, sizeof(program->code));
    return 1;
}


/* EN: Check the borrowed constructor's one base dispatch against its resolved signature.
 * RU: Сверить единственный вызов базы в конструкторе с разрешённой сигнатурой. */
static int constructor_signature(FirAbcProgram *program, const FirModule *module,
    const FirAbcDocumentLink *link, char *error, size_t capacity)
{
    unsigned calls = 0, arity = 0, line = 0, call_line = 0;
    for (int i = 0; i < module->count; ++i)
    {
        const FirInstruction *ins = &module->instructions[i];
        if (ins->removed)
        {
            continue;
        }
        fir_source_line(module, ins, &line);
        if (ins->op == O_ABC_INVOKE && !strcmp(ins->text, FIR_ABC_SUPER_OPERAND))
        {
            ++calls;
            arity = fir_abc_arguments(module, ins->b, NULL);
            call_line = line;
        }
    }
    const FirAbcClassSource *source = link ? link->source : NULL;
    const unsigned required = source && source->parent ? source->parent->constructor_parameters : 0;
    program->constructor_parameters = source ? source->constructor_parameters : 0;
    program->explicit_super = calls != 0;
    if (calls <= 1 && arity == required && program->constructor_parameters <= FIR_AS_ARGUMENTS)
    {
        if (program->constructor_parameters)
        {
            program->number = fir_abc_qname(program, "Number");
        }
        return 1;
    }
    if (link)
    {
        link->diagnostic->kind = FIR_DIAG_SEMANTIC;
        link->diagnostic->has_location = 1;
        link->diagnostic->line = call_line ? call_line : 1;
    }
    if (error && capacity)
    {
        snprintf(error, capacity, "wrong argument count for AS3 superclass constructor");
    }
    return 0;
}


/* EN/RU: See abc_internal.h. / См. abc_internal.h. */
int fir_abc_class_bodies(FirAbcProgram *program, FirModule *workspace, const FirAbcSourceUnit *unit,
    const FirAbcDocumentLink *link, char *error, size_t capacity)
{
    if (link && !member_names(program, unit->exported, link->source))
    {
        if (error && capacity)
        {
            snprintf(error, capacity, "invalid AS3 class member metadata");
        }
        return 0;
    }
    if (program->base == FIR_ABC_INTERFACE)
    {
        return 1;
    }
    if (link && !overrides(link->source, link->diagnostic, error, capacity))
    {
        return 0;
    }
    program->constructor = 1;
    if (!constructor_signature(program, workspace, link, error, capacity))
    {
        return 0;
    }
    program->parameters = program->constructor_parameters;
    if (!capture_body(program, &program->root, workspace, error, capacity))
    {
        return 0;
    }
    program->constructor = 0;
    for (size_t i = 0; link && i < link->source->count; ++i)
    {
        const FirAbcClassMember *member = &link->source->members[i];
        if (!member->body)
        {
            continue;
        }
        program->parameters = member->parameters;
        program->number_result = member->type == T_F64;
        if (fseek(member->body, 0, SEEK_SET) || !fir_parse(member->body, workspace, error, capacity) ||
            !fir_verify(workspace, error, capacity) ||
            !fir_abc_check_class_links(workspace, unit, link->source, link->providers, link->count,
                link->diagnostic, error, capacity) ||
            (link->optimize && !fir_optimise(workspace, error, capacity)) ||
            !capture_body(program, &program->members[i].body, workspace, error, capacity))
        {
            return 0;
        }
    }
    return 1;
}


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


/* EN: Append authored method signatures after the initializer signatures.
 * RU: Записать сигнатуры методов вслед за сигнатурами инициализаторов. */
static void method_signatures(FirAbcBuffer *file, const FirAbcProgram *program)
{
    const unsigned char signature[] = {0, 0, 0, 0}; /* Parameters, result, name and flags. */
    fir_abc_uint(file, ABC_DOCUMENT_INITIALIZERS + program->method_count);
    fir_abc_bytes(file, signature, sizeof(signature));
    fir_abc_bytes(file, signature, sizeof(signature));
    fir_abc_uint(file, program->constructor_parameters);
    fir_abc_uint(file, 0);
    for (unsigned i = 0; i < program->constructor_parameters; ++i)
    {
        fir_abc_uint(file, program->number);
    }
    fir_abc_byte(file, 0);
    fir_abc_byte(file, 0);
    for (size_t i = 0; program->document && i < program->document->count; ++i)
    {
        const FirAbcClassMember *member = &program->document->members[i];
        if (member->body || member->abstract_member)
        {
            fir_abc_uint(file, member->parameters);
            fir_abc_uint(file, member->type == T_F64 ? program->number : program->void_type);
            for (unsigned param = 0; param < member->parameters; ++param)
            {
                fir_abc_uint(file, program->number);
            }
            fir_abc_uint(file, program->members[i].label);
            fir_abc_byte(file, 0);
        }
    }
}


/* EN: Append declared instance traits with checked indices and typed slot defaults.
 * RU: Записать члены экземпляра с проверенными индексами и начальными значениями. */
static void instance_traits(FirAbcBuffer *file, const FirAbcProgram *program)
{
    const size_t count = program->document ? program->document->count : 0;
    fir_abc_uint(file, (uint32_t)count);
    for (size_t i = 0; i < count; ++i)
    {
        const FirAbcEncodedMember *encoded = &program->members[i];
        fir_abc_uint(file, encoded->name);
        if (program->document->members[i].body || program->document->members[i].abstract_member)
        {
            fir_abc_byte(file, ABC_TRAIT_METHOD |
                (program->document->members[i].override_member ? ABC_TRAIT_OVERRIDE : 0U));
            fir_abc_uint(file, 0); /* Automatic dispatch id. / Автоматический идентификатор. */
            fir_abc_uint(file, encoded->index);
        }
        else
        {
            fir_abc_byte(file, ABC_TRAIT_NUMBER_SLOT);
            fir_abc_uint(file, encoded->index);
            fir_abc_uint(file, program->number);
            fir_abc_uint(file, encoded->default_value);
            if (encoded->default_value)
            {
                fir_abc_byte(file, ABC_CONSTANT_DOUBLE);
            }
        }
    }
}


/* EN: Append one class and its script trait after serializing method signatures.
 * RU: Записать класс и член скрипта после сигнатур методов. */
static void declarations(FirAbcBuffer *file, const FirAbcProgram *program)
{
    method_signatures(file, program);
    fir_abc_uint(file, 0); /* No metadata. / Без метаданных. */
    fir_abc_uint(file, 1); /* One instance and one class. / Один экземпляр и класс. */
    fir_abc_uint(file, program->exported);
    const int interface_type = program->base == FIR_ABC_INTERFACE;
    fir_abc_uint(file, interface_type ? 0 : program->class_scopes[program->class_scope_count - 1]);
    fir_abc_byte(file, ABC_CLASS_SEALED | (interface_type ? ABC_CLASS_INTERFACE :
        program->final_class ? ABC_CLASS_FINAL : 0));
    fir_abc_uint(file, program->interface_count);
    for (unsigned i = 0; i < program->interface_count; ++i)
    {
        fir_abc_uint(file, program->interfaces[i]);
    }
    fir_abc_uint(file, ABC_INSTANCE_INITIALIZER);
    instance_traits(file, program);
    fir_abc_uint(file, ABC_CLASS_INITIALIZER);
    fir_abc_uint(file, 0); /* No static traits. / Без статических членов. */
    fir_abc_uint(file, 1); /* One script. / Один скрипт. */
    fir_abc_uint(file, ABC_SCRIPT_INITIALIZER);
    fir_abc_uint(file, 1); /* One exported class trait. / Один экспортируемый член. */
    fir_abc_uint(file, program->exported);
    fir_abc_byte(file, ABC_TRAIT_CLASS);
    fir_abc_uint(file, 1); /* Slot in the script object. / Ячейка объекта скрипта. */
    fir_abc_uint(file, 0); /* Class table index. / Индекс в таблице классов. */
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
    fir_abc_body(file, ABC_SCRIPT_INITIALIZER, 2, 1, 0, script_depth, entry.data, entry.size);
    fir_abc_body(file, ABC_CLASS_INITIALIZER, 0, 1, script_depth, script_depth, class_init, sizeof(class_init));
    if (!interface_type)
    {
        fir_abc_body(file, ABC_INSTANCE_INITIALIZER, program->root.stack, program->root.locals,
            instance_depth, instance_depth + 1, program->root.code.data, program->root.code.size);
    }
    for (size_t i = 0; program->document && i < program->document->count; ++i)
    {
        const FirAbcEncodedMember *encoded = &program->members[i];
        const FirAbcBody *body = &encoded->body;
        if (body->code.size)
        {
            fir_abc_body(file, encoded->index, body->stack, body->locals,
                instance_depth, instance_depth + 1, body->code.data, body->code.size);
        }
    }
    free(entry.data);
}
