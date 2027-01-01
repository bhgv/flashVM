/* Copyright (c) 2026 bhgv
 * EN: Resolve imports and verify call signatures for separately parsed AS3 units.
 * RU: Разрешать импорты и проверять сигнатуры отдельно разобранных единиц AS3.
 */
#include "fir_abc_display.h"
#include "abc_class_lookup.h"
#include "abc_internal.h"
#include "fir_abc_names.h"
#include "source_line.h"


/* EN: Search borrowed declarations for the already checked unique definition.
 * RU: Найти заранее проверенное уникальное определение в заимствованных декларациях. */
static const FirAbcSourceUnit *provider(const FirAbcSourceUnit *units, size_t count, const char *name)
{
    for (size_t i = 0; i < count; ++i)
    {
        if (!strcmp(units[i].exported, name))
        {
            return units + i;
        }
    }
    return NULL;
}


/* EN: Report one semantic error using the caller's diagnostic and message buffer.
 * RU: Записать семантическую ошибку в диагностику и буфер владельца. */
static int problem(FirSourceDiagnostic *diagnostic, char *error, size_t capacity,
    unsigned line, const FirAbcImport *span, const char *message, const char *name)
{
    diagnostic->kind = FIR_DIAG_SEMANTIC;
    diagnostic->has_location = span || line;
    diagnostic->line = span ? (size_t)span->line : line;
    diagnostic->byte_offset = span ? (size_t)span->offset : 0;
    diagnostic->byte_length = span ? span->length : 0;
    if (error && capacity)
    {
        snprintf(error, capacity, "%s: %s", message, name);
    }
    return 0;
}


/* EN: Return whether the borrowed signature accepts arity supplied arguments.
 * RU: Проверить, принимает ли заимствованная сигнатура arity аргументов. */
static int accepts_arity(unsigned arity, unsigned total, unsigned optional, int variadic)
{
    return optional <= total && arity >= total - optional && (variadic || arity <= total);
}


/* EN: Check an authored member reference and its argument count and result use.
 * The verified FIR owns the argument chain. Return the first error or NULL.
 * RU: Сверить ссылку на член, число аргументов и использование результата.
 * Цепочка принадлежит проверенному FIR. Вернуть ошибку или NULL. */
static const char *check_member(const FirModule *module, const FirInstruction *ins,
    const FirAbcClassSource *declarations, FirAbcDisplayBase base)
{
    const FirOp op = ins->op;
    if (op != O_ABC_METHOD && op != O_ABC_BOUND && op != O_ABC_GET &&
        op != O_ABC_SET && op != O_ABC_INVOKE)
    {
        return NULL;
    }
    if (op == O_ABC_INVOKE && !strcmp(ins->text, FIR_ABC_SUPER_OPERAND))
    {
        return NULL; /* Class emission checks the base constructor signature. */
    }
    if (op == O_ABC_GET && !strcmp(ins->text, FIR_ABC_THIS_OPERAND))
    {
        return declarations ? NULL : "this requires an AS3 class method or constructor";
    }
    const int write = op == O_ABC_SET;
    const FirAbcMember *native = fir_abc_linked_member(base, declarations, ins->text, write);
    const char *error = NULL;
    const FirAbcClassMember *member = fir_abc_resolve_member(declarations, ins->text, write, native, &error);
    if (error)
    {
        return error;
    }
    if (op == O_ABC_METHOD && fir_abc_native_result(native))
    {
        const unsigned arity = fir_abc_arguments(module, ins->a, NULL);
        return fir_abc_allows(native, base, FIR_ABC_INVOKE) && fir_abc_arity(native, arity) ?
            NULL : "invalid receiver or argument count for inherited native method";
    }
    if (native && op != O_ABC_METHOD && op != O_ABC_BOUND)
    {
        const unsigned operation = op == O_ABC_GET ? FIR_ABC_READ : write ? FIR_ABC_WRITE : FIR_ABC_INVOKE;
        if (!fir_abc_allows(native, base, operation))
        {
            return "AS3 document member is unavailable on the declared base";
        }
        return op == O_ABC_INVOKE && !fir_abc_arity(native, fir_abc_arguments(module, ins->b, NULL)) ?
            "wrong argument count for AS3 document method" : NULL;
    }
    if (!member)
    {
        return "missing AS3 document member";
    }
    if (op == O_ABC_GET || op == O_ABC_SET)
    {
        if (write && member->constant_member)
        {
            return "cannot assign AS3 const field";
        }
        if (fir_abc_member_callable(member) && member->accessor == FIR_ABC_ACCESSOR_NONE)
        {
            return op == O_ABC_GET && ins->type == T_ANY ? NULL : "AS3 property required";
        }
        return op == O_ABC_GET && ins->type == T_F64 && member->type.kind != T_F64 ?
            "AS3 Number property required by FIR operand" : NULL;
    }
    if (!fir_abc_member_callable(member) || member->accessor != FIR_ABC_ACCESSOR_NONE)
    {
        return "AS3 method required";
    }
    if (op == O_ABC_METHOD && (member->type.kind == T_VOID || (ins->type == T_F64 && member->type.kind != T_F64)))
    {
        return "AS3 method result does not match FIR operand";
    }
    if (op == O_ABC_BOUND)
    {
        return NULL;
    }
    const unsigned arity = fir_abc_arguments(module, op == O_ABC_INVOKE ? ins->b : ins->a, NULL);
    return accepts_arity(arity, member->parameters, member->defaults.count, fir_abc_member_variadic(member)) ?
        NULL : "wrong argument count for AS3 document method";
}


