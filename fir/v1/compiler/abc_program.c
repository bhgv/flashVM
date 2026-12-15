/* Copyright (c) 2026 bhgv
 * EN: Assemble an ABC 46.16 script after successful FIR lowering.
 * RU: Собрать скрипт ABC 46.16 после успешного понижения FIR.
 */
#include "abc_internal.h"
#include "fir_abc_names.h"
#include "fir_abc_project.h"
#include "fir_abc_e4x.h"
#include <stdlib.h>
#include <string.h>

#define ABC_NAMESPACE_PRIVATE 0x05U /* Distinct lexical namespace. / Отдельное пространство класса. */
#define ABC_MULTINAME_L_KIND 0x1bU /* Public runtime local name. / Вычисляемое публичное имя. */
#define ABC_NAMESPACE_VALUE 0x08U /* Ordinary namespace including typed ABC interface calls. */
#define ABC_NAMESPACE_PACKAGE 0x16U /* Public package namespace. / Пространство пакета. */
#define ABC_NAMESPACE_INTERNAL 0x17U /* Package access. / Доступ в пределах пакета. */
#define ABC_NAMESPACE_PROTECTED 0x18U /* Instance protected namespace. / Пространство protected. */
#define ABC_QNAME_KIND 0x07U        /* Statically resolved QName. / Статическое имя. */


/* EN/RU: See abc_internal.h. / См. abc_internal.h. */
void fir_abc_bytes(FirAbcBuffer *buffer, const void *data, size_t size)
{
    if (buffer->failed || !size)
    {
        return;
    }
    if (size > FIR_ABC_LIMIT - buffer->size)
    {
        buffer->failed = 1;
        return;
    }
    const size_t required = buffer->size + size;
    if (required > buffer->capacity)
    {
        size_t reserve = buffer->capacity ? buffer->capacity : 256;
        while (reserve < required)
        {
            reserve *= 2;
        }
        unsigned char *allocation = realloc(buffer->data, reserve);
        if (!allocation)
        {
            buffer->failed = 1;
            return;
        }
        buffer->data = allocation;
        buffer->capacity = reserve;
    }
    memcpy(buffer->data + buffer->size, data, size);
    buffer->size = required;
}


/* EN/RU: See abc_internal.h. / См. abc_internal.h. */
void fir_abc_byte(FirAbcBuffer *buffer, unsigned value)
{
    const unsigned char byte = (unsigned char)value;
    fir_abc_bytes(buffer, &byte, 1);
}


/* EN/RU: See abc_internal.h. / См. abc_internal.h. */
void fir_abc_uint(FirAbcBuffer *buffer, uint32_t value)
{
    while (value >= 128)
    {
        fir_abc_byte(buffer, (unsigned)(value & 127) | 128);
        value >>= 7;
    }
    fir_abc_byte(buffer, (unsigned)value);
}


/* EN/RU: See abc_internal.h. / См. abc_internal.h. */
void fir_abc_operand(FirAbcBuffer *buffer, unsigned opcode, unsigned value)
{
    fir_abc_byte(buffer, opcode);
    fir_abc_uint(buffer, value);
}


/* EN: Append one counted UTF-8 spelling while borrowing its bytes.
 * RU: Дописать строку UTF-8 с длиной, заимствуя её байты. */
static unsigned string_bytes(FirAbcProgram *program, const char *value, size_t length)
{
    fir_abc_uint(&program->strings, (uint32_t)length);
    fir_abc_bytes(&program->strings, value, length);
    return ++program->string_count;
}


/* EN/RU: See abc_internal.h. / См. abc_internal.h. */
unsigned fir_abc_string(FirAbcProgram *program, const char *value)
{
    return string_bytes(program, value, strlen(value));
}


/* EN: Save the namespace kind and spelling index, returning its nonzero pool index.
 * RU: Записать тип и имя пространства, вернуть его ненулевой индекс. */
