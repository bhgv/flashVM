/* Copyright (c) 2026 bhgv
 * EN: Copy counted editor source overrides while the compiler frame is rooted.
 * RU: Скопировать буферы редактора, пока кадр вызова компилятора удерживается.
 */

#define EDITOR_SOURCE_COUNT 8U /* Independent editor slots that a build may consult. */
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
    if (!name || name[0] != '/' || strpbrk(name, "\r\n") || !dvm_namespace_plan(group, name, &plan) ||
        !plan.path[1] || length > LIMBO_WORKSPACE_FILE || length > EDITOR_SOURCE_BYTES - *combined)
    {
        return 0;
    }
    for (size_t previous = 0; previous < out->count; ++previous)
    {
        if (!strcmp(out->files[previous].path, plan.path))
        {
            return 0;
        }
    }
    DvmCompilerSource *file = &out->files[out->count++];
    file->path = strdup(plan.path);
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
