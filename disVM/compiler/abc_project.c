/* Copyright (c) 2026 bhgv
 * EN: Compile and link borrowed AS3 source buffers inside the native Dis compiler.
 * RU: Компилировать и связывать заимствованные исходники AS3 в компиляторе Dis.
 */
#include "engine_internal.h"
#include "abc_libraries.h"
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
    FirAbcSourceUnit units[DVM_AS3_MAX_UNITS];      /* Copied imports and exports. */
    FirAbcClassSource document;                    /* Owned constructor, slots and method streams. */
    DvmAbcLibraries libraries;                    /* Owned SWC blocks and link declarations. */
    SwlAbcBlock blocks[DVM_AS3_MAX_UNITS];          /* Owned object bytes in link order. */
    DvmCompileOutput errors[DVM_AS3_MAX_UNITS];    /* Deferred errors in candidate buffers. */
    unsigned char selected[DVM_AS3_MAX_UNITS];    /* Entry and reachable source dependencies. */
    FirModule *module;                            /* One reused verified FIR table. */
} Project;


/* EN: Copy module-relative diagnostic coordinates to the compiler result.
 * An empty result file identifies the source of the launched editor.
 * RU: Скопировать координаты ошибки в результат компилятора. Пустое имя файла
 * означает исходник редактора, из которого запущена сборка. */