static unsigned name_space(FirAbcProgram *program, unsigned kind, unsigned text)
{
    fir_abc_byte(&program->spaces, kind);
    fir_abc_uint(&program->spaces, text);
    return ++program->space_count;
}


/* EN/RU: See abc_internal.h. / См. abc_internal.h. */
unsigned fir_abc_private_space(FirAbcProgram *program, const char *name)
{
    return name_space(program, ABC_NAMESPACE_PRIVATE, fir_abc_string(program, name));
}


/* EN/RU: See abc_internal.h. / См. abc_internal.h. */
unsigned fir_abc_internal_space(FirAbcProgram *program, const char *qualified)
{
    const char *separator = strrchr(qualified, '.');
    const unsigned uri = separator ? string_bytes(program, qualified, (size_t)(separator - qualified)) : 0;
    return name_space(program, ABC_NAMESPACE_INTERNAL, uri);
}


/* EN: Encode the namespace URI formed from a qualified class name.
 * RU: Записать URI пространства по полному имени класса. */
static unsigned class_space(FirAbcProgram *program, const char *name, unsigned kind)
{
    char uri[FIR_TEXT];
    strcpy(uri, name);
    char *separator = strrchr(uri, '.');
    if (separator)
    {
        *separator = ':';
    }
    return name_space(program, kind, fir_abc_string(program, uri));
}


/* EN/RU: See abc_internal.h. / См. abc_internal.h. */
unsigned fir_abc_interface_space(FirAbcProgram *program, const char *name)
{
    return class_space(program, name, ABC_NAMESPACE_VALUE);
}

/* EN/RU: See abc_internal.h. / См. abc_internal.h. */
unsigned fir_abc_protected_space(FirAbcProgram *program, const char *name, int exact)
{
    return exact ? name_space(program, ABC_NAMESPACE_PROTECTED, fir_abc_string(program, name)) :
        class_space(program, name, ABC_NAMESPACE_PROTECTED);
}

/* EN: Copy the checked direct interface names into the constant pool before writing ABC.
 * RU: Записать проверенные имена прямых интерфейсов в пул до выпуска ABC. */
static int interface_names(FirAbcProgram *program, const FirAbcSourceUnit *unit)
{
    if (unit->interface_count > FIR_ABC_INTERFACE_LIMIT)
    {
        return 0;
    }
    program->interface_count = unit->interface_count;
    for (unsigned i = 0; i < unit->interface_count; ++i)
    {
        const char *name = unit->interfaces[i].name;
        if (!memchr(name, 0, FIR_TEXT) || !fir_abc_name(name))
        {
            return 0;
        }
        program->interfaces[i] = fir_abc_qname(program, name);
    }
    return 1;
}


/* EN/RU: See abc_internal.h. / См. abc_internal.h. */
unsigned fir_abc_name_in(FirAbcProgram *program, const char *name, unsigned space)
{
    const unsigned text = fir_abc_string(program, name);
    fir_abc_byte(&program->names, ABC_QNAME_KIND);
    fir_abc_uint(&program->names, space);
    fir_abc_uint(&program->names, text);
    return ++program->name_count;
}


/* EN/RU: See abc_internal.h. / См. abc_internal.h. */
unsigned fir_abc_authored_name(FirAbcProgram *program, const char *operand)
{
    const char *uri = fir_abc_member_namespace(operand);
    if (!uri)
    {
        return fir_abc_qname(program, operand);
    }
    const unsigned space = name_space(program, ABC_NAMESPACE_VALUE, fir_abc_string(program, uri));
    const unsigned text = string_bytes(program, operand, (size_t)(uri - operand - 1));
    fir_abc_byte(&program->names, ABC_QNAME_KIND);
    fir_abc_uint(&program->names, space);
    fir_abc_uint(&program->names, text);
    return ++program->name_count;
}


/* EN/RU: See abc_internal.h. / См. abc_internal.h. */
unsigned fir_abc_public_late(FirAbcProgram *program)
{
    if (!program->public_late)
    {
        program->public_late = fir_abc_xml_late(program, NULL, 0, 0);
    }
    return program->public_late;
}


