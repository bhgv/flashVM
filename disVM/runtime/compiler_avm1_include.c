/* Copyright (c) 2026 bhgv
 * EN: Expand AVM1 textual includes inside a frozen compiler namespace.
 * RU: Разворачивать текстовые include AVM1 в сохранённом namespace компилятора.
 */
#include "compiler_limbo.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define INCLUDE_DEPTH 32U /* Maximum active include chain. */
#define INCLUDE_FILES 128U /* Maximum number of admitted include occurrences. */
#define INCLUDE_BYTES DVM_COMPILER_MAX_SOURCE /* Expanded parser input budget. */

typedef struct Origin
{
    size_t start; /* Expanded byte offset. */
    size_t count; /* Number of bytes from this source line. */
    size_t offset; /* Original byte offset. */
    int line; /* Original one-based line. */
    const char *path; /* Borrowed path owned by Expansion. */
} Origin;

typedef struct Expansion
{
    DVM_Namespace *group; /* Borrowed frozen namespace. */
    const DvmCompilerSources *overrides; /* Borrowed editor snapshots. */
    unsigned char *data; /* Owned expanded bytes. */
    size_t size; /* Number of admitted bytes. */
    char *paths[INCLUDE_FILES]; /* Owned paths, retained for diagnostics. */
    size_t used; /* Number of admitted occurrences. */
    const char *active[INCLUDE_DEPTH]; /* Borrowed active include paths. */
    Origin *origins; /* Owned per-line ranges. */
    size_t lines; /* Number of ranges. */
    DvmCompileOutput *out; /* Borrowed result. */
} Expansion;


/* EN: Set the first located expansion error. path is the original source.
 * RU: Записать первую ошибку раскрытия с координатами исходного файла. */
static int fail(Expansion *state, const char *path, size_t offset, int line, const char *message)
{
    DvmCompileOutput *out = state->out;
    out->stage = DVM_COMPILE_SOURCE;
    out->kind = 1;
    out->line = line;
    out->offset = (long)offset;
    out->length = 1;
    snprintf(out->file, sizeof(out->file), "%s", path);
    snprintf(out->note, sizeof(out->note), "%s", message);
    snprintf(out->message, sizeof(out->message), "%s:%d: %s", path, line, message);
    return 0;
}


/* EN: Copy one counted source line and remember its original location.
 * RU: Скопировать строку исходника и запомнить её исходную позицию. */
static int append(Expansion *state, const char *path, const unsigned char *data,
    size_t size, size_t offset, int line)
{
    if (size > INCLUDE_BYTES - state->size || state->lines >= INCLUDE_BYTES)
    {
        return fail(state, path, offset, line, "expanded AVM1 source exceeds 64 KiB");
    }
    Origin *origin = &state->origins[state->lines++];
    origin->start = state->size;
    origin->count = size;
    origin->offset = offset;
    origin->line = line;
    origin->path = path;
    memcpy(state->data + state->size, data, size);
    state->size += size;
    return 1;
}


/* EN: Recognize an isolated #include line; return 0 for ordinary code, -1
 * for a bad directive, 1 for a copied relative filename. The line is counted.
 * RU: Распознать отдельную строку #include: 0 код, -1 ошибка, 1 имя файла. */
static int directive(const unsigned char *line, size_t size, char *name)
{
    size_t at = 0;
    while (at < size && (line[at] == ' ' || line[at] == '\t'))
    {
        ++at;
    }
    if (size - at < 8 || memcmp(line + at, "#include", 8))
    {
        return 0;
    }
    at += 8;
    if (at == size || (line[at] != ' ' && line[at] != '\t'))
    {
        return -1;
    }
    while (at < size && (line[at] == ' ' || line[at] == '\t'))
    {
        ++at;
    }
    if (at == size || (line[at] != '"' && line[at] != '\''))
    {
        return -1;
    }
    unsigned char quote = line[at++];
    size_t start = at;
    while (at < size && line[at] != quote && line[at] >= 32 && line[at] != '\\')
    {
        ++at;
    }
    if (at == size || line[at] != quote || at == start || line[start] == '/' ||
        at - start >= DVM_NS_PATH_LIMIT || memchr(line + start, ':', at - start))
    {
        return -1;
    }
    memcpy(name, line + start, at - start);
    name[at - start] = 0;
    ++at;
    if (at < size && line[at] == ';')
    {
        ++at;
    }
    while (at < size && (line[at] == ' ' || line[at] == '\t' || line[at] == '\r' || line[at] == '\n'))
    {
        ++at;
    }
    return at == size || (size - at >= 2 && line[at] == '/' && line[at+1] == '/') ? 1 : -1;
}


