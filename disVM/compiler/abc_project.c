/* Copyright (c) 2026 bhgv
 * EN: Compile and link borrowed AS3 source buffers inside the native Dis compiler.
 * RU: Компилировать и связывать заимствованные исходники AS3 в компиляторе Dis.
 */
#include "engine_internal.h"
#include "abc_libraries.h"
#include "abc_sources.h"
#include "frame_actions.h"
#include "fir_abc_class.h"
#include "swl.h"
#include "../../common/debug/abc_source.h"
#include <stdlib.h>
#include <string.h>


/* EN: Borrow paths and own the text FIR and object bytes until the link completes.
 * RU: Заимствовать пути и владеть FIR и объектными байтами до завершения линковки. */
typedef struct
{
    FILE *fir[DVM_AS3_MAX_UNITS];                 /* Private staged FIR, in source order. */
    DvmAbcSources declarations;                    /* Owned source metadata and class bodies. */
    DvmAbcLibraries libraries;                    /* Owned SWC blocks and link declarations. */
    SwlAbcBlock blocks[DVM_AS3_MAX_UNITS];          /* Owned object bytes in link order. */
    FirModule *module;                            /* One reused verified FIR table. */
    int debug;                                   /* Full project or authored scene positions. */
} Project;


/* EN: Stage exact source bytes then run the ordinary Coco/R scalar frontend.
 * RU: Подготовить точные байты исходника и вызвать скалярный фронтенд Coco/R. */
static int translate(Project *project, size_t index, const DvmAs3Input *source, DvmCompileOutput *output)
{
    FILE *input = fir_temporary();
    FILE *fir = project->fir[index] = fir_temporary();
    output->stage = DVM_COMPILE_RESOURCE;
    int passed = input && fir && (!source->size || fwrite(source->data, 1, source->size, input) == source->size) &&
        fseek(input, 0, SEEK_SET) == 0;
    if (passed)
    {
        FirSourceDiagnostic point;
        output->stage = DVM_COMPILE_SOURCE;
        FirAbcSourceUnit *unit = &project->declarations.units[index];
        passed = (project->debug ? fir_source_abc_class_debug : fir_source_abc_class)(
            input, fir, unit, &project->declarations.classes[index],
            output->message, sizeof(output->message), &point);
        const int function = unit->exported[0] && !unit->base;
        if (passed && (index ? !unit->exported[0] : function))
        {
            const char *message = index ? "AS3 library needs a public package function or class" :
                "AS3 project needs an entry script or document class";
            snprintf(output->message, sizeof(output->message), "%s", message);
            point.kind = FIR_DIAG_SEMANTIC;
            point.has_location = 1;
            point.line = 1;
            point.byte_length = 0;
            passed = 0;
        }
        if (!passed)
        {
            dvm_abc_location(output, &point, index ? source->path : NULL);
        }
    }
    if (input)
    {
        fclose(input);
    }
    if (passed)
    {
        output->stage = DVM_COMPILE_OK;
    }
    return passed;
}


#include "abc_project_index.inc"


/* EN: Verify one staged CFG, resolve calls and produce a counted owned object.
 * RU: Проверить временный CFG, разрешить вызовы и выдать собственный объект. */
