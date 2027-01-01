/* Copyright (c) 2026 bhgv
 * EN: Keep copied AS3 package headers for link-time checking.
 * RU: Хранить копии заголовков пакетов AS3 для проверки при связывании.
 */
#include "source_project.h"
#include "source_asinc.h"
#include "source_metadata.h"
#include "fir_abc_names.h"
#include <string.h>

static FirAbcSourceUnit *project; /* Borrowed between serial entry and retirement. */


/* EN/RU: See source_project.h. / См. source_project.h. */
void source_project_use(FirAbcSourceUnit *unit)
{
    project = unit;
}


/* EN/RU: See source_project.h. / См. source_project.h. */
int source_project_active(void)
{
    return project != NULL;
}


/* EN/RU: See source_project.h. / См. source_project.h. */
const char *source_project_exported_name(void)
{
    return project ? project->exported : "";
}


/* EN/RU: See source_project.h. / См. source_project.h. */
int source_project_function(void)
{
    return source_class_method() || (project && project->exported[0] && project->base == FIR_ABC_NO_BASE);
}


/* EN/RU: See source_project.h. / См. source_project.h. */
FirType source_project_result_kind(void)
{
    const FirAbcClassMember *method = source_class_method();
    return method ? method->type.kind : source_project_function() ? project->result.kind : T_VOID;
}


/* EN/RU: See source_project.h. / См. source_project.h. */
FirAbcDisplayBase source_project_document(void)
{
    return project ? project->base : FIR_ABC_NO_BASE;
}


/* EN: Report the first source error at the copied byte span.
 * RU: Передать первую ошибку по скопированному байтовому диапазону. */
static void reject(SourceMark at, const char *message)
{
    source_error(FIR_DIAG_SEMANTIC, 0, at.offset, at.length, message);
}


#include "source_metadata.inc"


/* EN/RU: See source_project.h. / См. source_project.h. */
void source_project_part(char *name, const char *part, size_t size, SourceMark at)
{
    size_t used = strlen(name);
    if (!size || size >= FIR_TEXT || used + size + (used != 0) >= FIR_TEXT)
    {
        reject(at, "AS3 qualified name exceeds 255 bytes");
        return;
    }
    if (used)
    {
        name[used++] = '.';
    }
    memcpy(name + used, part, size);
    name[used + size] = 0;
}


/* EN: Return the final segment from a borrowed qualified name.
 * RU: Вернуть последний сегмент заимствованного полного имени. */
static const char *local_name(const char *name)
{
    const char *separator = strrchr(name, '.');
    return separator ? separator + 1 : name;
}


/* EN/RU: See source_project.h. / См. source_project.h. */
void source_project_import(const char *name, SourceMark at)
{
    if (!project || !strchr(name, '.'))
    {
        reject(at, "AS3 project imports require a qualified name");
        return;
    }
    for (unsigned i = 0; i < project->count; ++i)
    {
        if (!strcmp(local_name(project->imports[i].name), local_name(name)))
        {
            reject(at, "duplicate or ambiguous AS3 import");
            return;
        }
    }
    if (project->count == FIR_ABC_IMPORT_LIMIT)
    {
        reject(at, "AS3 import count exceeds the project compiler limit");
        return;
    }
    FirAbcImport *item = &project->imports[project->count++];
    strcpy(item->name, name);
    item->offset = at.offset;
    item->length = at.length;
    item->line = at.line;
}


/* EN/RU: See source_project.h. / См. source_project.h. */
void source_project_export(char *name, const char *function, size_t size, SourceMark at)
{
    source_project_part(name, function, size, at);
    if (project)
    {
        strcpy(project->exported, name);
    }
}


/* EN: Resolve an explicitly imported short name before considering its package.
 * RU: Разрешить явно импортированное короткое имя до проверки пакета. */
static const char *imported_name(const char *name)
{
    if (!strchr(name, '.'))
    {
        for (unsigned i = 0; i < project->count; ++i)
        {
            const char *imported = project->imports[i].name;
            if (!strcmp(local_name(imported), name))
            {
                return imported;
            }
        }
    }
    return name;
}


/* EN/RU: See source_project.h. / См. source_project.h. */
const char *source_project_default_owner(const char *name)
{
    if (!project)
    {
        return name;
    }
    if (!strcmp(local_name(project->exported), name))
    {
        return NULL;
    }
    return imported_name(name);
}


/* EN: Write a qualified dependency and its token span to a zeroed record.
 * RU: Записать полное имя зависимости и координаты токена в пустую запись. */