/* EN/RU: See abc_internal.h. / См. abc_internal.h. */
const FirAbcClassMember *fir_abc_static_trait(const FirModule *module, const FirInstruction *ins,
    const char *scope_name, const FirAbcSourceUnit *providers, size_t count, const char **error)
{
    const char *name = module->instructions[module->values[ins->a].definition].text;
    const FirAbcSourceUnit *target = provider(providers, count, name);
    if (!target)
    {
        if (!fir_abc_platform_class(name))
        {
            *error = "missing AS3 static receiver class";
        }
        return NULL;
    }
    if (!target->base || target->base == FIR_ABC_INTERFACE)
    {
        *error = "AS3 static receiver must be a class";
        return NULL;
    }
    const FirAbcClassSource *source = target->class_source;
    if (!source)
    {
        return NULL;
    }
    if (!fir_abc_class_table(source))
    {
        *error = "invalid AS3 static class member metadata";
        return NULL;
    }
    const int write = ins->op == O_ABC_STATIC_SET;
    const int own = scope_name && !strcmp(source->qualified_name, scope_name);
    const int same_package = scope_name && fir_abc_same_package(source->qualified_name, scope_name);
    const FirAbcClassMember *member = fir_abc_class_member(source, ins->text, write, !own && !same_package, 1);
    if (member && !own && member->visibility != FIR_ABC_VISIBLE && member->visibility != FIR_ABC_INTERNAL)
    {
        member = fir_abc_class_member(source, ins->text, write, 1, 1);
    }
    if (!member)
    {
        *error = "missing or inaccessible AS3 static member";
    }
    return member;
}


/* EN: Check authored static assignment, argument count and value use.
 * RU: Сверить запись, число аргументов и использование результата статического члена. */
static const char *check_static(const FirModule *module, const FirInstruction *ins,
    const char *scope_name, const FirAbcSourceUnit *providers, size_t count)
{
    const char *error = NULL;
    const FirAbcClassMember *member = fir_abc_static_trait(module, ins, scope_name, providers, count, &error);
    if (!member || ins->op == O_ABC_STATIC_GET)
    {
        return error;
    }
    if (ins->op == O_ABC_STATIC_SET)
    {
        if (member->constant_member)
        {
            return "cannot assign AS3 const field";
        }
        return member->body && member->accessor != FIR_ABC_ACCESSOR_SET ? "AS3 writable property required" : NULL;
    }
    if (!member->body || member->accessor != FIR_ABC_ACCESSOR_NONE)
    {
        return "AS3 static method required";
    }
    if (ins->op == O_ABC_STATIC_CALL && member->type.kind == T_VOID)
    {
        return "AS3 static method has no result";
    }
    return accepts_arity(fir_abc_arguments(module, ins->b, NULL), member->parameters,
        member->defaults.count, fir_abc_member_variadic(member)) ?
        NULL : "wrong argument count for AS3 static method";
}


/* EN: Check a callback definition at the point where a native method uses it.
 * RU: Проверить объявление обработчика в месте передачи нативному методу. */