static int compile_module(Project *project, size_t index, size_t count, const DvmAs3Input *source,
    int optimize, int debug, DvmCompileOutput *output)
{
    const FirAbcSourceUnit *unit = &project->declarations.units[index];
    const FirAbcClassSource *class_source = &project->declarations.classes[index];
    FILE *fir = unit->base && class_source->constructor ? class_source->constructor : project->fir[index];
    FirModule *module = project->module;
    char *message = output->message;
    const size_t capacity = sizeof(output->message);
    output->stage = DVM_COMPILE_VERIFY;
    if (fseek(fir, 0, SEEK_SET) || !fir_parse(fir, module, message, capacity) ||
        !fir_verify(module, message, capacity))
    {
        return 0;
    }
    FirSourceDiagnostic point = {0};
    size_t declarations = 0;
    const FirAbcSourceUnit *providers = project->libraries.providers ? project->libraries.providers : project->declarations.units;
    if (!dvm_abc_library_providers(&project->libraries, project->declarations.units, count, index,
            &declarations, &point, message, capacity) ||
        (!unit->base && !fir_abc_check_links(module, unit, providers, declarations, &point, message, capacity)))
    {
        output->stage = DVM_COMPILE_SOURCE;
        dvm_abc_location(output, &point, index ? source->path : NULL);
        return 0;
    }
    output->stage = DVM_COMPILE_RESOURCE;
    FILE *object = fir_temporary();
    if (!object)
    {
        return 0;
    }
    output->stage = DVM_COMPILE_BACKEND;
    /* The library path identifies the imported source. IDE unit one keeps its
     * historical key. / Путь библиотеки определяет импортированный исходник. */
    const char *location = debug ? (index ? source->path : FVM_ABC_IDE_SOURCE) : NULL;
    int emitted;
    if (debug == DVM_AS3_DEBUG_SCENE)
    {
        SceneSourceRanges table;
        emitted = scene_ranges(source, index == 0, &table);
        if (emitted)
        {
            emitted = fir_abc_document_ranges(object, module, unit, unit->base ? class_source : NULL,
                providers, declarations, table.ranges, table.count, &point, message, capacity);
        }
        else
        {
            snprintf(message, capacity, "invalid AS3 scene source ranges");
        }
    }
    else
    {
        emitted = fir_abc_document(object, module, unit, unit->base ? class_source : NULL,
            providers, declarations, optimize, location, &point, message, capacity);
    }
    if (emitted)
    {
        unsigned char *data = NULL;
        size_t size = 0;
        output->stage = dvm_compiler_capture(object, &data, &size);
        if (output->stage == DVM_COMPILE_OK)
        {
            const SwlAbcBlock block = {data, size, source->path, index != 0};
            project->blocks[index] = block;
        }
    }
    else if (point.kind)
    {
        output->stage = DVM_COMPILE_SOURCE;
        dvm_abc_location(output, &point, index ? source->path : NULL);
    }
    fclose(object);
    return output->stage == DVM_COMPILE_OK;
}


/* EN: Accept exactly one linked image into the empty output owned by the caller.
 * RU: Записать целиком связанный образ в пустой результат владельца. */
static int publish(void *user, const unsigned char *data, size_t size)
{
    DvmCompileOutput *output = user;
    if (size > DVM_COMPILER_MAX_RESULT)
    {
        output->stage = DVM_COMPILE_LIMIT;
        return 0;
    }
    output->stage = DVM_COMPILE_RESOURCE;
    output->artifact = malloc(size);
    if (!output->artifact)
    {
        return 0;
    }
    memcpy(output->artifact, data, size);
    output->artifact_size = size;
    output->stage = DVM_COMPILE_OK;
    return 1;
}


/* EN: Match an explicitly supplied SWLP1 snapshot to the entry's logical stem.
 * RU: Сопоставить переданный снимок SWLP1 с основой логического пути входа. */
static int scene_for(const char *entry, const char *path)
{
    const size_t length = strlen(entry);
    return length > 4 && !strcmp(entry + length - 4, ".as3") &&
        strlen(path) == length + 1 && !strncmp(entry, path, length - 4) &&
        !strcmp(path + length - 4, ".swlp");
}


/* EN: Admit immutable snapshots and identify the optional sibling scene plan.
 * RU: Проверить неизменяемые снимки и найти необязательный соседний план. */
static int admit(const DvmAs3Input *sources, size_t count, int optimize, int debug,
    const DvmAs3Input **scene, DvmCompileOutput *output)
{
    if (!sources || !count || count > DVM_AS3_MAX_UNITS || count > FVM_ABC_SOURCE_UNITS || (optimize != 0 && optimize != 1) ||
        (debug != 0 && debug != 1 && debug != DVM_AS3_DEBUG_SCENE))
    {
        return 0;
    }
    for (size_t i = 0; i < count; ++i)
    {
        const DvmAs3Input *source = &sources[i];
        if (!source->path || !source->path[0] || strlen(source->path) >= DVM_COMPILER_MAX_PATH ||
            strpbrk(source->path, "\r\n") || (!source->data && source->size))
        {
            return 0;
        }
        const int layout = i != 0 && scene_for(sources[0].path, source->path);
        const size_t limit = layout ? DVM_SCENE_PLAN_LIMIT :
            (i && dvm_abc_is_swc(source->path) ? DVM_AS3_SWC_LIMIT : DVM_COMPILER_MAX_SOURCE);
        if (source->size > limit)
        {
            output->stage = DVM_COMPILE_LIMIT;
            return 0;
        }
        if (layout)
        {
            *scene = source;
        }
        for (size_t j = 0; j < i; ++j)
        {
            if (!strcmp(source->path, sources[j].path))
            {
                return 0;
            }
        }
    }
    return debug != DVM_AS3_DEBUG_SCENE || (*scene && !optimize);
}