/* EN: Track block comments without mistaking quoted comment delimiters for comments.
 * RU: Отслеживать блочные комментарии, не принимая текст строк за комментарий. */
static int comment_state(const unsigned char *text, size_t size, int block)
{
    unsigned char quote = 0;
    for (size_t i = 0; i < size; ++i)
    {
        unsigned char c = text[i];
        unsigned char next = i + 1 < size ? text[i+1] : 0;
        if (block)
        {
            if (c == '*' && next == '/')
            {
                block = 0;
                ++i;
            }
        }
        else if (quote)
        {
            if (c == '\\' && i + 1 < size)
            {
                ++i;
            }
            else if (c == quote)
            {
                quote = 0;
            }
        }
        else if (c == '"' || c == '\'')
        {
            quote = c;
        }
        else if (c == '/' && next == '/')
        {
            break;
        }
        else if (c == '/' && next == '*')
        {
            block = 1;
            ++i;
        }
    }
    return block;
}


/* EN: Resolve a relative filename in the frozen logical namespace.
 * RU: Разрешить относительное имя в сохранённом логическом namespace. */
static int resolve(Expansion *state, const char *path, const char *name, DVM_NamespacePlan *plan)
{
    char joined[DVM_NS_PATH_LIMIT];
    const char *slash = strrchr(path, '/');
    if (!slash)
    {
        return 0;
    }
    size_t prefix = (size_t)(slash - path) + 1;
    if (strlen(name) >= sizeof(joined) - prefix)
    {
        return 0;
    }
    memcpy(joined, path, prefix);
    strcpy(joined + prefix, name);
    return dvm_namespace_plan(state->group, joined, plan) && plan->path[0] == '/' && plan->path[1];
}


/* EN: Prefer exact unsaved editor bytes; otherwise return an owned VFS copy.
 * RU: Предпочесть несохранённый буфер; иначе вернуть собственную копию VFS. */
static int read_source(Expansion *state, const char *path, const unsigned char **bytes,
    size_t *size, unsigned char **owned)
{
    for (size_t i = 0; state->overrides && i < state->overrides->count; ++i)
    {
        const DvmCompilerSource *file = &state->overrides->files[i];
        if (!strcmp(file->path, path))
        {
            *bytes = file->data;
            *size = file->size;
            return 1;
        }
    }
    int status = dvm_compiler_source_read(state->group, path, 0, INCLUDE_BYTES, owned, size);
    *bytes = *owned;
    return status;
}


/* EN: Expand a borrowed UTF-8 snapshot depth-first; active paths detect cycles.
 * RU: Раскрыть заимствованный снимок UTF-8 в глубину; пути выявляют циклы. */