static int callback_accepts(const FirModule *module, const FirInstruction *callback, unsigned arity,
    const FirAbcClassSource *declarations, const char *scope_name, const FirAbcSourceUnit *providers, size_t count)
{
    if (callback->op == O_ABC_BOUND)
    {
        const char *error = NULL;
        const FirAbcClassMember *method = fir_abc_resolve_member(declarations, callback->text, 0,
            fir_abc_member(callback->text), &error);
        return fir_abc_member_callable(method) && method->accessor == FIR_ABC_ACCESSOR_NONE &&
            accepts_arity(arity, method->parameters, method->defaults.count, fir_abc_member_variadic(method));
    }
    if (callback->op == O_ABC_FUNCTION)
    {
        const FirAbcSourceUnit *target = provider(providers, count, callback->text);
        return target && !target->base &&
            accepts_arity(arity, target->parameters, target->optional_parameters, target->variadic);
    }
    if (callback->op == O_ABC_STATIC_GET)
    {
        const char *error = NULL;
        const FirAbcClassMember *method = fir_abc_static_trait(module, callback, scope_name, providers, count, &error);
        return method && method->body && method->accessor == FIR_ABC_ACCESSOR_NONE &&
            accepts_arity(arity, method->parameters, method->defaults.count, fir_abc_member_variadic(method));
    }
    return 0;
}


/* EN: Validate all callback operands in a native invocation's verified argument chain.
 * RU: Проверить все обработчики в проверенной цепочке аргументов нативного вызова. */
static const char *check_callbacks(const FirModule *module, const FirInstruction *ins,
    const FirAbcClassSource *declarations, const char *scope_name, const FirAbcSourceUnit *providers, size_t count)
{
    const FirAbcMember *native = ins->op == O_ABC_INVOKE ? fir_abc_member(ins->text) : NULL;
    if (!native || !(native->flags & (FIR_ABC_FRAME_SCRIPTS | FIR_ABC_EVENT_LISTENER)))
    {
        return NULL;
    }
    int arguments[FIR_ABC_CALL_ARGUMENTS];
    const unsigned length = fir_abc_arguments(module, ins->b, arguments);
    for (unsigned i = 0; i < length; ++i)
    {
        const int arity = fir_abc_callback_arity(native->flags, i);
        const int definition = module->values[arguments[i]].definition;
        if (arity >= 0 && !callback_accepts(module, &module->instructions[definition], (unsigned)arity,
            declarations, scope_name, providers, count))
        {
            return arity ? "event listener needs a function callable with one argument" :
                "frame script needs a function callable without arguments";
        }
    }
    return NULL;
}