/* EN: Publish the prepared ABC with the optional borrowed timeline.
 * RU: Опубликовать готовый ABC с необязательным заимствованным таймлайном. */
static int link_movie(const SwlAbcBlock *blocks, size_t count, const char *document_class,
    const DvmAs3Input *scene, const DvmAbcLibraries *libraries,
    unsigned target, DvmAs3Encoding encoding, DvmCompileOutput *output)
{
    const SwlOptions options = {640, 480, 12, 0};
    const void *layout = scene ? (scene->data ? scene->data : (const void *)"") : NULL;
    const SwlAbcProject project = {blocks, count, libraries->items, libraries->count,
        document_class, layout, scene ? scene->size : 0};
    const SwlAbcEncoding wire = encoding == DVM_AS3_ZWS ? SWL_ABC_ZWS :
        encoding == DVM_AS3_CWS ? SWL_ABC_CWS : SWL_ABC_FWS;
    const int ok = target ?
        swl_link_swc_reachable_ex(&options, &project, target, wire, publish, output,
            output->message, sizeof(output->message)) :
        swl_link_swc_reachable(&options, &project, 1, publish, output,
            output->message, sizeof(output->message));
    if (!ok && scene && output->stage == DVM_COMPILE_BACKEND && strstr(output->message, "scene"))
    {
        FirSourceDiagnostic point = {0};
        point.kind = FIR_DIAG_SEMANTIC;
        point.has_location = 1;
        point.line = 1;
        output->stage = DVM_COMPILE_SOURCE;
        dvm_abc_location(output, &point, scene->path);
    }
    return ok;
}


/* EN: Borrow the resolver and its staged inputs for selection and parsing.
 * RU: Заимствовать resolver и его снимки на время выбора и разбора. */
typedef struct
{
    Project *project;       /* Owns parsed declarations. / Владелец деклараций. */
    DvmAs3Input *units;      /* Mutable borrowed snapshot table. / Таблица снимков. */
    DvmAs3Resolve resolve;   /* Caller source provider. / Поставщик исходников. */
    void *user;             /* Borrowed resolver state. / Состояние поставщика. */
} Discovery;


/* EN: Read one candidate, parse it and verify its exact declaration before selection.
 * RU: Прочитать и разобрать кандидат, сверив точное объявление до выбора. */
static int discover_source(void *user, const char *name, size_t index, DvmCompileOutput *output)
{
    Discovery *discovery = user;
    DvmAs3Input input = {0};
    int found = discovery->resolve(discovery->user, discovery->project->declarations.units[0].exported,
        name, &input);
    if (found <= 0)
    {
        return found;
    }
    if (index >= DVM_AS3_MAX_UNITS || input.size > DVM_COMPILER_MAX_SOURCE)
    {
        output->stage = DVM_COMPILE_LIMIT;
        return -1;
    }
    if (!input.path || !input.path[0] || strlen(input.path) >= DVM_COMPILER_MAX_PATH ||
        strpbrk(input.path, "\r\n") || (!input.data && input.size))
    {
        return -1;
    }
    for (size_t i = 0; i < index; ++i)
    {
        if (!strcmp(discovery->units[i].path, input.path))
        {
            return 0;
        }
    }
    discovery->units[index] = input;
    if (!translate(discovery->project, index, &input, output))
    {
        return -1;
    }
    if (strcmp(discovery->project->declarations.units[index].exported, name))
    {
        FirSourceDiagnostic point = {0};
        point.kind = FIR_DIAG_SEMANTIC;
        point.has_location = 1;
        point.line = 1;
        output->stage = DVM_COMPILE_SOURCE;
        snprintf(output->message, sizeof(output->message), "AS3 discovered source must declare %s", name);
        dvm_abc_location(output, &point, input.path);
        return -1;
    }
    return 1;
}


