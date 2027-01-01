/* Copyright (c) 2026 bhgv
 * EN: Resolve transitive AS3 import and superclass edges from editor snapshots.
 * RU: Разрешать транзитивные импорты и наследование по снимкам редактора.
 */
#include "abc_sources.h"
#include <stdint.h>

#define NO_SOURCE DVM_AS3_MAX_UNITS /* Missing source index. / Исходник отсутствует. */

typedef struct
{
    DvmAbcSources *project;    /* Mutable project declarations. / Декларации проекта. */
    DvmAbcLibraries *libraries; /* Owned SWCs and ancestry cache. / Архивы и предки. */
    const DvmAs3Input *input;  /* Borrowed snapshot names. / Имена снимков. */
    DvmCompileOutput *output;  /* Caller-owned first diagnostic. / Первая ошибка. */
    DvmAbcDiscover discover;   /* Optional source discovery. / Поиск исходников. */
    void *user;                /* Borrowed discovery state. / Состояние поиска. */
    unsigned profile;          /* Exact AUTO profile or zero for legacy. / Профиль или 0. */
    size_t count;              /* Number of snapshots. / Число снимков. */
    size_t pending[DVM_AS3_MAX_UNITS]; /* Breadth-first work list. / Очередь обхода. */
    size_t length;             /* Occupied queue entries. / Длина очереди. */
    size_t parents[DVM_AS3_MAX_UNITS]; /* Resolved subclass edges. / Ссылки на базы. */
    unsigned char binding[DVM_AS3_MAX_UNITS]; /* Active inheritance chain. / Активная цепочка. */
    size_t interfaces[DVM_AS3_MAX_UNITS][FIR_ABC_INTERFACE_LIMIT]; /* Resolved interface edges. */
    const DvmAbcContract *binary[DVM_AS3_MAX_UNITS][FIR_ABC_INTERFACE_LIMIT]; /* Linked interface edges. */
    unsigned char contracts[DVM_AS3_MAX_UNITS][DVM_AS3_MAX_UNITS]; /* Indexed sources in each interface closure. */
    unsigned char contract_state[DVM_AS3_MAX_UNITS]; /* Unseen, visiting or complete abstract declarations. */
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


/* EN/RU: Exact canonical native QName. See compiler_engine.h. / См. compiler_engine.h. */
unsigned dvm_as3_native_profile_minimum(const char *qualified_name)
{
    if (!qualified_name)
    {
        return 0;
    }
    static const struct
    {
        const char *name; /* Canonical native QName / Полное нативное имя. */
        unsigned minimum; /* Existing runtime gate / Порог runtime. */
    } names[] = {
#define FVM_AS3_NATIVE_LEVEL(id, name, first) {name, first},
#include "../../common/as3profile/native_names.inc"
#undef FVM_AS3_NATIVE_LEVEL
    };
    for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); ++i)
    {
        if (!strcmp(qualified_name, names[i].name))
        {
            return names[i].minimum;
        }
    }
    return 0;
}


/* EN: Inspect only selected declarations; unrelated editor buffers are not errors.
 * RU: Проверить только выбранные декларации; посторонние буферы не дают ошибку. */
static int profile_name(Selection *selection, size_t consumer, const FirAbcImport *item)
{
    const unsigned minimum = dvm_as3_native_profile_minimum(item->name);
    if (selection->profile && minimum > selection->profile)
    {
        char message[128];
        snprintf(message, sizeof(message), "AS3 native class requires profile %u, target profile %u",
            minimum, selection->profile);
        return report(selection, consumer, item, message);
    }
    return 1;
}


/* EN: Check exact parsed imports, annotations and hierarchy before source lookup.
 * RU: Проверить разобранные импорты, типы и иерархию до поиска исходников. */
