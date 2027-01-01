/* Copyright (c) 2026 bhgv
 * EN: Stage independent document members while the Coco/R parser owns the source.
 * RU: Подготавливать отдельные члены документа во время разбора Coco/R.
 */
#include "source_project.h"
#include "source_metadata.h"
#include "source_abc_flow.h"
#include "source_asinc.h"
#include "abc_class_lookup.h"
#include "fir_abc_display.h"
#include "fir_abc_names.h"
#include "source_marked.h"
#include <stdlib.h>

#define FIR_INITIAL_CLASS_MEMBERS 16U /* Initial member allocation in a class. / Начальный резерв. */

static FirAbcClassSource *document; /* Borrowed declarations for this serialized translation. */
static FirAbcClassMember *method;   /* Borrowed active method, NULL in a constructor. */
static FILE *entry;                /* Borrowed root stream while lowering a member body. */
static int constructor_seen;       /* Set after accepting the single authored constructor. */
static int interface_parameters[FIR_ABC_PARAMETER_REGISTERS]; /* Abstract parameter names, including rest. */
static SourceMark member_mark;     /* Copied identifier of the active signature. */
static FirAbcMetadataRange member_metadata; /* Range waiting for its authored trait. */
static int annotated_slot;          /* At least one field in the current group uses the range. */


/* EN: Release pending parser-owned asinc marks before changing translation units.
 * RU: Освободить метки asinc парсера перед переключением исходника. */
static void dispose_asinc_methods(void);
static void reset_tasks(void);


/* EN/RU: See fir_abc_class.h. / См. fir_abc_class.h. */
void fir_abc_class_dispose(FirAbcClassSource *source)
{
    if (!source)
    {
        return;
    }
    if (source->constructor)
    {
        fclose(source->constructor);
    }
    for (size_t i = 0; i < source->count; ++i)
    {
        if (source->members[i].body)
        {
            fclose(source->members[i].body);
        }
        if (source->members[i].initializer)
        {
            fclose(source->members[i].initializer);
        }
    }
    free(source->members);
    free(source->open_sets);
    memset(source, 0, sizeof(*source));
}


/* EN/RU: See source_project.h. / См. source_project.h. */
void source_class_use(FirAbcClassSource *declarations)
{
    dispose_asinc_methods();
    reset_tasks();
    document = declarations;
    method = NULL;
    entry = NULL;
    constructor_seen = 0;
    member_metadata = (FirAbcMetadataRange){0};
    annotated_slot = 0;
}


/* EN/RU: See source_project.h. / См. source_project.h. */
int source_class_active(void)
{
    return document != NULL;
}


/* EN: Reject one member conflict with a diagnostic at its authored identifier.
 * RU: Сообщить о конфликте члена по координатам его имени. */
static void reject(SourceMark at, const char *description)
{
    source_error(FIR_DIAG_SEMANTIC, 0, at.offset, at.length, description);
}


/* EN/RU: See source_metadata.h. / См. source_metadata.h. */
void source_class_metadata(unsigned mark)
{
    member_metadata = source_metadata_since(mark);
    annotated_slot = 0;
}


/* EN/RU: See source_metadata.h. / См. source_metadata.h. */
void source_class_metadata_finish(void)
{
    if (!annotated_slot)
    {
        source_metadata_discard(member_metadata);
    }
    member_metadata = (FirAbcMetadataRange){0};
    annotated_slot = 0;
}


/* EN: Apply the pending range to this method and retire it before parsing the body.
 * RU: Применить ожидающий диапазон к методу и убрать его до разбора тела. */
static void method_metadata(FirAbcClassMember *member)
{
    member->metadata = member_metadata;
    member_metadata = (FirAbcMetadataRange){0};
}