static int expand(Expansion *state, const char *path, const unsigned char *data, size_t size, size_t depth)
{
    if (depth >= INCLUDE_DEPTH || state->used >= INCLUDE_FILES || size > INCLUDE_BYTES)
    {
        return fail(state, path, 0, 1, "AVM1 include depth, count or size limit exceeded");
    }
    for (size_t i = 0; i < depth; ++i)
    {
        if (!strcmp(state->active[i], path))
        {
            return fail(state, path, 0, 1, "cyclic AVM1 include");
        }
    }
    char *saved = strdup(path);
    if (!saved)
    {
        return fail(state, path, 0, 1, "cannot retain AVM1 include path");
    }
    state->paths[state->used++] = saved;
    state->active[depth] = saved;
    int block = 0;
    int line = 1;
    for (size_t at = 0; at < size; ++line)
    {
        size_t end = at;
        while (end < size && data[end] != '\n' && data[end] != '\r')
        {
            ++end;
        }
        if (end < size && data[end++] == '\r' && end < size && data[end] == '\n')
        {
            ++end;
        }
        char name[DVM_NS_PATH_LIMIT];
        int include = block ? 0 : directive(data + at, end - at, name);
        if (include < 0)
        {
            return fail(state, saved, at, line, "invalid AVM1 #include directive");
        }
        if (include)
        {
            DVM_NamespacePlan plan;
            if (!resolve(state, saved, name, &plan))
            {
                return fail(state, saved, at, line, "invalid AVM1 include path");
            }
            const unsigned char *bytes = NULL;
            unsigned char *owned = NULL;
            size_t length = 0;
            if (read_source(state, plan.path, &bytes, &length, &owned) != 1)
            {
                free(owned);
                return fail(state, saved, at, line, "cannot read AVM1 include");
            }
            int ok = expand(state, plan.path, bytes, length, depth + 1);
            free(owned);
            if (!ok)
            {
                return 0;
            }
            /* A textual inclusion cannot merge the last token with the next line. */
            if (state->size && state->data[state->size-1] != '\n' && state->data[state->size-1] != '\r' &&
                !append(state, saved, (const unsigned char *)"\n", 1, at, line))
            {
                return 0;
            }
        }
        else
        {
            block = comment_state(data + at, end - at, block);
            if (!append(state, saved, data + at, end - at, at, line))
            {
                return 0;
            }
        }
        at = end;
    }
    return 1;
}


/* EN: Restore located parser diagnostics to the original source byte/line.
 * RU: Восстановить исходные байт и строку диагностики парсера. */
static void remap(Expansion *state, const char *entry)
{
    DvmCompileOutput *out = state->out;
    if (out->stage != DVM_COMPILE_SOURCE || out->offset < 0)
    {
        return;
    }
    size_t offset = (size_t)out->offset;
    for (size_t i = 0; i < state->lines; ++i)
    {
        Origin *origin = &state->origins[i];
        if (offset >= origin->start && offset - origin->start < origin->count)
        {
            out->offset = (long)(origin->offset + offset - origin->start);
            out->line = origin->line;
            if (strcmp(entry, origin->path))
            {
                snprintf(out->file, sizeof(out->file), "%s", origin->path);
            }
            return;
        }
    }
}


/* EN/RU: See compiler_limbo.h. / См. compiler_limbo.h. */
void dvm_compile_avm1(DVM_Namespace *group, const char *path, const unsigned char *source,
    size_t size, int language, int target, int optimize, const DvmCompilerSources *overrides,
    DvmCompileOutput *output)
{
    Expansion state = {0};
    state.group = group;
    state.overrides = overrides;
    state.out = output;
    state.data = malloc(INCLUDE_BYTES);
    state.origins = calloc(INCLUDE_BYTES, sizeof(*state.origins));
    if (!state.data || !state.origins)
    {
        output->stage = DVM_COMPILE_RESOURCE;
        strcpy(output->message, "cannot allocate AVM1 include expansion");
    }
    else if (expand(&state, path, source, size, 0))
    {
        if (target == DVM_COMPILER_TARGET_DEBUG_SWF)
        {
            dvm_compile_debug_swf(language, state.data, state.size, output);
        }
        else
        {
            dvm_compile(language, target, optimize, state.data, state.size, output);
        }
        remap(&state, path);
    }
    if (!strcmp(output->file, path))
    {
        output->file[0] = 0;
    }
    for (size_t i = 0; i < state.used; ++i)
    {
        free(state.paths[i]);
    }
    free(state.origins);
    free(state.data);
}
