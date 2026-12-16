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
    if (program->base == FIR_ABC_SIMPLEBUTTON)
    {
        names[4] = "flash.display.SimpleButton";
        program->class_scope_count = 5;
    }
    if (program->base == FIR_ABC_ARRAY)
    {
        names[1] = "Array";
        program->class_scope_count = 2;
    }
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
unsigned fir_abc_member_index(FirAbcProgram *program, const char *name, int write)
{
    const char *error = NULL;
    const FirAbcClassMember *member = fir_abc_resolve_member(program->document, name, write,
        fir_abc_member(name), &error);
    if (!member)
    {
        return 0;
    }
    if (fir_abc_class_member(program->document, member->name, write, 0, 0) == member)
    {
        return program->members[member - program->document->members].name;
    }
    if (member->visibility == FIR_ABC_PROTECTED)
    {
        const FirAbcClassSource *owner = NULL;
        if (fir_abc_inherited_member(program->document, member->name, write, &member->visibility, &owner) != member)
        {
            return 0;
        }
        const char *name = owner->binary_protected_uri ? owner->binary_protected_uri : owner->qualified_name;
        return fir_abc_name_in(program, member->name, fir_abc_protected_space(program, name,
            owner->binary_protected_uri != NULL));
    }
    if (member->visibility == FIR_ABC_INTERNAL)
    {
        return fir_abc_name_in(program, member->name,
            fir_abc_internal_space(program, program->document->qualified_name));
    }
    return fir_abc_authored_name(program, member->name);
}


/* EN: Check each override against a linked declaration with the same visibility.
 * RU: Проверить переопределения по объявлениям баз с той же видимостью. */