/* EN/RU: See fir_abc_class.h. / См. fir_abc_class.h. */
int fir_abc_check_class_links(const FirModule *module, const FirAbcSourceUnit *unit,
    const FirAbcClassSource *declarations, const FirAbcSourceUnit *providers, size_t count,
    FirSourceDiagnostic *diagnostic,
    char *error, size_t capacity)
{
    memset(diagnostic, 0, sizeof(*diagnostic));
    if ((unit->base && !fir_abc_class_table(declarations)) || unit->count > FIR_ABC_IMPORT_LIMIT ||
        unit->type_count > FIR_ABC_IMPORT_LIMIT)
    {
        return problem(diagnostic, error, capacity, 0, NULL,
            "invalid AS3 class member metadata", unit->exported);
    }
    for (unsigned i = 0; i < unit->count; ++i)
    {
        const FirAbcImport *item = &unit->imports[i];
        if (!fir_abc_display_base(item->name) && !fir_abc_platform_class(item->name) &&
            fir_abc_platform_arity(item->name) < 0 &&
            !provider(providers, count, item->name))
        {
            return problem(diagnostic, error, capacity, 0, item, "missing AS3 import", item->name);
        }
    }
    for (unsigned i = 0; i < unit->type_count; ++i)
    {
        const FirAbcImport *item = &unit->type_references[i];
        if (fir_abc_platform_class(item->name))
        {
            continue;
        }
        const FirAbcSourceUnit *target = provider(providers, count, item->name);
        if (!target || target->base == FIR_ABC_NO_BASE)
        {
            return problem(diagnostic, error, capacity, 0, item, "missing AS3 class type", item->name);
        }
        if (item->constructed && target->base == FIR_ABC_INTERFACE)
        {
            return problem(diagnostic, error, capacity, 0, item, "cannot construct AS3 interface", item->name);
        }
    }
    unsigned line = 0;
    for (int i = 0; i < module->count; ++i)
    {
        const FirInstruction *ins = &module->instructions[i];
        if (ins->removed)
        {
            continue;
        }
        fir_source_line(module, ins, &line);
        const char *reason = ins->op >= O_ABC_STATIC_GET && ins->op <= O_ABC_STATIC_VOID ?
            check_static(module, ins, unit->exported, providers, count) : check_member(module, ins, declarations, unit->base);
        if (!reason)
        {
            reason = check_callbacks(module, ins, declarations, unit->exported, providers, count);
        }
        if (reason)
        {
            const char *name = fir_abc_reference_name(ins->text, NULL);
            return problem(diagnostic, error, capacity, line, NULL, reason, name ? name : ins->text);
        }
        if (ins->op == O_AS_CONSTRUCT)
        {
            const FirInstruction *callee = &module->instructions[module->values[ins->a].definition];
            const FirAbcSourceUnit *target = callee->op == O_AS_GLOBAL_GET ?
                provider(providers, count, callee->text) : NULL;
            if (target && target->constructor_known &&
                !accepts_arity(fir_abc_arguments(module, ins->b, NULL), target->constructor_parameters,
                    target->constructor_optional, target->class_source && target->class_source->constructor_variadic))
            {
                return problem(diagnostic, error, capacity, line, NULL,
                    "wrong argument count for AS3 constructor", callee->text);
            }
        }
        if (ins->op == O_ABC_CALL || ins->op == O_ABC_CALL_VOID || ins->op == O_ABC_FUNCTION)
        {
            const FirAbcSourceUnit *target = provider(providers, count, ins->text);
            const int arity = fir_abc_platform_arity(ins->text);
            if (!target && ins->op != O_ABC_FUNCTION && arity >= 0)
            {
                if (fir_abc_arguments(module, ins->a, NULL) != (unsigned)arity ||
                    (ins->op == O_ABC_CALL && ins->type != T_ANY))
                {
                    return problem(diagnostic, error, capacity, line, NULL,
                        "invalid AS3 native package function signature", ins->text);
                }
                continue;
            }
            if (!target && ins->op != O_ABC_FUNCTION && fir_abc_primitive_call(ins->text))
            {
                if (fir_abc_arguments(module, ins->a, NULL) != 1 ||
                    (ins->op == O_ABC_CALL && ins->type != T_ANY))
                {
                    return problem(diagnostic, error, capacity, line, NULL,
                        "invalid AS3 primitive conversion signature", ins->text);
                }
                continue;
            }
            if (!target || target->base)
            {
                return problem(diagnostic, error, capacity, line, NULL, "missing AS3 package function", ins->text);
            }
            if (ins->op != O_ABC_FUNCTION)
            {
                if (!accepts_arity(fir_abc_arguments(module, ins->a, NULL),
                    target->parameters, target->optional_parameters, target->variadic))
                {
                    return problem(diagnostic, error, capacity, line, NULL,
                        "no matching parameter list for AS3 call", ins->text);
                }
                const int asynchronous = (target->result_is_void & FIR_ABC_RESULT_ASINC) != 0;
                const int void_result = !asynchronous && (target->result_is_void & FIR_ABC_RESULT_VOID);
                if (ins->op == O_ABC_CALL && (void_result || (ins->type == T_F64 && (asynchronous ||
                    (target->result.kind != T_VOID && target->result.kind != T_F64)))))
                {
                    return problem(diagnostic, error, capacity, line, NULL,
                        "AS3 package result does not match FIR operand", ins->text);
                }
            }
        }
    }
    return 1;
}


/* EN/RU: See fir_abc_project.h. / См. fir_abc_project.h. */
int fir_abc_check_links(const FirModule *module, const FirAbcSourceUnit *unit,
    const FirAbcSourceUnit *providers, size_t count, FirSourceDiagnostic *diagnostic,
    char *error, size_t capacity)
{
    return fir_abc_check_class_links(module, unit, NULL, providers, count, diagnostic, error, capacity);
}