static void qualified_edge(FirAbcImport *edge, const char *name, const char *resolved, SourceMark at)
{
    const char *separator = strrchr(project->exported, '.');
    if (resolved == name && !strchr(name, '.') && separator)
    {
        const size_t prefix = (size_t)(separator - project->exported);
        memcpy(edge->name, project->exported, prefix);
        source_project_part(edge->name, name, strlen(name), at);
    }
    else
    {
        strcpy(edge->name, resolved);
    }
    edge->line = at.line;
    edge->offset = at.offset;
    edge->length = at.length;
}


/* EN/RU: See source_project.h. / См. source_project.h. */
void source_project_class_type(const char *name, FirAbcType *type, SourceMark at, int construct)
{
    type->kind = T_ABC_CLASS;
    if (!project || !fir_abc_name(name))
    {
        reject(at, "invalid AS3 class type");
        return;
    }
    const char *resolved = imported_name(name);
    /* EN: Imported names already carry their source span. Retain qualified native
     * types without imports so the target profile can check them as well.
     * RU: Позиции импортов уже известны. Сохранить полные имена нативных типов
     * без импорта, чтобы целевой профиль проверял и эти обращения. */
    if (fir_abc_platform_class(resolved) && (resolved != name || !strchr(name, '.')))
    {
        strcpy(type->name, resolved);
        return;
    }
    FirAbcImport edge = {0};
    qualified_edge(&edge, name, resolved, at);
    strcpy(type->name, edge.name);
    for (unsigned i = 0; i < project->type_count; ++i)
    {
        FirAbcImport *old = &project->type_references[i];
        if (!strcmp(old->name, edge.name))
        {
            if (construct && !old->constructed)
            {
                edge.constructed = 1;
                *old = edge;
            }
            return;
        }
    }
    if (project->type_count == FIR_ABC_IMPORT_LIMIT)
    {
        reject(at, "AS3 class type count exceeds the project compiler limit");
        return;
    }
    edge.constructed = construct;
    project->type_references[project->type_count++] = edge;
}


/* EN/RU: See source_project.h. / См. source_project.h. */
int source_project_value_class(const char *name, FirAbcType *type, SourceMark at)
{
    const char *resolved = imported_name(name);
    if (resolved != name || fir_abc_platform_class(resolved))
    {
        source_project_class_type(name, type, at, 0);
        return 1;
    }
    if (!strcmp(local_name(project->exported), name) && project->base != FIR_ABC_NO_BASE)
    {
        source_project_class_type(name, type, at, 0);
        return 1;
    }
    FirAbcImport edge = {0};
    qualified_edge(&edge, name, resolved, at);
    for (unsigned i = 0; i < project->type_count; ++i)
    {
        if (!strcmp(project->type_references[i].name, edge.name))
        {
            type->kind = T_ABC_CLASS;
            strcpy(type->name, edge.name);
            return 1;
        }
    }
    return 0;
}


/* EN/RU: See source_project.h. / См. source_project.h. */
void source_project_base(const char *name, int final_class, int dynamic_class, SourceMark at)
{
    const char *resolved = imported_name(name);
    project->base = !name[0] ? FIR_ABC_OBJECT : fir_abc_display_base(resolved);
    if (!project->base)
    {
        qualified_edge(&project->superclass, name, resolved, at);
        project->base = FIR_ABC_AUTHORED_BASE;
    }
    project->final_class = final_class;
    project->dynamic_class = dynamic_class;
    project->constructor_known = 1;
}


/* EN/RU: See source_project.h. / См. source_project.h. */
void source_project_constructor_arity(unsigned parameters, unsigned optional)
{
    project->constructor_parameters = parameters;
    project->constructor_optional = optional;
}


/* EN/RU: See source_project.h. / См. source_project.h. */
void source_project_interface(SourceMark at)
{
    project->base = FIR_ABC_INTERFACE;
    if (!source_class_active())
    {
        reject(at, "AS3 interface requires project compilation");
    }
}


/* EN/RU: See source_project.h. / См. source_project.h. */
void source_project_interface_edge(const char *name, SourceMark at)
{
    if (project->interface_count == FIR_ABC_INTERFACE_LIMIT)
    {
        reject(at, "too many direct AS3 interfaces");
        return;
    }
    const char *resolved = imported_name(name);
    FirAbcImport *edge = &project->interfaces[project->interface_count];
    qualified_edge(edge, name, resolved, at);
    for (unsigned i = 0; i < project->interface_count; ++i)
    {
        if (!strcmp(project->interfaces[i].name, edge->name))
        {
            reject(at, "duplicate AS3 interface");
            return;
        }
    }
    ++project->interface_count;
}