static int overrides(const FirAbcClassSource *source, FirSourceDiagnostic *diagnostic,
    char *error, size_t capacity)
{
    for (size_t i = 0; i < source->count; ++i)
    {
        const FirAbcClassMember *member = &source->members[i];
        if (member->static_member)
        {
            continue;
        }
        const int write = member->accessor == FIR_ABC_ACCESSOR_SET;
        const FirAbcClassMember *parent = fir_abc_inherited_member(source, member->name, write, &member->visibility, NULL);
        const FirAbcClassMember *other = fir_abc_inherited_member(source, member->name, !write, &member->visibility, NULL);
        if ((parent != other && !fir_abc_accessor_pair(member->accessor, member->visibility, other)) ||
            (member->override_member ?
            (!fir_abc_member_callable(parent) || parent->final_member ||
                fir_abc_member_variadic(parent) != fir_abc_member_variadic(member) ||
                !member->body || !fir_abc_same_type(&member->type, &parent->type) ||
                member->parameters != parent->parameters || member->defaults.count < parent->defaults.count ||
                !fir_abc_same_formals(member->parameter_types, parent->parameter_types, member->parameters) ||
                member->accessor != parent->accessor) : parent != NULL))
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
    unsigned private_space = 0, internal_space = 0, slots = 0, static_slots = 0;
    for (size_t i = 0; i < source->count; ++i)
    {
        const FirAbcClassMember *member = &source->members[i];
        FirAbcEncodedMember *encoded = &program->members[i];
        if (!memchr(member->name, 0, sizeof(member->name)) || !fir_abc_member_name(member->name) ||
            ((interface_type || member->visibility != FIR_ABC_VISIBLE) && fir_abc_member_namespace(member->name)))
        {
            return 0;
        }
        const int write = member->accessor == FIR_ABC_ACCESSOR_SET;
        const int method = member->body != NULL || member->abstract_member;
        const FirAbcClassMember *other = fir_abc_class_member(source, member->name, !write, 0, member->static_member);
        if (fir_abc_class_member(source, member->name, write, 0, member->static_member) != member ||
            (other != member && !fir_abc_accessor_pair(member->accessor, member->visibility, other)) ||
            (write && other && !other->parameters && member->parameters == 1 &&
                !fir_abc_same_type(&other->type, &member->parameter_types[0])) ||
            !fir_abc_accessor_signature(member) || (!method && member->accessor != FIR_ABC_ACCESSOR_NONE) ||
            (interface_type != !!member->abstract_member) ||
            (interface_type && (member->body || member->visibility != FIR_ABC_VISIBLE || member->override_member ||
                member->static_member)) ||
            (member->static_member && (member->override_member || member->visibility == FIR_ABC_PROTECTED)) ||
            (member->initializer && (method || member->initial.kind != FIR_ABC_DEFAULT_NONE)) ||
            (member->constant_member && (method || (!member->initializer && member->initial.kind == FIR_ABC_DEFAULT_NONE))) ||
            (method ? member->initial.kind != FIR_ABC_DEFAULT_NONE :
                member->type.kind == T_VOID || member->parameters || member->defaults.count ||
                    (member->initial.kind == FIR_ABC_DEFAULT_NUMBER && !isfinite(member->initial.number))))
        {
            return 0;
        }
        if (member->type.kind == T_VOID)
        {
            encoded->type = program->void_type;
        }
        else if (!fir_abc_formals(program, &encoded->type, &member->type, 1))
        {
            return 0;
        }
        if (interface_type)
        {
            encoded->name = fir_abc_name_in(program, member->name, interface_space);
        }
        else if (member->visibility == FIR_ABC_PRIVATE)
        {
            if (!private_space)
            {
                private_space = fir_abc_private_space(program, class_name);
            }
            encoded->name = fir_abc_name_in(program, member->name, private_space);
        }
        else if (member->visibility == FIR_ABC_INTERNAL)
        {
            if (!internal_space)
            {
                internal_space = fir_abc_internal_space(program, class_name);
            }
            encoded->name = fir_abc_name_in(program, member->name, internal_space);
        }
        else if (member->visibility == FIR_ABC_PROTECTED)
        {
            if (!program->protected_space)
            {
                program->protected_space = fir_abc_protected_space(program, class_name, 0);
            }
            encoded->name = fir_abc_name_in(program, member->name, program->protected_space);
        }
        else
        {
            encoded->name = fir_abc_authored_name(program, member->name);
        }
        if (method)
        {
            if (!fir_abc_formals(program, encoded->parameters, member->parameter_types, member->parameters) ||
                !fir_abc_defaults(program, &encoded->defaults, member->parameter_types, member->parameters,
                    member->defaults.count, member->defaults.values))
            {
                return 0;
            }
            encoded->label = fir_abc_string(program, member->name);
            encoded->index = ABC_DOCUMENT_INITIALIZERS + program->method_count++;
        }
        else
        {
            encoded->index = member->static_member ? ++static_slots : source->parent ? 0 : ++slots;
            if (member->initial.kind != FIR_ABC_DEFAULT_NONE)
            {
                FirAbcEncodedDefaults initial;
                if (!fir_abc_defaults(program, &initial, &member->type, 1, 1, &member->initial))
                {
                    return 0;
                }
                encoded->default_kind = initial.kinds[0];
                encoded->default_value = initial.values[0];
                if (!encoded->default_value && member->initial.kind != FIR_ABC_DEFAULT_UNDEFINED)
                {
                    /* ABC reserves zero for a trait with an implicit default. */
                    encoded->default_value = encoded->default_kind;
                }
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
    body->tables = program->tables;
    memset(&program->tables, 0, sizeof(program->tables));
    body->stack = program->stack;
    body->flags = program->body_flags;
    body->locals = fir_abc_local_start(program) + (unsigned)module->value_count + (body->tables.trait_count != 0);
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
    const FirAbcClassSource *parent = source ? source->parent : NULL;
    const unsigned total = parent ? parent->constructor_parameters : 0;
    const unsigned optional = parent ? parent->constructor_defaults.count : 0;
    const int variadic = parent ? parent->constructor_variadic : program->base == FIR_ABC_ARRAY;
    program->constructor_parameters = source ? source->constructor_parameters : 0;
    program->explicit_super = calls != 0;
    if (program->constructor_parameters && !program->number)
    {
        program->number = fir_abc_qname(program, "Number");
    }
    if (calls <= 1 && optional <= total && arity >= total - optional &&
        (arity <= total || variadic) &&
        (!source || (fir_abc_formals(program, program->root_parameters, source->constructor_types,
            source->constructor_parameters) && fir_abc_defaults(program, &program->root_defaults,
                source->constructor_types, source->constructor_parameters, source->constructor_defaults.count,
                source->constructor_defaults.values))))
    {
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


/* EN: Verify a borrowed class body and report failures through its source link.
 * RU: Проверить заимствованное тело класса и вернуть ошибку с координатами исходника. */
static int prepare_body(FILE *body, FirModule *workspace, const FirAbcSourceUnit *unit,
    const FirAbcDocumentLink *link, char *error, size_t capacity)
{
    return !fseek(body, 0, SEEK_SET) && fir_parse(body, workspace, error, capacity) &&
        fir_verify(workspace, error, capacity) &&
        fir_abc_check_class_links(workspace, unit, link->source, link->providers, link->count,
            link->diagnostic, error, capacity) &&
        (!link->optimize || fir_optimise(workspace, error, capacity));
}


/* EN: Append staged slot expressions in source order. The caller retains the
 * body bounds and the code buffer. Temporaries follow the constructor formals.
 * RU: Дописать выражения полей в порядке исходника. Границы и буфер принадлежат
 * вызывающему. Временные регистры следуют за параметрами конструктора. */
static int slot_initializers(FirAbcProgram *program, FirAbcBody *body, FirModule *workspace,
    const FirAbcSourceUnit *unit, const FirAbcDocumentLink *link, int statics, char *error, size_t capacity)
{
    program->stack = body->stack < 2U ? 2U : body->stack;
    for (size_t i = 0; link && i < link->source->count; ++i)
    {
        const FirAbcClassMember *member = &link->source->members[i];
        if (!member->initializer || member->static_member != statics)
        {
            continue;
        }
        program->branch_count = 0;
        program->initializing_slot = program->members[i].name;
        if (!prepare_body(member->initializer, workspace, unit, link, error, capacity) ||
            !fir_abc_lower(program, workspace, error, capacity))
        {
            return 0;
        }
        const unsigned locals = fir_abc_local_start(program) + (unsigned)workspace->value_count;
        if (body->locals < locals)
        {
            body->locals = locals;
        }
        body->flags |= program->body_flags;
    }
    body->stack = program->stack;
    program->initializing_slot = 0;
    return 1;
}


/* EN: Finish executable initializer bodies. Instance expressions run inside the
 * constructor's scope before its evaluation of the explicit or implicit super call.
 * RU: Завершить тела инициализаторов. Выражения экземпляра выполняются в области
 * конструктора до вычисления явного или неявного вызова базы. */
static int finish_initializers(FirAbcProgram *program, FirModule *workspace, const FirAbcSourceUnit *unit,
    const FirAbcDocumentLink *link, char *error, size_t capacity)
{
    fir_abc_byte(&program->code, ABC_THIS);
    fir_abc_byte(&program->code, ABC_PUSH_SCOPE);
    if (!slot_initializers(program, &program->root, workspace, unit, link, 0, error, capacity))
    {
        return 0;
    }
    program->root.tables.prefix = (unsigned)program->code.size;
    fir_abc_bytes(&program->code, program->root.code.data, program->root.code.size);
    free(program->root.code.data);
    program->root.code = program->code;
    memset(&program->code, 0, sizeof(program->code));
    fir_abc_parameters(program, 0, NULL, 0);
    program->class_init.locals = 1;
    if (!slot_initializers(program, &program->class_init, workspace, unit, link, 1, error, capacity))
    {
        return 0;
    }
    if (program->code.size)
    {
        fir_abc_byte(&program->code, ABC_RETURN);
        program->class_init.code = program->code;
        memset(&program->code, 0, sizeof(program->code));
    }
    else
    {
        program->class_init.stack = 0;
    }
    if (program->root.code.failed || program->class_init.code.failed)
    {
        if (error && capacity)
        {
            snprintf(error, capacity, "ABC initializer code exceeds available storage");
        }
        return 0;
    }
    return 1;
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
    fir_abc_parameters(program, program->constructor_parameters, link ? link->source->constructor_types : NULL,
        link && link->source->constructor_variadic);
    if (!capture_body(program, &program->root, workspace, error, capacity))
    {
        return 0;
    }
    program->constructor = 0;
    if (!finish_initializers(program, workspace, unit, link, error, capacity))
    {
        return 0;
    }
    for (size_t i = 0; link && i < link->source->count; ++i)
    {
        const FirAbcClassMember *member = &link->source->members[i];
        if (!member->body)
        {
            continue;
        }
        fir_abc_parameters(program, member->parameters, member->parameter_types, member->rest_parameter);
        program->value_result = member->type.kind != T_VOID;
        program->closure_body = member->closure_member;
        program->closure_factory = member->closure_factory;
        if (!prepare_body(member->body, workspace, unit, link, error, capacity) ||
            !capture_body(program, &program->members[i].body, workspace, error, capacity))
        {
            return 0;
        }
    }
    return 1;
}