/* EN/RU: See abc_internal.h. / См. abc_internal.h. */
unsigned fir_abc_xml_late(FirAbcProgram *program, const char *const *uris, unsigned count,
                          unsigned flags)
{
    const unsigned attribute = flags & FIR_ABC_XML_ATTRIBUTE;
    if (flags & FIR_ABC_XML_QUALIFIED)
    {
        fir_abc_byte(&program->names, attribute ? 0x12 : 0x11); /* RTQNameLA / RTQNameL. */
    }
    else
    {
        unsigned spaces[FIR_AS_ARGUMENTS] = {flags & FIR_ABC_XML_ANY_NAMESPACE ? 0U : 1U};
        unsigned space_count = 1;
        for (unsigned i = 0; i < count; ++i)
        {
            if (*uris[i])
            {
                spaces[space_count++] = name_space(program, 0x08, fir_abc_string(program, uris[i]));
            }
        }
        fir_abc_uint(&program->space_sets, space_count);
        for (unsigned i = 0; i < space_count; ++i)
        {
            fir_abc_uint(&program->space_sets, spaces[i]);
        }
        fir_abc_byte(&program->names, attribute ? 0x1c : ABC_MULTINAME_L_KIND);
        fir_abc_uint(&program->names, ++program->space_set_count);
    }
    return ++program->name_count;
}


/* EN/RU: See abc_internal.h. / См. abc_internal.h. */
unsigned fir_abc_qname(FirAbcProgram *program, const char *qualified)
{
    const char *separator = strrchr(qualified, '.');
    unsigned space = program->space_count ? 1 : name_space(program, ABC_NAMESPACE_PACKAGE, 0);
    if (separator)
    {
        space = name_space(program, ABC_NAMESPACE_PACKAGE,
            string_bytes(program, qualified, (size_t)(separator - qualified)));
    }
    return fir_abc_name_in(program, separator ? separator + 1 : qualified, space);
}


/* EN/RU: See abc_internal.h. / См. abc_internal.h. */
unsigned fir_abc_double(FirAbcProgram *program, double value)
{
    uint64_t bits;
    memcpy(&bits, &value, sizeof(bits));
    for (unsigned i = 0; i < sizeof(bits); ++i)
    {
        fir_abc_byte(&program->doubles, (unsigned)(bits >> (i * 8)));
    }
    return ++program->double_count;
}


/* EN: Append a complete pool with the implicit default entry at index zero.
 * RU: Дописать пул с неявным значением по индексу ноль. */
static void pool(FirAbcBuffer *file, const FirAbcBuffer *entries, unsigned count)
{
    fir_abc_uint(file, count + 1);
    fir_abc_bytes(file, entries->data, entries->size);
}


/* EN/RU: See abc_internal.h. / См. abc_internal.h. */
void fir_abc_body(FirAbcBuffer *file, unsigned method, unsigned stack, unsigned locals,
    unsigned outer, unsigned scope, const unsigned char *code, size_t size)
{
    fir_abc_uint(file, method);
    fir_abc_uint(file, stack);
    fir_abc_uint(file, locals);
    fir_abc_uint(file, outer);
    fir_abc_uint(file, scope);
    fir_abc_uint(file, (uint32_t)size);
    fir_abc_bytes(file, code, size);
    fir_abc_byte(file, 0);
    fir_abc_byte(file, 0);
}


/* EN: Append signatures, the optional method trait and the owned script bodies.
 * RU: Дописать сигнатуры, необязательный член метода и тела скрипта. */
