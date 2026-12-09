/* Copyright (c) 2026 bhgv
 * EN: Validate one immutable input snapshot and retain its Coco/R token positions.
 * RU: Проверка неизменяемой копии входа и хранение позиций токенов Coco/R. */
#include "limbo.h"
#include "cocor_input.h"
#include "interface_source.h"
#include "script_source.h"
#include "workspace_source.h"


enum { SOURCE_LIMIT = 2 * 1024 * 1024 }; /* The shared Coco/R byte limit. */


typedef struct Input Input;
struct Input
{
    Biobuf *file;         /* Owned seekable copy of the exact accepted bytes. */
    LimboTokenSpan *span; /* Owned range array, in source order. */
    size_t used;         /* Token count. */
    size_t capacity;     /* Allocated token capacity. */
    size_t next;         /* Next range requested by the semantic parser. */
    size_t size;         /* Source length, including trailing comments. */
    int failed;          /* Allocation or scanner range error. */
    Input *previous;     /* Including source, or nil for the primary input. */
};

static Input *current; /* Compiler input stack. Each CLI invocation parses serially. */


/* EN: Append a bounded token range to the active file's owned array.
 * RU: Записать ограниченный диапазон токена в массив данного входа. */
static void capture(void *context, LimboTokenSpan span)
{
    Input *input = context;
    if (input->failed)
    {
        return;
    }
    if (!span.length || span.offset > input->size || span.length > input->size - span.offset)
    {
        input->failed = 1;
        return;
    }
    if (input->used == input->capacity)
    {
        size_t capacity = input->capacity ? 2 * input->capacity : 256;
        LimboTokenSpan *grown = realloc(input->span, capacity * sizeof(*grown));
        if (!grown)
        {
            input->failed = 1;
            return;
        }
        input->span = grown;
        input->capacity = capacity;
    }
    input->span[input->used++] = span;
}


/* EN: Check the borrowed source. For a module-free workspace .b or a .bs command,
 * replace bytes with an owned implicit module. Preserve authored diagnostics and recheck
 * the actual bytes consumed by the backend. synthetic reports whether a wrapper was made.
 * RU: Проверить исходник. Для .b без модуля или команды .bs заменить bytes собственным
 * неявным модулем и проверить байты для транслятора. synthetic сообщает о создании обёртки. */
static int check_source(Input *input, StyxRpcDisBytes *bytes, const char *path, LimboScriptEntry mode,
                        int *synthetic, LimboDiagnostic *diagnostic)
{
    static const char implement[] = "implement"; /* First significant token of an explicit module. */
    if (mode != LimboScriptCommand)
    {
        int ok = limbo_check_tokens(bytes->data, bytes->size, capture, input, diagnostic);
        int module = input->used && input->span[0].length == sizeof(implement) - 1 &&
            !memcmp(bytes->data + input->span[0].offset, implement, sizeof(implement) - 1);
        if (mode != LimboScriptProgram || module || diagnostic->code < 0 || input->failed)
        {
            return ok;
        }
    }
    char *wrapped = NULL;
    size_t size = 0;
    if (!limbo_script_wrap(path, mode, bytes->data, bytes->size, &wrapped, &size, diagnostic))
    {
        return 0;
    }
    free((void *)bytes->data);
    bytes->data = (const unsigned char *)wrapped;
    bytes->size = input->size = size;
    input->used = 0;
    *synthetic = 1;
    return limbo_check_tokens(bytes->data, bytes->size, capture, input, diagnostic);
}


/* EN: Parse the actual bytes that will be consumed and stack a fresh token cursor.
 * RU: Разобрать именно те байты, которые будут прочитаны, и поместить курсор в стек. */
Biobuf *limbo_cocor_input(Biobuf *original, const char *path)
{
    StyxRpcDisBytes bytes;
    LimboDiagnostic diagnostic;
    Input *input;
    long count;
    if (!original)
    {
        return NULL;
    }
    LimboScriptEntry mode = current ? LimboScriptNone : limbo_script_root(path, limbo_workspace_enabled());
    input = calloc(1, sizeof(*input));
    bytes.data = malloc(SOURCE_LIMIT + 1);
    count = bytes.data ? Bread(original, (void *)bytes.data, SOURCE_LIMIT + 1) : -1;
    Bterm(original);
    if (!input || count < 0 || count > SOURCE_LIMIT)
    {
        werrstr("could not capture %s within the 2 MiB source limit", path);
    }
    else
    {
        bytes.size = input->size = (size_t)count;
        int synthetic = 0;
        if (!check_source(input, &bytes, path, mode, &synthetic, &diagnostic))
        {
            if (!synthetic)
            {
                limbo_workspace_error(path, diagnostic.line, diagnostic.offset, diagnostic.message);
                werrstr("Coco/R %d:%d: %s", diagnostic.line, diagnostic.column, diagnostic.message);
            }
            else
            {
                werrstr("could not validate the implicit Limbo script module: %s", diagnostic.message);
            }
        }
        else if (input->failed)
        {
            werrstr("could not retain Coco/R token spans for %s", path);
        }
        else
        {
            input->file = limbo_interface_snapshot(bytes);
            if (!input->file)
            {
                werrstr("could not open a checked copy of %s", path);
            }
        }
    }
    free((void *)bytes.data);
    if (input && input->file)
    {
        input->previous = current;
        current = input;
        return input->file;
    }
    if (input)
    {
        free(input->span);
        free(input);
    }
    return NULL;
}


/* EN: Return the next span or a zero-length EOF marker at the physical source end.
 * RU: Вернуть очередной диапазон или отметку конца файла нулевой длины. */
int limbo_cocor_next(Biobuf *input, LimboTokenSpan *span)
{
    if (!current || current->file != input)
    {
        fatal("Coco/R input stack out of order");
    }
    if (current->next == current->used)
    {
        *span = (LimboTokenSpan){current->size, 0, LIMBO_TOKEN_SYMBOL};
        return 0;
    }
    *span = current->span[current->next++];
    return 1;
}


/* EN: Retire the matching source frame and give ownership back to its includer.
 * RU: Закрыть текущий исходник и передать чтение включающему файлу. */
int limbo_cocor_close(Biobuf *input)
{
    Input *closed = current;
    if (!closed || closed->file != input)
    {
        fatal("Coco/R input close out of order");
    }
    current = closed->previous;
    free(closed->span);
    free(closed);
    return Bterm(input);
}


/* EN/RU: See cocor_input.h. / См. cocor_input.h. */
void limbo_cocor_finish(void)
{
    while (current)
    {
        limbo_cocor_close(current->file);
    }
}