static int profile_unit(Selection *selection, size_t consumer, const FirAbcSourceUnit *unit)
{
    if (!selection->profile)
    {
        return 1;
    }
    if (unit->superclass.name[0] && !profile_name(selection, consumer, &unit->superclass))
    {
        return 0;
    }
    for (unsigned i = 0; i < unit->interface_count; ++i)
    {
        if (!profile_name(selection, consumer, &unit->interfaces[i]))
        {
            return 0;
        }
    }
    for (unsigned i = 0; i < unit->count; ++i)
    {
        if (!profile_name(selection, consumer, &unit->imports[i]))
        {
            return 0;
        }
    }
    for (unsigned i = 0; i < unit->type_count; ++i)
    {
        if (!profile_name(selection, consumer, &unit->type_references[i]))
        {
            return 0;
        }
    }
    return 1;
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
    if (*found == NO_SOURCE && selection->discover && !fir_abc_platform_class(item->name))
    {
        const SwlSwcDefinition *binary = NULL;
        if (!dvm_abc_find_library(selection->libraries, item->name, &binary, NULL))
        {
            const int discovered = selection->discover(selection->user, item->name, selection->count, selection->output);
            if (discovered < 0)
            {
                if (!selection->output->kind)
                {
                    return report(selection, consumer, item, selection->output->stage == DVM_COMPILE_LIMIT ?
                        "AS3 discovered source limit exceeded" : "cannot read AS3 source dependency");
                }
                return 0;
            }
            if (discovered)
            {
                *found = selection->count++;
            }
        }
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


/* EN: Queue a source found behind any binary-only prefix of a superclass chain.
 * RU: Добавить в очередь исходник за двоичным началом цепочки предков. */
static int admit_binary_ancestor(Selection *selection, size_t consumer, const FirAbcImport *item)
{
    FirAbcImport edge = *item;
    for (unsigned depth = 0; depth < DVM_ABC_BINARY_LIMIT; ++depth)
    {
        char name[FIR_TEXT];
        if (!dvm_abc_binary_base_name(selection->libraries, edge.name, name) || fir_abc_display_base(name))
        {
            break;
        }
        strcpy(edge.name, name);
        size_t source;
        if (!admit(selection, consumer, &edge, &source))
        {
            return 0;
        }
        if (source != NO_SOURCE)
        {
            break;
        }
    }
    return 1;
}


/* EN: Return a bound authored class when a binary ancestor reaches source.
 * RU: Вернуть связанный исходный класс при переходе из двоичной цепочки. */
static const char *bind_authored(void *user, const char *name, FirAbcDisplayBase *base,
    const FirAbcClassSource **parent);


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
    selection->binding[index] = 1;
    if (parent == NO_SOURCE)
    {
        const char *error = dvm_abc_binary_parent(selection->libraries, unit->superclass.name,
            bind_authored, selection,
            &unit->base, &project->classes[index].parent);
        selection->binding[index] = 0;
        return error ? (!selection->output->kind && report(selection, index, &unit->superclass, error)) : 1;
    }
    const FirAbcSourceUnit *base = &project->units[parent];
    if (!base->base || base->base == FIR_ABC_INTERFACE || base->final_class)
    {
        return report(selection, index, &unit->superclass, base->final_class ?
            "cannot extend final AS3 class" : "AS3 superclass must be a class");
    }
    if (!bind_class(selection, parent))
    {
        return 0;
    }
    unit->base = base->base;
    project->classes[index].parent = &project->classes[parent];
    selection->binding[index] = 0;
    return 1;
}


/* EN/RU: See declaration above. / См. объявление выше. */
static const char *bind_authored(void *user, const char *name, FirAbcDisplayBase *base,
    const FirAbcClassSource **parent)
{
    Selection *selection = user;
    for (size_t i = 0; i < selection->count; ++i)
    {
        FirAbcSourceUnit *unit = &selection->project->units[i];
        if (!selection->project->selected[i] || strcmp(unit->exported, name))
        {
            continue;
        }
        if (!unit->base || unit->base == FIR_ABC_INTERFACE || unit->final_class)
        {
            return unit->final_class ? "cannot extend final AS3 class" : "AS3 superclass must be a class";
        }
        if (!bind_class(selection, i))
        {
            return "invalid AS3 superclass source";
        }
        *base = unit->base;
        *parent = &selection->project->classes[i];
        break;
    }
    return NULL;
}


/* EN: Resolve an abstract inheritance graph to a bit set without revisiting shared parents.
 * RU: Свести граф наследования интерфейсов в битовую маску без повторного обхода общих баз. */
static int bind_contracts(Selection *selection, size_t index)
{
    const FirAbcSourceUnit *unit = &selection->project->units[index];
    if (selection->contract_state[index] == 2)
    {
        return 1;
    }
    selection->contract_state[index] = 1;
    unsigned char *closure = selection->contracts[index];
    for (unsigned i = 0; i < unit->interface_count; ++i)
    {
        const size_t parent = selection->interfaces[index][i];
        if (parent == NO_SOURCE)
        {
            continue;
        }
        if (selection->contract_state[parent] == 1)
        {
            return report(selection, index, &unit->interfaces[i], "cyclic AS3 interface inheritance");
        }
        if (!bind_contracts(selection, parent))
        {
            return 0;
        }
        closure[parent] = 1;
        for (size_t member = 0; member < selection->count; ++member)
        {
            closure[member] |= selection->contracts[parent][member];
        }
    }
    selection->contract_state[index] = 2;
    return 1;
}


/* EN: Find a concrete public implementation on this class or a resolved superclass.
 * RU: Найти публичную реализацию в классе или разрешённой базе. */
static const FirAbcClassMember *implementation(const FirAbcClassSource *source, const FirAbcClassMember *required)
{
    for (; source; source = source->parent)
    {
        for (size_t i = 0; i < source->count; ++i)
        {
            const FirAbcClassMember *member = &source->members[i];
            if (member->visibility == FIR_ABC_VISIBLE && !member->static_member && member->accessor == required->accessor &&
                !strcmp(member->name, required->name))
            {
                return member;
            }
        }
    }
    return NULL;
}


/* EN: Check inherited and local public implementations against one interface.
 * RU: Сверить локальные и унаследованные открытые реализации с одним интерфейсом. */
static int check_members(Selection *selection, size_t index, const FirAbcImport *edge,
    const FirAbcClassSource *contract)
{
    const FirAbcClassSource *source = &selection->project->classes[index];
    for (size_t j = 0; j < contract->count; ++j)
    {
        const FirAbcClassMember *required = &contract->members[j];
        const FirAbcClassMember *provided = implementation(source, required);
        if (!fir_abc_member_callable(provided) ||
            fir_abc_member_variadic(provided) != fir_abc_member_variadic(required) ||
            provided->parameters != required->parameters ||
            !fir_abc_same_formals(provided->parameter_types, required->parameter_types, required->parameters) ||
            provided->defaults.count < required->defaults.count ||
            !fir_abc_same_type(&provided->type, &required->type))
        {
            char message[FIR_TEXT + 70];
            snprintf(message, sizeof(message), "incompatible AS3 interface method %s", required->name);
            return report(selection, index, edge, message);
        }
    }
    return 1;
}


/* EN: Visit each resolved binary contract once for the consumer being checked.
 * RU: Проверить каждый разрешённый контракт SWC один раз для данной единицы. */
static int check_binary(Selection *selection, size_t index, const FirAbcImport *edge,
    const DvmAbcContract *contract, const DvmAbcContract **visited, size_t *count)
{
    for (size_t i = 0; i < *count; ++i)
    {
        if (visited[i] == contract)
        {
            return 1;
        }
    }
    if (*count == DVM_ABC_BINARY_LIMIT)
    {
        return report(selection, index, edge, "excessive AS3 SWC interface graph");
    }
    visited[(*count)++] = contract;
    if (!check_members(selection, index, edge, contract->source))
    {
        return 0;
    }
    for (unsigned i = 0; i < contract->count; ++i)
    {
        if (!check_binary(selection, index, edge, contract->parents[i], visited, count))
        {
            return 0;
        }
    }
    return 1;
}


/* EN: Check obligations from source and binary graphs, reporting the initial implements edge.
 * RU: Проверить контракты исходников и SWC, указывая исходную связь implements. */
static int check_contracts(Selection *selection, size_t index)
{
    const DvmAbcSources *project = selection->project;
    const FirAbcSourceUnit *unit = &project->units[index];
    if (unit->base == FIR_ABC_INTERFACE)
    {
        return 1;
    }
    unsigned char checked[DVM_AS3_MAX_UNITS] = {0};
    const DvmAbcContract *visited[DVM_ABC_BINARY_LIMIT];
    size_t visited_count = 0;
    for (unsigned edge = 0; edge < unit->interface_count; ++edge)
    {
        const FirAbcImport *item = &unit->interfaces[edge];
        const size_t parent = selection->interfaces[index][edge];
        if (parent == NO_SOURCE)
        {
            if (!check_binary(selection, index, item, selection->binary[index][edge], visited, &visited_count))
            {
                return 0;
            }
            continue;
        }
        const unsigned char *closure = selection->contracts[parent];
        for (size_t i = 0; i < selection->count; ++i)
        {
            if (checked[i] || (i != parent && !closure[i]))
            {
                continue;
            }
            checked[i] = 1;
            if (!check_members(selection, index, item, &project->classes[i]))
            {
                return 0;
            }
            for (unsigned j = 0; j < project->units[i].interface_count; ++j)
            {
                const DvmAbcContract *binary = selection->binary[i][j];
                if (binary && !check_binary(selection, index, item, binary, visited, &visited_count))
                {
                    return 0;
                }
            }
        }
    }
    return 1;
}


/* EN/RU: See abc_sources.h. / См. abc_sources.h. */
int dvm_abc_select_sources(DvmAbcSources *project, DvmAbcLibraries *libraries, const DvmAs3Input *sources,
    size_t *count, unsigned profile, DvmAbcDiscover discover, void *user, DvmCompileOutput *output)
{
    Selection selection = {0};
    selection.project = project;
    selection.libraries = libraries;
    selection.input = sources;
    selection.output = output;
    selection.count = *count;
    selection.profile = profile;
    selection.discover = discover;
    selection.user = user;
    selection.length = 1;
    project->selected[0] = 1;
    for (size_t visit = 0; visit < selection.length; ++visit)
    {
        const size_t consumer = selection.pending[visit];
        const FirAbcSourceUnit *unit = &project->units[consumer];
        if (!profile_unit(&selection, consumer, unit))
        {
            return 0;
        }
        if (unit->base == FIR_ABC_AUTHORED_BASE)
        {
            size_t *parent = &selection.parents[consumer];
            if (!admit(&selection, consumer, &unit->superclass, parent) ||
                (*parent == NO_SOURCE && !admit_binary_ancestor(&selection, consumer, &unit->superclass)))
            {
                return 0;
            }
        }
        for (unsigned i = 0; i < unit->interface_count; ++i)
        {
            const FirAbcImport *item = &unit->interfaces[i];
            size_t *target = &selection.interfaces[consumer][i];
            if (!admit(&selection, consumer, item, target))
            {
                return 0;
            }
            if (*target == NO_SOURCE)
            {
                const char *error = dvm_abc_binary_contract(libraries, item->name, &selection.binary[consumer][i]);
                if (error)
                {
                    return report(&selection, consumer, item, error);
                }
            }
            else if (project->units[*target].base != FIR_ABC_INTERFACE)
            {
                return report(&selection, consumer, item, "AS3 interface expected");
            }
        }
        for (size_t i = 0; i < unit->count; ++i)
        {
            const FirAbcImport *item = &unit->imports[i];
            size_t ignored;
            if (!fir_abc_display_base(item->name) && !fir_abc_platform_class(item->name) &&
                !admit(&selection, consumer, item, &ignored))
            {
                return 0;
            }
        }
        for (unsigned i = 0; i < unit->type_count; ++i)
        {
            const FirAbcImport *item = &unit->type_references[i];
            size_t ignored;
            if (!fir_abc_platform_class(item->name) && !admit(&selection, consumer, item, &ignored))
            {
                return 0;
            }
        }
    }
    *count = selection.count;
    for (size_t visit = 0; visit < selection.length; ++visit)
    {
        const size_t index = selection.pending[visit];
        if (!bind_class(&selection, index) || !bind_contracts(&selection, index) ||
            !check_contracts(&selection, index))
        {
            return 0;
        }
    }
    return 1;
}