/* EN/RU: See source_project.h. / См. source_project.h. */
unsigned source_class_open_set(const FirAbcOpenSet *set, SourceMark at)
{
    if (!document || !set->count)
    {
        return 0;
    }
    for (unsigned i = 0; i < document->open_count; ++i)
    {
        const FirAbcOpenSet *old = &document->open_sets[i];
        if (old->count == set->count && !memcmp(old->uris, set->uris, sizeof(set->uris[0]) * set->count))
        {
            return i + 1U;
        }
    }
    if (document->open_count == FIR_LIMIT)
    {
        reject(at, "too many AS3 namespace scopes");
        return 0;
    }
    if (document->open_count == document->open_capacity)
    {
        const unsigned capacity = document->open_capacity ? 2U * document->open_capacity : 4U;
        FirAbcOpenSet *sets = realloc(document->open_sets, capacity * sizeof(*sets));
        if (!sets)
        {
            source_error(FIR_DIAG_RESOURCE, 0, at.offset, at.length, "cannot stage AS3 namespace scope");
            return 0;
        }
        document->open_sets = sets;
        document->open_capacity = capacity;
    }
    document->open_sets[document->open_count++] = *set;
    return document->open_count;
}


/* EN: Add a copied checked declaration. Return a borrowed item or NULL.
 * RU: Добавить копию проверенной декларации. Вернуть её либо NULL. */
static FirAbcClassMember *declare(const char *name, FirAbcVisibility visibility, int static_member,
    FirAbcAccessor accessor, SourceMark at)
{
    if (!document)
    {
        reject(at, "AS3 class members require project compilation");
        return NULL;
    }
    const int write = accessor == FIR_ABC_ACCESSOR_SET;
    if (static_member && visibility == FIR_ABC_PROTECTED)
    {
        reject(at, "static protected AS3 members are unavailable");
        return NULL;
    }
    const FirAbcDisplayBase base = source_project_document();
    if (!fir_abc_member_name(name) || (!static_member && !fir_abc_event_base(base) && fir_abc_source_member(name, base)) ||
        fir_abc_class_member(document, name, write, 0, static_member) ||
        !fir_abc_accessor_pair(accessor, visibility,
            fir_abc_class_member(document, name, !write, 0, static_member)))
    {
        reject(at, "invalid, inherited or duplicate AS3 class member");
        return NULL;
    }
    if (document->count == document->capacity)
    {
        const size_t reserve = document->capacity ? 2 * document->capacity : FIR_INITIAL_CLASS_MEMBERS;
        FirAbcClassMember *table = realloc(document->members, reserve * sizeof(*table));
        if (!table)
        {
            source_error(FIR_DIAG_RESOURCE, 0, at.offset, at.length, "cannot stage AS3 class member");
            return NULL;
        }
        document->members = table;
        document->capacity = reserve;
    }
    FirAbcClassMember *member = &document->members[document->count++];
    memset(member, 0, sizeof(*member));
    strcpy(member->name, name);
    member->visibility = visibility;
    member->static_member = static_member;
    member->accessor = accessor;
    member->line = (unsigned)at.line;
    member_mark = at;
    return member;
}


/* EN/RU: See source_project.h. / См. source_project.h. */
FirAbcClassMember *source_class_slot(const char *name, FirAbcVisibility visibility, int static_member,
    int constant_member, SourceMark at)
{
    FirAbcClassMember *slot = declare(name, visibility, static_member, FIR_ABC_ACCESSOR_NONE, at);
    if (slot)
    {
        slot->type.kind = T_F64;
        slot->constant_member = constant_member;
        slot->metadata = member_metadata;
        annotated_slot = 1;
    }
    return slot;
}


/* EN/RU: See source_project.h. / См. source_project.h. */
void source_class_initializer_begin(FirAbcClassMember *slot, const FirAbcType *type, SourceMark at)
{
    if (!slot)
    {
        return;
    }
    slot->type = *type;
    slot->initializer = fir_temporary();
    if (!slot->initializer)
    {
        source_error(FIR_DIAG_RESOURCE, 0, at.offset, at.length, "cannot stage AS3 field initializer");
        return;
    }
    method = slot;
    entry = source_abc_body_begin(slot->initializer);
    fir_source_statement_line(at.line);
}