static void locate(DvmCompileOutput *output, const FirSourceDiagnostic *point, const char *path)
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
        FirAbcSourceUnit *unit = &project->units[index];
        passed = fir_source_abc_class(input, fir, unit, index ? NULL : &project->document,
            output->message, sizeof(output->message), &point);
        const int function = unit->exported[0] && !unit->base;
        if (passed && (function != (index != 0)))
        {
            const char *message = index ? "AS3 library needs a public package function" :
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
            locate(output, &point, index ? source->path : NULL);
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


/* EN: Admit the dependency closure, keeping unrelated editor errors out of this build.
 * RU: Принять замыкание зависимостей без ошибок посторонних редакторов. */
static int select_sources(Project *project, const DvmAs3Input *sources, size_t count, DvmCompileOutput *output)
{
    size_t pending[DVM_AS3_MAX_UNITS] = {0};
    size_t length = 1;
    project->selected[0] = 1;
    for (size_t visit = 0; visit < length; ++visit)
    {
        const size_t consumer = pending[visit];
        const FirAbcSourceUnit *unit = &project->units[consumer];
        for (size_t i = 0; i < unit->count; ++i)
        {
            const FirAbcImport *item = &unit->imports[i];
            if (fir_abc_display_base(item->name))
            {
                continue;
            }
            size_t found = 0;
            for (size_t source = 1; source < count; ++source)
            {
                if (strcmp(item->name, project->units[source].exported))
                {
                    continue;
                }
                if (found)
                {
                    FirSourceDiagnostic point = {0};
                    point.kind = FIR_DIAG_SEMANTIC;
                    point.has_location = 1;
                    point.line = item->line;
                    point.byte_offset = item->offset;
                    point.byte_length = item->length;
                    output->stage = DVM_COMPILE_SOURCE;
                    snprintf(output->message, sizeof(output->message), "duplicate AS3 package function: %s", item->name);
                    locate(output, &point, consumer ? sources[consumer].path : NULL);
                    return 0;
                }
                found = source;
            }
            if (found && !project->selected[found])
            {
                if (project->errors[found].stage != DVM_COMPILE_OK)
                {
                    *output = project->errors[found];
                    return 0;
                }
                project->selected[found] = 1;
                pending[length++] = found;
            }
        }
    }
    return 1;
}


/* EN: Verify one staged CFG, resolve calls and produce a counted owned object.
 * RU: Проверить временный CFG, разрешить вызовы и выдать собственный объект. */
static int compile_module(Project *project, size_t index, size_t count, const DvmAs3Input *source,
    int optimize, int debug, DvmCompileOutput *output)
{
    const FirAbcSourceUnit *unit = &project->units[index];
    FILE *fir = unit->base && project->document.constructor ? project->document.constructor : project->fir[index];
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
    const FirAbcSourceUnit *providers = project->libraries.providers ? project->libraries.providers : project->units;
    if (!dvm_abc_library_providers(&project->libraries, project->units, count, index,
            &declarations, &point, message, capacity) ||
        (!unit->base && !fir_abc_check_links(module, unit, providers, declarations, &point, message, capacity)))
    {
        output->stage = DVM_COMPILE_SOURCE;
        locate(output, &point, index ? source->path : NULL);
        return 0;
    }
    if (!unit->base && optimize && !fir_optimise(module, message, capacity))
    {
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
    const int emitted = unit->base ?
        fir_abc_document(object, module, unit, &project->document, providers, declarations, optimize,
            location, &point, message, capacity) :
        fir_abc_module(object, module, unit, location, message, capacity);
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
        locate(output, &point, index ? source->path : NULL);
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


/* EN: Write borrowed bytes in the editor's existing hexadecimal source spelling.
 * RU: Записать заимствованные байты в штатной шестнадцатеричной записи редактора. */
static void hex(FILE *file, const unsigned char *data, size_t size)
{
    static const char digits[] = "0123456789abcdef"; /* Hex digits. / Цифры hex. */
    for (size_t i = 0; i < size; ++i)
    {
        fputc(digits[data[i] >> 4], file);
        fputc(digits[data[i] & 15], file);
    }
}


/* EN: Freeze each source in order, preserving the exact editor snapshot after launch.
 * RU: Заморозить исходники по порядку, сохранив точные снимки редактора после запуска. */
static DvmCompileStage source_index(const DvmAs3Input *sources, const Project *project,
    size_t count, DvmCompileOutput *output)
{
    FILE *stream = fir_temporary();
    if (!stream)
    {
        return DVM_COMPILE_RESOURCE;
    }
    fputs(FVM_ABC_SOURCE_INDEX, stream);
    for (size_t i = 0; i < count; ++i)
    {
        if (!project->selected[i])
        {
            continue;
        }
        const DvmAs3Input *source = &sources[i];
        hex(stream, (const unsigned char *)source->path, strlen(source->path));
        fputc(' ', stream);
        hex(stream, source->data, source->size);
        fputc('\n', stream);
    }
    const DvmCompileStage result = dvm_compiler_capture(stream, &output->debug, &output->debug_size);
    fclose(stream);
    return result;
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
        (debug != 0 && debug != 1))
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
    return 1;
}


/* EN: Publish the prepared ABC with the optional borrowed timeline.
 * RU: Опубликовать готовый ABC с необязательным заимствованным таймлайном. */
static int link_movie(const SwlAbcBlock *blocks, size_t count, const char *document_class,
    const DvmAs3Input *scene, DvmCompileOutput *output)
{
    if (!scene)
    {
        const SwlOptions options = {640, 480, 12, 0};
        return swl_link_abc_movie(&options, blocks, count, document_class, 1, publish, output,
            output->message, sizeof(output->message));
    }
    const int ok = swl_link_abc_scene(scene->data, scene->size, blocks, count, document_class, 1,
        publish, output, output->message, sizeof(output->message));
    if (!ok && output->stage == DVM_COMPILE_BACKEND)
    {
        FirSourceDiagnostic point = {0};
        point.kind = FIR_DIAG_SEMANTIC;
        point.has_location = 1;
        point.line = 1;
        output->stage = DVM_COMPILE_SOURCE;
        locate(output, &point, scene->path);
    }
    return ok;
}


/* EN: Link borrowed project sources, optionally copying the selected sources
 * into a separate index for the caller's editor. The result owns all bytes.
 * RU: Связать заимствованные исходники и при необходимости скопировать
 * выбранные файлы в индекс редактора. Результат владеет всеми массивами. */
static void compile_project(const DvmAs3Input *sources, size_t count, int optimize,
    int debug, int source_map, DvmCompileOutput *output)
{
    if (!output)
    {
        return;
    }
    memset(output, 0, sizeof(*output));
    output->stage = DVM_COMPILE_INVALID;
    output->offset = -1;
    const DvmAs3Input *scene = NULL;
    if (!admit(sources, count, optimize, debug, &scene, output))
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
    FirTemporaryFactory previous = fir_temporary_factory(dvm_build_memory_stream);
    int ok = project->module && translate(project, 0, &sources[0], output);
    for (size_t i = 1; ok && i < count; ++i)
    {
        project->errors[i].offset = -1;
        if (scene != &sources[i] && !dvm_abc_is_swc(sources[i].path))
        {
            translate(project, i, &sources[i], &project->errors[i]);
        }
    }
    DvmAbcLibraries *libraries = &project->libraries;
    ok = ok && select_sources(project, sources, count, output) &&
        dvm_abc_read_libraries(libraries, sources, count, output);
    SwlAbcBlock *order = ok ? malloc((count + libraries->blocks) * sizeof(*order)) : NULL;
    if (ok && !order)
    {
        output->stage = DVM_COMPILE_RESOURCE;
        ok = 0;
    }
    size_t used = 0;
    for (size_t i = 0; ok && i < libraries->count; ++i)
    {
        const SwlSwc *library = &libraries->items[i];
        memcpy(order + used, library->blocks, library->block_count * sizeof(*order));
        used += library->block_count;
    }
    /* Libraries are lazy. Put the entry last for eager first-frame execution.
     * Библиотеки ленивые. Последним идёт скрипт запуска первого кадра. */
    for (size_t link = 0; ok && link < count; ++link)
    {
        const size_t i = (link + 1) % count;
        if (project->selected[i])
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
        const FirAbcSourceUnit *entry = project->units;
        ok = link_movie(order, used, entry->base ? entry->exported : NULL, scene, output);
    }
    if (ok && source_map)
    {
        output->stage = source_index(sources, project, count, output);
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
    for (size_t i = 0; i < count; ++i)
    {
        if (project->fir[i])
        {
            fclose(project->fir[i]);
        }
        free((void *)project->blocks[i].data);
    }
    fir_abc_class_dispose(&project->document);
    dvm_abc_dispose_libraries(libraries);
    fir_temporary_factory(previous);
    free(order);
    free(project->module);
    free(project);
}


/* EN/RU: See compiler_engine.h. / См. compiler_engine.h. */
void dvm_compile_as3_project(const DvmAs3Input *sources, size_t count, int optimize,
    int debug, DvmCompileOutput *output)
{
    compile_project(sources, count, optimize, debug, debug, output);
}


/* EN/RU: See engine_internal.h. / См. engine_internal.h. */
void dvm_compile_as3_single(const unsigned char *source, size_t size, int optimize,
    int debug, DvmCompileOutput *output)
{
    const DvmAs3Input unit = {FVM_ABC_IDE_SOURCE, source, size};
    compile_project(&unit, 1, optimize, debug, 0, output);
}