/* EN/RU: See source_project.h. / См. source_project.h. */
int source_project_is_constructor(const char *name)
{
    return !strcmp(local_name(project->exported), name);
}


/* EN/RU: See source_project.h. / См. source_project.h. */
void source_project_result(const FirAbcType *type)
{
    project->result = *type;
    project->result_is_void = type->kind == T_VOID ? FIR_ABC_RESULT_VOID : 0;
}


/* EN/RU: See source_asinc.h. / См. source_asinc.h. */
void source_package_asinc(SourceMark at)
{
    if (project->parameters + (project->variadic != 0) >= FIR_AS_ARGUMENTS)
    {
        reject(at, "asinc forwards up to seven parameters, including its rest Array");
        return;
    }
    project->result_is_void |= FIR_ABC_RESULT_ASINC;
}


/* EN/RU: See source_project.h. / См. source_project.h. */
unsigned source_project_parameter(const FirAbcType *type, int rest, SourceMark at)
{
    if (!project)
    {
        return 0;
    }
    FirAbcClassMember *method = source_class_method();
    if (!fir_abc_parameter_type(type->kind))
    {
        reject(at, "unsupported AS3 parameter type");
        return 0;
    }
    FirAbcClassSource *constructor = source_class_constructor();
    unsigned *count = method ? &method->parameters : constructor ?
        &constructor->constructor_parameters : &project->parameters;
    int *variadic = method ? &method->rest_parameter : constructor ?
        &constructor->constructor_variadic : &project->variadic;
    if (*variadic)
    {
        reject(at, "AS3 rest parameter must be last");
        return 0;
    }
    if (rest)
    {
        if (method && method->accessor != FIR_ABC_ACCESSOR_NONE)
        {
            reject(at, "AS3 accessor cannot have a rest parameter");
            return 0;
        }
        *variadic = 1;
        return *count + 1U;
    }
    if (*count == FIR_AS_ARGUMENTS)
    {
        reject(at, "too many parameters in the scalar AS3 function");
        return 0;
    }
    FirAbcType *types = method ? method->parameter_types : constructor ?
        constructor->constructor_types : project->parameter_types;
    types[*count] = *type;
    return ++*count;
}


/* EN/RU: See source_project.h. / См. source_project.h. */
void source_project_default(const FirAbcDefault *value, SourceMark at)
{
    FirAbcClassMember *method = source_class_method();
    FirAbcClassSource *constructor = source_class_constructor();
    FirAbcDefaults *defaults = method ? &method->defaults : constructor ? &constructor->constructor_defaults : NULL;
    unsigned *count = defaults ? &defaults->count : &project->optional_parameters;
    FirAbcDefault *values = defaults ? defaults->values : project->parameter_defaults;
    if (value->kind != FIR_ABC_DEFAULT_NONE)
    {
        if (*count == FIR_AS_ARGUMENTS)
        {
            reject(at, "too many default AS3 arguments");
            return;
        }
        values[(*count)++] = *value;
    }
    else if (*count)
    {
        reject(at, "required AS3 parameter follows an optional parameter");
    }
}



/* EN/RU: See source_project.h. / См. source_project.h. */
const char *source_project_callable(const char *name)
{
    if (project && !project->base && project->exported[0] &&
        !strcmp(local_name(project->exported), name))
    {
        return project->exported;
    }
    for (unsigned i = 0; project && i < project->count; ++i)
    {
        if (!fir_abc_display_base(project->imports[i].name) &&
            !strcmp(local_name(project->imports[i].name), name))
        {
            return project->imports[i].name;
        }
    }
    return NULL;
}


/* EN/RU: See source_project.h. / См. source_project.h. */
const char *source_project_target(const char *name, SourceMark at)
{
    const char *target = source_project_callable(name);
    if (!target)
    {
        reject(at, "AS3 call needs an imported package function");
    }
    return target;
}


/* EN/RU: See source_project.h. / См. source_project.h. */
void source_abc_argument(int *values, unsigned *count, int value, SourceMark at)
{
    if (*count == FIR_ABC_CALL_ARGUMENTS)
    {
        reject(at, "too many arguments in the scalar AS3 call");
        return;
    }
    values[(*count)++] = value;
}
