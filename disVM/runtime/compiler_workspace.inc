/* Copyright (c) 2026 bhgv
 * EN: Copy counted editor source overrides while the compiler frame is rooted.
 * RU: Скопировать буферы редактора, пока кадр вызова компилятора удерживается.
 */

#define EDITOR_SOURCE_COUNT (DVM_AS3_MAX_UNITS - 1U) /* Independent editor source slots. */
#define EDITOR_SOURCE_BYTES (8U * 1024U * 1024U) /* Combined native buffer budget. */


/* [GC:] EN: Exact shape of one element of array of (string, array of byte).
 * RU: Точная форма элемента array of (string, array of byte). */
typedef struct EditorSource
{
    String *path; /* Borrowed rooted source label. */
    Array *text;  /* Borrowed rooted UTF-8 bytes. */
} EditorSource;


/* EN: Free the native copies whether compilation ran or preparation failed.
 * RU: Освободить нативные копии после сборки или отказа подготовки. */
static void dispose_overrides(DvmCompilerSources *overrides)
{
    for (size_t i = 0; i < overrides->count; ++i)
    {
        free(overrides->files[i].path);
        free(overrides->files[i].data);
    }
    free(overrides->files);
}


/* [GC:] EN: Copy a named byte buffer while both captured objects have independent roots.
 * RU: Скопировать именованный буфер, пока оба захваченных объекта удерживаются отдельно. */
static int copy_editor_buffer(const EditorSource *edit, DVM_Namespace *group, DvmCompilerSources *out, size_t *combined)
{
    String *label = edit->path;
    Array *text = edit->text;
    if (text != H && (!text->t || text->t == H || text->t->size != 1 || text->t->np || text->len < 0))
    {
        return 0;
    }
    const char *name = dvm_runtime_file_path(label);
    DVM_NamespacePlan plan;
    size_t length = text == H ? 0 : text->len;
    const char *extension = name ? strrchr(name, '.') : NULL;
    size_t limit = group ? LIMBO_WORKSPACE_FILE : DVM_COMPILER_MAX_SOURCE;
    if (!group && extension)
    {
        if (!strcmp(extension, ".swlp"))
        {
            limit = DVM_SCENE_PLAN_LIMIT;
        }
        else if (!strcmp(extension, ".swc"))
        {
            limit = DVM_AS3_SWC_LIMIT;
        }
    }
    if (!name || name[0] != '/' || !name[1] || strlen(name) >= DVM_NS_PATH_LIMIT ||
        strpbrk(name, "\r\n") || length > limit || length > EDITOR_SOURCE_BYTES - *combined)
    {
        return 0;
    }
    if (group)
    {
        if (!dvm_namespace_plan(group, name, &plan) || !plan.path[1])
        {
            return 0;
        }
        name = plan.path;
    }
    for (size_t previous = 0; previous < out->count; ++previous)
    {
        if (!strcmp(out->files[previous].path, name))
        {
            return 0;
        }
    }
    DvmCompilerSource *file = &out->files[out->count++];
    file->path = strdup(name);
    file->data = malloc(length ? length : 1);
    file->size = length;
    if (!file->path || !file->data || (length && dvm_runtime_bytes_snapshot(text->data, file->data, length)))
    {
        return 0;
    }
    *combined += length;
    return 1;
}


/* [GC:] EN: Validate and copy each live Dis tuple before leaving managed admission.
 * Return false on invalid/duplicate names, malformed values or exhaustion.
 * RU: Сверить и скопировать кортежи Dis до выхода из управляемой области.
 * Вернуть false при неверных или повторных именах, значениях либо нехватке памяти. */
static int copy_overrides(Array *input, DVM_Namespace *group, DvmCompilerSources *out)
{
    if (input == H)
    {
        return 1;
    }
    if (D2H(input)->t != &Tarray || !input->t || input->t == H ||
        input->t->size != sizeof(EditorSource) || input->t->np != 1 || input->t->map[0] != 0xc0 ||
        input->len < 0 || (UWORD)input->len > EDITOR_SOURCE_COUNT)
    {
        return 0;
    }
    if (!input->len)
    {
        return 1;
    }
    out->files = calloc(input->len, sizeof(*out->files));
    if (!out->files)
    {
        return 0;
    }
    size_t combined = 0;
    for (WORD i = 0; i < input->len; ++i)
    {
        const uchar *element = input->data + i * sizeof(EditorSource);
        DVM_HeapHold path = {0};
        DVM_HeapHold text = {0};
        if (dvm_runtime_heap_hold(element + offsetof(EditorSource, path), &Tstring, 0, &path))
        {
            return 0;
        }
        int copied = 0;
        if (!dvm_runtime_heap_hold(element + offsetof(EditorSource, text), &Tarray, 1, &text))
        {
            EditorSource edit = {path.value, text.value};
            copied = copy_editor_buffer(&edit, group, out, &combined);
            dvm_runtime_heap_finish(&text, 1);
        }
        dvm_runtime_heap_finish(&path, 1);
        if (!copied)
        {
            return 0;
        }
    }
    return 1;
}


/* EN: Borrow the copied entry and optional editor buffers during serial compilation.
 * RU: Заимствовать скопированную точку входа и буферы редактора на время сборки. */
static void compile_as3(const F_Fircompiler_compile *call, DVM_Namespace *group, const char *path,
    const unsigned char *source, size_t size, const DvmCompilerSources *overrides, const As3Target *target, DvmCompileOutput *output)
{
    DvmAs3Input units[DVM_AS3_MAX_UNITS];
    const DvmAs3Input entry = {path, source, size};
    units[0] = entry;
    for (size_t i = 0; i < overrides->count; ++i)
    {
        const DvmCompilerSource *file = &overrides->files[i];
        const DvmAs3Input input = {file->path, file->data, file->size};
        units[i + 1] = input;
    }
    int debug = call->target == DVM_COMPILER_TARGET_DEBUG_SWF;
    if (call->target == DVM_COMPILER_TARGET_DEBUG_SCENE)
    {
        debug = DVM_AS3_DEBUG_SCENE;
    }
    else if (call->target == DVM_COMPILER_TARGET_PROJECT_SOURCES)
    {
        debug = DVM_AS3_LIST_SOURCES;
    }
    compile_as3_sources(group, units, overrides->count + 1, call->optimize, debug, target, output);
}


/* EN: Parse a rooted numeric source label for the DebugActions target.
 * RU: Разобрать числовую метку исходника для цели DebugActions. */
static unsigned debug_unit(String *path)
{
    const char *at = path == H ? NULL : dvm_runtime_file_path(path);
    unsigned unit = 0;
    if (!at)
    {
        return 0;
    }
    while (*at >= '0' && *at <= '9' && unit <= FVM_AVM1_SOURCE_UNIT_MAX)
    {
        unit = 10 * unit + (unsigned)(*at++ - '0');
    }
    return *at || unit > FVM_AVM1_SOURCE_UNIT_MAX ? 0 : unit;
}
