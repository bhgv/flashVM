/* Copyright (c) 2026 bhgv
 * EN: Resolve imports and verify call signatures for separately parsed AS3 units.
 * RU: Разрешать импорты и проверять сигнатуры отдельно разобранных единиц AS3.
 */
#include "fir_abc_display.h"
#include "abc_class_lookup.h"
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
    const FirAbcMember *native = fir_abc_member(ins->text);
    if (native && op != O_ABC_METHOD && op != O_ABC_BOUND)
    {
        const unsigned operation = op == O_ABC_GET ? FIR_ABC_READ :
            op == O_ABC_SET ? FIR_ABC_WRITE : FIR_ABC_INVOKE;
        return fir_abc_allows(native, base, operation) ? NULL :
            "AS3 document member is unavailable on the declared base";
    }
    const int write = op == O_ABC_SET;
    const FirAbcClassMember *member = fir_abc_class_member(declarations, ins->text, write, 0);
    if (!member)
    {
        member = fir_abc_inherited_member(declarations, ins->text, write);
    }
    if (!member)
    {
        return "missing AS3 document member";
    }
    if (op == O_ABC_GET || op == O_ABC_SET)
    {
        return member->body && member->accessor == FIR_ABC_ACCESSOR_NONE ?
            "AS3 Number property required" : NULL;
    }
    if (!member->body || member->accessor != FIR_ABC_ACCESSOR_NONE)
    {
        return "AS3 method required";
    }
    if (op == O_ABC_METHOD && member->type != T_F64)
    {
        return "void AS3 method has no Number result";
    }
    const unsigned arity = op == O_ABC_BOUND ? 0 :
        fir_abc_arguments(module, op == O_ABC_INVOKE ? ins->b : ins->a, NULL);
    return arity <= member->parameters && member->defaults.count <= member->parameters &&
        arity >= member->parameters - member->defaults.count ? NULL : "wrong argument count for AS3 document method";
}


/* EN/RU: See fir_abc_class.h. / См. fir_abc_class.h. */
int fir_abc_check_class_links(const FirModule *module, const FirAbcSourceUnit *unit,
    const FirAbcClassSource *declarations, const FirAbcSourceUnit *providers, size_t count,
    FirSourceDiagnostic *diagnostic,
    char *error, size_t capacity)
{
    memset(diagnostic, 0, sizeof(*diagnostic));
    if (!fir_abc_class_table(declarations))
    {
        return problem(diagnostic, error, capacity, 0, NULL,
            "invalid AS3 class member metadata", unit->exported);
    }
    for (unsigned i = 0; i < unit->count; ++i)
    {
        const FirAbcImport *item = &unit->imports[i];
        if (!fir_abc_display_base(item->name) && !provider(providers, count, item->name))
        {
            return problem(diagnostic, error, capacity, 0, item, "missing AS3 import", item->name);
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
        const char *reason = check_member(module, ins, declarations, unit->base);
        if (reason)
        {
            return problem(diagnostic, error, capacity, line, NULL, reason, ins->text);
        }
        if (ins->op == O_ABC_CALL || ins->op == O_ABC_FUNCTION)
        {
            const FirAbcSourceUnit *target = provider(providers, count, ins->text);
            const int callback = ins->op == O_ABC_FUNCTION;
            const unsigned arity = callback ? 0 : fir_abc_arguments(module, ins->a, NULL);
            if (!target || target->base || target->optional_parameters > target->parameters ||
                arity < target->parameters - target->optional_parameters ||
                (!target->variadic && arity > target->parameters))
            {
                return problem(diagnostic, error, capacity, line, NULL,
                    callback ? "frame script needs a package function callable without arguments" :
                        "no matching Number parameter list for AS3 call", ins->text);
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