/* EN: Match the runtime's AUTO profile for one exact target container.
 * RU: Сопоставить точному контейнеру профиль AUTO runtime. */
static unsigned target_profile(unsigned version)
{
    switch (version)
    {
#define FVM_AS3_SWF_LEVEL(swf, automatic, ceiling) case swf: return automatic;
#include "../../common/as3profile/swf_levels.inc"
#undef FVM_AS3_SWF_LEVEL
    default: return 0;
    }
}


/* EN: Check the target syntax without entering the parser or a dependency resolver.
 * RU: Проверить синтаксис target до парсера и поиска зависимостей. */
static int valid_target(unsigned version, DvmAs3Encoding encoding)
{
    return version >= 9 && version <= 13 &&
        (encoding == DVM_AS3_FWS || encoding == DVM_AS3_CWS ||
            (encoding == DVM_AS3_ZWS && version == 13));
}


/* EN/RU: See compiler_engine.h. / См. compiler_engine.h. */
int dvm_as3_target_available(unsigned swf_version, DvmAs3Encoding encoding)
{
    return valid_target(swf_version, encoding) &&
        (encoding != DVM_AS3_ZWS || swl_zws_available());
}


/* EN: Link borrowed project sources, optionally copying the selected sources
 * into a separate index for the caller's editor. The result owns all bytes.
 * RU: Связать заимствованные исходники и при необходимости скопировать
 * выбранные файлы в индекс редактора. Результат владеет всеми массивами. */
static void compile_project(const DvmAs3Input *inputs, size_t count, int optimize,
    int debug, int source_map, int exact, unsigned target, DvmAs3Encoding encoding,
    DvmAs3Resolve resolve, void *user, DvmCompileOutput *output)
{
    if (!output)
    {
        return;
    }
    const int paths_only = debug == DVM_AS3_LIST_SOURCES;
    if (paths_only)
    {
        debug = 0;
    }
    memset(output, 0, sizeof(*output));
    output->stage = DVM_COMPILE_INVALID;
    output->offset = -1;
    if (exact && !valid_target(target, encoding))
    {
        snprintf(output->message, sizeof(output->message), "invalid AS3 SWF target or encoding");
        return;
    }
    if (exact && !dvm_as3_target_available(target, encoding))
    {
        output->stage = DVM_COMPILE_BACKEND;
        snprintf(output->message, sizeof(output->message), "AS3 ZWS encoder unavailable");
        return;
    }
    DvmAs3Input sources[DVM_AS3_MAX_UNITS];
    const DvmAs3Input *scene = NULL;
    if (inputs && count <= DVM_AS3_MAX_UNITS)
    {
        memcpy(sources, inputs, count * sizeof(*sources));
    }
    if (!inputs || !admit(sources, count, optimize, debug, &scene, output))
    {
        snprintf(output->message, sizeof(output->message), "invalid or oversized AS3 source set");
        return;
    }
    output->stage = DVM_COMPILE_RESOURCE;
    Project *project = calloc(1, sizeof(*project));
    if (!project)
    {
        snprintf(output->message, sizeof(output->message), "cannot allocate AS3 project");
        return;
    }
    project->module = malloc(sizeof(*project->module));
    project->debug = debug;
    FirTemporaryFactory previous = fir_temporary_factory(dvm_build_memory_stream);
    int ok = project->module && translate(project, 0, &sources[0], output);
    for (size_t i = 1; ok && i < count; ++i)
    {
        project->declarations.errors[i].offset = -1;
        if (scene != &sources[i] && !dvm_abc_is_swc(sources[i].path))
        {
            translate(project, i, &sources[i], &project->declarations.errors[i]);
        }
    }
    DvmAbcLibraries *libraries = &project->libraries;
    Discovery discovery = {project, sources, resolve, user};
    ok = ok && dvm_abc_read_libraries(libraries, sources, count, output) &&
        dvm_abc_select_sources(&project->declarations, libraries, sources, &count,
            exact ? target_profile(target) : 0, resolve ? discover_source : NULL, &discovery, output);
    SwlAbcBlock order[DVM_AS3_MAX_UNITS];
    size_t used = 0;
    /* Libraries are lazy. Put the entry last for eager first-frame execution.
     * Библиотеки ленивые. Последним идёт скрипт запуска первого кадра. */
    for (size_t link = 0; ok && link < count; ++link)
    {
        const size_t i = (link + 1) % count;
        if (project->declarations.selected[i])
        {
            ok = compile_module(project, i, count, &sources[i], optimize, debug, output);
            if (ok)
            {
                order[used++] = project->blocks[i];
            }
        }
    }
    if (ok)
    {
        output->stage = DVM_COMPILE_BACKEND;
        const FirAbcSourceUnit *entry = project->declarations.units;
        const int display = entry->base == FIR_ABC_SPRITE || entry->base == FIR_ABC_MOVIECLIP;
        const FirAbcClassSource *document = &project->declarations.classes[0];
        if (display && document->constructor_parameters != document->constructor_defaults.count)
        {
            FirSourceDiagnostic point = {0};
            point.kind = FIR_DIAG_SEMANTIC;
            point.has_location = 1;
            point.line = 1;
            output->stage = DVM_COMPILE_SOURCE;
            snprintf(output->message, sizeof(output->message), "AS3 document constructor must accept zero arguments");
            dvm_abc_location(output, &point, NULL);
            ok = 0;
        }
        else
        {
            ok = link_movie(order, used, display ? entry->exported : NULL, scene, libraries,
                exact ? target : 0, encoding, output);
        }
    }
    if (ok && source_map)
    {
        output->stage = source_index(sources, project, count, paths_only, output);
        ok = output->stage == DVM_COMPILE_OK;
    }
    if (!ok)
    {
        dvm_compile_dispose(output);
        if (!output->message[0])
        {
            snprintf(output->message, sizeof(output->message), "AS3 project failed at stage %d", output->stage);
        }
    }
    for (size_t i = 0; i < DVM_AS3_MAX_UNITS; ++i)
    {
        if (project->fir[i])
        {
            fclose(project->fir[i]);
        }
        free((void *)project->blocks[i].data);
        fir_abc_class_dispose(&project->declarations.classes[i]);
    }
    dvm_abc_dispose_libraries(libraries);
    fir_temporary_factory(previous);
    free(project->module);
    free(project);
}