static void script(FirAbcBuffer *file, const FirAbcProgram *program, const FirModule *module)
{
    const int function = program->exported != 0;
    const unsigned char initializer[] = {0, 0, 0, (unsigned char)(function ? 0 : program->body_flags)};
    fir_abc_byte(file, function ? 2 : 1);
    fir_abc_bytes(file, initializer, sizeof(initializer));
    if (function)
    {
        fir_abc_uint(file, program->parameters);
        fir_abc_uint(file, program->root_result);
        for (unsigned i = 0; i < program->parameters; ++i)
        {
            fir_abc_uint(file, program->root_parameters[i]);
        }
        fir_abc_uint(file, program->label);
        fir_abc_method_options(file, &program->root_defaults, program->body_flags);
    }
    const unsigned char header[] = {0, 0, 1, 0}; /* No metadata/classes, one script. */
    fir_abc_bytes(file, header, sizeof(header));
    fir_abc_byte(file, function ? 1 : 0);
    if (function)
    {
        fir_abc_uint(file, program->exported);
        const unsigned char method_trait[] = {1, 0, 1}; /* Method trait, auto dispatch id, method 1. */
        fir_abc_bytes(file, method_trait, sizeof(method_trait));
    }
    fir_abc_byte(file, function ? 2 : 1);
    if (function)
    {
        const unsigned char ready[] = {0x47}; /* The trait supplies the method. / Метод задан членом. */
        fir_abc_body(file, 0, 0, 1, 0, 0, ready, sizeof(ready));
    }
    fir_abc_body(file, function ? 1 : 0, program->stack, fir_abc_local_start(program) + (unsigned)module->value_count,
        function ? 1 : 0, 1, program->code.data, program->code.size);
}


/* EN: Verify, lower and write one complete block using optional document traits.
 * RU: Проверить, понизить и записать полный блок с необязательными членами документа. */
static int assemble(FILE *output, FirModule *module, const FirAbcSourceUnit *unit,
    const FirAbcDocumentLink *link, const char *source, char *error, size_t capacity)
{
    if (!output || !module || module->avm1_frame || module->avm1_asinc || module->avm1_worker_count ||
        (link && (!unit || (unit->base != FIR_ABC_NO_BASE) != (link->source != NULL) || !link->diagnostic)) ||
        (unit && (module->source_semantics != FIR_ABC_PROJECT || unit->parameters > FIR_AS_ARGUMENTS ||
            !memchr(unit->exported, 0, sizeof(unit->exported)) ||
            ((unsigned)unit->base > FIR_ABC_ARRAY || unit->base == FIR_ABC_AUTHORED_BASE) ||
            (!link && (unit->interface_count || unit->base == FIR_ABC_INTERFACE)) ||
            (unit->base && (unit->parameters || !unit->exported[0])) ||
            (unit->exported[0] ? !fir_abc_name(unit->exported) : unit->parameters != 0))))
    {
        if (error && capacity)
        {
            snprintf(error, capacity, "invalid scalar ABC script, function or document class");
        }
        return 0;
    }
    if (!fir_verify(module, error, capacity))
    {
        return 0;
    }
    if (link && (!fir_abc_check_class_links(module, unit, link->source, link->providers,
            link->count, link->diagnostic, error, capacity) ||
        (link->optimize && !fir_optimise(module, error, capacity))))
    {
        return 0;
    }
    FirAbcProgram *program = calloc(1, sizeof(*program));
    if (!program)
    {
        if (error && capacity)
        {
            snprintf(error, capacity, "out of memory for ABC program");
        }
        return 0;
    }
    FirAbcBuffer file = {0};
    program->link = link;
    program->scope_name = unit ? unit->exported : NULL;
    fir_abc_qname(program, "trace");
    program->stack = 2;
    int options_ready = 1; /* Class metadata or package function defaults validated. */
    if (unit && unit->exported[0])
    {
        program->exported = fir_abc_qname(program, unit->exported);
        program->base = unit->base;
        if (program->base)
        {
            program->final_class = unit->final_class;
            program->dynamic_class = unit->dynamic_class;
            options_ready = interface_names(program, unit) &&
                fir_abc_class_names(program, link ? link->source : NULL);
        }
        else
        {
            program->label = fir_abc_string(program, unit->exported);
            program->number = fir_abc_qname(program, "Number");
            fir_abc_parameters(program, unit->parameters, unit->parameter_types, unit->variadic);
            program->value_result = !unit->result_is_void;
            FirAbcType result = unit->result;
            if (result.kind == T_VOID && program->value_result)
            {
                result.kind = T_F64;
            }
            if (!program->value_result)
            {
                program->root_result = fir_abc_qname(program, "void");
            }
            options_ready = (!program->value_result || fir_abc_formals(program, &program->root_result, &result, 1)) &&
                fir_abc_formals(program, program->root_parameters, unit->parameter_types, unit->parameters) &&
                fir_abc_defaults(program, &program->root_defaults, unit->parameter_types, unit->parameters,
                    unit->optional_parameters, unit->parameter_defaults);
        }
    }
    if (source && *source)
    {
        program->source_file = fir_abc_string(program, source);
    }
    if (!options_ready && error && capacity)
    {
        snprintf(error, capacity, "invalid or oversized AS3 class hierarchy");
    }
    int ok = options_ready && (program->base ? fir_abc_class_bodies(program, module, unit, link, error, capacity) :
        fir_abc_lower(program, module, error, capacity));
    if (ok && program->space_sets.failed)
    {
        ok = 0;
        if (error && capacity)
        {
            snprintf(error, capacity, "could not write ABC namespace sets");
        }
    }
    if (ok)
    {
        const unsigned char version[] = {16, 0, 46, 0};
        fir_abc_bytes(&file, version, sizeof(version));
        pool(&file, &program->ints, program->int_count);
        pool(&file, &program->uints, program->uint_count);
        pool(&file, &program->doubles, program->double_count);
        pool(&file, &program->strings, program->string_count);
        pool(&file, &program->spaces, program->space_count);
        pool(&file, &program->space_sets, program->space_set_count);
        pool(&file, &program->names, program->name_count);
        if (program->base)
        {
            fir_abc_class(&file, program);
        }
        else
        {
            script(&file, program, module);
        }
        ok = !file.failed && fwrite(file.data, 1, file.size, output) == file.size;
        if (!ok && error && capacity)
        {
            snprintf(error, capacity, "could not write ABC");
        }
    }
    free(file.data);
    free(program->code.data);
    free(program->names.data);
    free(program->space_sets.data);
    free(program->spaces.data);
    free(program->strings.data);
    free(program->doubles.data);
    free(program->ints.data);
    free(program->uints.data);
    free(program->root.code.data);
    free(program->class_init.code.data);
    for (size_t i = 0; program->members && i < program->document->count; ++i)
    {
        free(program->members[i].body.code.data);
    }
    free(program->members);
    free(program);
    return ok;
}