/* EN/RU: See source_asinc.h. / См. source_asinc.h. */
int source_class_instance_slot(const char *name)
{
    if (!document || !entry || (method && method->static_member))
    {
        return 0;
    }
    const FirAbcDisplayBase base = source_project_document();
    if (fir_abc_allows(fir_abc_source_member(name, base), base, FIR_ABC_READ | FIR_ABC_WRITE))
    {
        return 1;
    }
    const FirAbcClassMember *member = fir_abc_class_member(document, name, 0, 0, 0);
    return member && !member->body && !member->abstract_member && !member->binary_method &&
        member->accessor == FIR_ABC_ACCESSOR_NONE;
}


/* EN/RU: See source_project.h. / См. source_project.h. */
int source_class_instance_initializer(void)
{
    return method && method->initializer && !method->static_member;
}


/* EN/RU: See source_project.h. / См. source_project.h. */
void source_class_initializer_end(int value, SourceMark at)
{
    if (entry)
    {
        source_restore(at);
        source_abc_return(value);
        source_abc_body_end(entry, T_ANY);
        method = NULL;
        entry = NULL;
    }
}


/* EN/RU: See source_project.h. / См. source_project.h. */
void source_class_begin(const char *name, int constructor, FirAbcVisibility visibility, int static_member, int override_member,
    int final_member, FirAbcAccessor accessor, SourceMark at)
{
    if (final_member && constructor)
    {
        reject(at, "AS3 constructor cannot be final");
        return;
    }
    if (override_member && (constructor || visibility == FIR_ABC_PRIVATE || static_member))
    {
        reject(at, "override requires an accessible AS3 instance method");
        return;
    }
    if (constructor)
    {
        if (constructor_seen || visibility != FIR_ABC_VISIBLE || static_member)
        {
            reject(at, "AS3 document needs one public constructor");
            return;
        }
        constructor_seen = 1;
        source_class_metadata_finish();
        if (!document)
        {
            return;
        }
    }
    else
    {
        method = declare(name, visibility, static_member, accessor, at);
        if (!method)
        {
            return;
        }
        method->override_member = override_member;
        method->final_member = final_member;
        method_metadata(method);
    }
    FILE *body = fir_temporary();
    if (!body)
    {
        source_error(FIR_DIAG_RESOURCE, 0, at.offset, at.length, "cannot stage AS3 method");
        return;
    }
    if (constructor)
    {
        document->constructor = body;
    }
    else
    {
        method->body = body;
    }
    entry = source_abc_body_begin(body);
}


/* EN/RU: See source_project.h. / См. source_project.h. */
void source_class_end(void)
{
    if (method && !fir_abc_accessor_signature(method))
    {
        reject(member_mark, "invalid AS3 accessor signature");
    }
    if (!method && entry && document)
    {
        source_project_constructor_arity(document->constructor_parameters, document->constructor_defaults.count);
    }
    if (!method || !method->abstract_member)
    {
        source_abc_body_end(entry, method ? method->type.kind : T_VOID);
    }
    entry = NULL;
    method = NULL;
}


#include "source_asinc.inc"
#include "source_tasks.inc"


/* EN/RU: See source_project.h. / См. source_project.h. */
void source_class_interface_method(const char *name, FirAbcAccessor accessor, SourceMark at)
{
    method = declare(name, FIR_ABC_VISIBLE, 0, accessor, at);
    if (method)
    {
        method->abstract_member = 1;
        method_metadata(method);
    }
}


/* EN/RU: See source_project.h. / См. source_project.h. */
int source_class_interface_parameter(int name, unsigned slot, SourceMark at)
{
    if (!method || !method->abstract_member)
    {
        return 0;
    }
    for (unsigned i = 0; i + 1U < slot; ++i)
    {
        if (interface_parameters[i] == name)
        {
            reject(at, "duplicate AS3 interface parameter");
            return 1;
        }
    }
    interface_parameters[slot - 1U] = name;
    return 1;
}


/* EN/RU: See source_project.h. / См. source_project.h. */
FirAbcClassMember *source_class_method(void)
{
    return method;
}


/* EN/RU: See source_project.h. / См. source_project.h. */
FirAbcClassSource *source_class_constructor(void)
{
    return document && entry && !method ? document : NULL;
}
