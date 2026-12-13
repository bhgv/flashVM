/* Copyright (c) 2026 bhgv
 * EN: Resolve transitive AS3 import and superclass edges from editor snapshots.
 * RU: Разрешать транзитивные импорты и наследование по снимкам редактора.
 */
#include "abc_sources.h"

#define NO_SOURCE DVM_AS3_MAX_UNITS /* Missing source index. / Исходник отсутствует. */

typedef struct
{
    DvmAbcSources *project;    /* Mutable project declarations. / Декларации проекта. */
    const DvmAs3Input *input;  /* Borrowed snapshot names. / Имена снимков. */
    DvmCompileOutput *output;  /* Caller-owned first diagnostic. / Первая ошибка. */
    size_t count;              /* Number of snapshots. / Число снимков. */
    size_t pending[DVM_AS3_MAX_UNITS]; /* Breadth-first work list. / Очередь обхода. */
    size_t length;             /* Occupied queue entries. / Длина очереди. */
    size_t parents[DVM_AS3_MAX_UNITS]; /* Resolved subclass edges. / Ссылки на базы. */
    unsigned char binding[DVM_AS3_MAX_UNITS]; /* Active inheritance chain. / Активная цепочка. */
} Selection;


/* EN/RU: See abc_sources.h. / См. abc_sources.h. */
void dvm_abc_location(DvmCompileOutput *output, const FirSourceDiagnostic *point, const char *path)
{
    output->kind = point->kind;
    if (point->has_location)
    {
        output->line = point->line;
        output->offset = (point->column || point->byte_length) ? (long)point->byte_offset : -1;
        output->length = point->byte_length;
    }
    if (path)
    {
        snprintf(output->file, sizeof(output->file), "%s", path);
    }
    snprintf(output->note, sizeof(output->note), "%s", output->message);
}


/* EN: Publish a first semantic failure at the consumer's declaration.
 * RU: Записать первую семантическую ошибку в месте объявления потребителя. */
static int report(Selection *selection, size_t consumer, const FirAbcImport *item, const char *message)
{
    FirSourceDiagnostic point = {0};
    point.kind = FIR_DIAG_SEMANTIC;
    point.has_location = 1;
    point.line = item->line;
    point.byte_offset = item->offset;
    point.byte_length = item->length;
    DvmCompileOutput *output = selection->output;
    output->stage = DVM_COMPILE_SOURCE;
    snprintf(output->message, sizeof(output->message), "%s: %s", message, item->name);
    dvm_abc_location(output, &point, consumer ? selection->input[consumer].path : NULL);
    return 0;
}


/* EN: Find a unique declared source and enqueue it once. Leave unresolved imports for SWC lookup.
 * RU: Найти единственное объявление и добавить его в очередь. Остальные импорты разрешаются через SWC. */
static int admit(Selection *selection, size_t consumer, const FirAbcImport *item, size_t *found)
{
    DvmAbcSources *project = selection->project;
    *found = NO_SOURCE;
    for (size_t i = 0; i < selection->count; ++i)
    {
        if (strcmp(item->name, project->units[i].exported))
        {
            continue;
        }
        if (*found != NO_SOURCE)
        {
            return report(selection, consumer, item, "duplicate AS3 declaration");
        }
        *found = i;
    }
    if (*found == NO_SOURCE || project->selected[*found])
    {
        return 1;
    }
    if (project->errors[*found].stage != DVM_COMPILE_OK)
    {
        *selection->output = project->errors[*found];
        return 0;
    }
    project->selected[*found] = 1;
    selection->pending[selection->length++] = *found;
    return 1;
}


/* EN: Resolve one selected superclass chain before bytecode emission.
 * RU: Разрешить выбранную цепочку базовых классов до генерации байткода. */
static int bind_class(Selection *selection, size_t index)
{
    DvmAbcSources *project = selection->project;
    FirAbcSourceUnit *unit = &project->units[index];
    if (unit->base != FIR_ABC_AUTHORED_BASE)
    {
        return 1;
    }
    if (selection->binding[index])
    {
        return report(selection, index, &unit->superclass, "cyclic AS3 inheritance");
    }
    const size_t parent = selection->parents[index];
    const FirAbcSourceUnit *base = &project->units[parent];
    if (!base->base || base->final_class)
    {
        return report(selection, index, &unit->superclass, base->final_class ?
            "cannot extend final AS3 class" : "AS3 superclass must be a display class");
    }
    selection->binding[index] = 1;
    if (!bind_class(selection, parent))
    {
        return 0;
    }
    unit->base = base->base;
    project->classes[index].parent = &project->classes[parent];
    selection->binding[index] = 0;
    return 1;
}


/* EN/RU: See abc_sources.h. / См. abc_sources.h. */
int dvm_abc_select_sources(DvmAbcSources *project, const DvmAs3Input *sources, size_t count,
    DvmCompileOutput *output)
{
    Selection selection = {0};
    selection.project = project;
    selection.input = sources;
    selection.output = output;
    selection.count = count;
    selection.length = 1;
    project->selected[0] = 1;
    for (size_t visit = 0; visit < selection.length; ++visit)
    {
        const size_t consumer = selection.pending[visit];
        const FirAbcSourceUnit *unit = &project->units[consumer];
        if (unit->base == FIR_ABC_AUTHORED_BASE)
        {
            size_t *parent = &selection.parents[consumer];
            if (!admit(&selection, consumer, &unit->superclass, parent))
            {
                return 0;
            }
            if (*parent == NO_SOURCE)
            {
                return report(&selection, consumer, &unit->superclass, "missing AS3 superclass source");
            }
        }
        for (size_t i = 0; i < unit->count; ++i)
        {
            const FirAbcImport *item = &unit->imports[i];
            size_t ignored;
            if (!fir_abc_display_base(item->name) && !admit(&selection, consumer, item, &ignored))
            {
                return 0;
            }
        }
    }
    for (size_t visit = 0; visit < selection.length; ++visit)
    {
        if (!bind_class(&selection, selection.pending[visit]))
        {
            return 0;
        }
    }
    return 1;
}