/* EN/RU: See fir_abc_project.h. / См. fir_abc_project.h. */
int fir_abc_module(FILE *output, FirModule *module, const FirAbcSourceUnit *unit,
    const char *source, char *error, size_t capacity)
{
    return assemble(output, module, unit, NULL, source, error, capacity);
}


/* EN/RU: See fir_abc_class.h. / См. fir_abc_class.h. */
int fir_abc_document(FILE *output, FirModule *entry, const FirAbcSourceUnit *unit,
    const FirAbcClassSource *declarations, const FirAbcSourceUnit *providers, size_t count,
    int optimize, const char *source, FirSourceDiagnostic *diagnostic, char *error, size_t capacity)
{
    const FirAbcDocumentLink link = {declarations, providers, count, optimize, diagnostic};
    if (diagnostic)
    {
        memset(diagnostic, 0, sizeof(*diagnostic));
    }
    return assemble(output, entry, unit, &link, source, error, capacity);
}


/* EN/RU: See fir_abc.h. / См. fir_abc.h. */
int fir_abc_debug(FILE *output, FirModule *module, const char *source, char *error, size_t capacity)
{
    return fir_abc_module(output, module, NULL, source, error, capacity);
}


/* EN/RU: See fir_abc.h. / См. fir_abc.h. */
int fir_abc(FILE *output, FirModule *module, char *error, size_t capacity)
{
    return fir_abc_debug(output, module, NULL, error, capacity);
}