/* EN/RU: See compiler_engine.h. / См. compiler_engine.h. */
void dvm_compile_as3_project(const DvmAs3Input *sources, size_t count, int optimize,
    int debug, DvmCompileOutput *output)
{
    compile_project(sources, count, optimize, debug, debug, 0, 0, DVM_AS3_CWS, NULL, NULL, output);
}


/* EN/RU: See compiler_engine.h. / См. compiler_engine.h. */
void dvm_compile_as3_project_sources(const DvmAs3Input *sources, size_t count, int optimize,
    int debug, DvmAs3Resolve resolve, void *user, DvmCompileOutput *output)
{
    compile_project(sources, count, optimize, debug, debug, 0, 0, DVM_AS3_CWS, resolve, user, output);
}


/* EN/RU: See compiler_engine.h. / См. compiler_engine.h. */
void dvm_compile_as3_project_ex(const DvmAs3Input *sources, size_t count, int optimize,
    int debug, unsigned swf_version, DvmAs3Encoding encoding, DvmCompileOutput *output)
{
    compile_project(sources, count, optimize, debug, debug, 1, swf_version, encoding,
        NULL, NULL, output);
}


/* EN/RU: See compiler_engine.h. / См. compiler_engine.h. */
void dvm_compile_as3_project_sources_ex(const DvmAs3Input *sources, size_t count, int optimize,
    int debug, unsigned swf_version, DvmAs3Encoding encoding,
    DvmAs3Resolve resolve, void *user, DvmCompileOutput *output)
{
    compile_project(sources, count, optimize, debug, debug, 1, swf_version, encoding,
        resolve, user, output);
}


/* EN/RU: See engine_internal.h. / См. engine_internal.h. */
void dvm_compile_as3_single(const unsigned char *source, size_t size, int optimize,
    int debug, DvmCompileOutput *output)
{
    const DvmAs3Input unit = {FVM_ABC_IDE_SOURCE, source, size};
    compile_project(&unit, 1, optimize, debug, 0, 0, 0, DVM_AS3_CWS, NULL, NULL, output);
}
