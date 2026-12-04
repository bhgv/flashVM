/* Copyright (c) 2026 bhgv
 * EN: Accumulate inclusive function durations with bounded native storage.
 * RU: Накапливать длительности функций с вложенными вызовами в ограниченной памяти.
 */
#define _POSIX_C_SOURCE 200112L /* C89 compilation with the platform's snprintf declaration. */
#include "../core/function_profile_store.h"
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FVM_FUNCTION_PROFILE_COUNTER_MAX ((uint64_t)-1) /* C89 spelling of the saturation bound. */


/* EN: Copy a zero-terminated site label into native storage.
 * RU: Скопировать строку позиции в нативную память. */
static char *copy_label(const char *label)
{
    size_t size = strlen(label) + 1;
    char *copy = (char *)malloc(size);
    if (copy)
    {
        memcpy(copy, label, size);
    }
    return copy;
}


/* EN/RU: See function_profile_store.h. / См. function_profile_store.h. */
unsigned fvm_function_profile_site(FVM_FunctionProfile *profile, const char *module,
    const char *function, uint64_t site)
{
    FVM_FunctionProfileRow *row;
    unsigned i;
    for (i = 0; i < profile->count; ++i)
    {
        row = &profile->rows[i];
        if (row->site == site && !strcmp(row->module, module) && !strcmp(row->function, function))
        {
            return i;
        }
    }
    if (i < FVM_FUNCTION_PROFILE_CAPACITY)
    {
        row = &profile->rows[i];
        row->module = copy_label(module);
        row->function = copy_label(function);
        if (row->module && row->function)
        {
            row->site = site;
            ++profile->count;
            return i;
        }
        free(row->module);
        free(row->function);
    }
    if (profile->dropped < FVM_FUNCTION_PROFILE_COUNTER_MAX)
    {
        ++profile->dropped;
    }
    return FVM_FUNCTION_PROFILE_NONE;
}


/* EN/RU: See function_profile_store.h. / См. function_profile_store.h. */
void fvm_function_profile_add(FVM_FunctionProfile *profile, unsigned slot, uint64_t elapsed)
{
    FVM_FunctionProfileRow *row = &profile->rows[slot];
    if (row->calls < FVM_FUNCTION_PROFILE_COUNTER_MAX)
    {
        ++row->calls;
    }
    row->total_ns = FVM_FUNCTION_PROFILE_COUNTER_MAX - row->total_ns < elapsed ? FVM_FUNCTION_PROFILE_COUNTER_MAX : row->total_ns + elapsed;
    if (row->max_ns < elapsed)
    {
        row->max_ns = elapsed;
    }
}


/* EN: Test whether a byte can appear unescaped in a profile label.
 * RU: Проверить, можно ли поместить байт в имя без экранирования. */
static int label_byte(unsigned char byte)
{
    return (byte >= 'a' && byte <= 'z') || (byte >= 'A' && byte <= 'Z') ||
        (byte >= '0' && byte <= '9') || byte == '.' || byte == '_' || byte == '/';
}


/* EN: Copy an escaped label into the bounded row, shortening at a byte boundary.
 * RU: Скопировать экранированное имя в ограниченное поле, обрезая по границе байта. */
static void snapshot_label(char *out, const char *label)
{
    static const char digits[] = "0123456789ABCDEF"; /* Escape alphabet shared with exit reports. */
    const unsigned char *byte = (const unsigned char *)label;
    size_t used = 0;
    if (!*byte)
    {
        out[used++] = '-';
    }
    while (*byte)
    {
        int plain = label_byte(*byte);
        size_t width = plain ? 1U : 3U;
        if (used + width + (byte[1] != 0) >= FVM_FUNCTION_PROFILE_LABEL)
        {
            out[used++] = '~';
            break;
        }
        if (plain)
        {
            out[used++] = (char)*byte;
        }
        else
        {
            out[used++] = '%';
            out[used++] = digits[*byte >> 4];
            out[used++] = digits[*byte & 15];
        }
        ++byte;
    }
    out[used] = '\0';
}


/* EN/RU: See function_profile_store.h. / См. function_profile_store.h. */
void fvm_function_profile_copy(const FVM_FunctionProfile *profile, FVM_FunctionProfileSample *out)
{
    const FVM_FunctionProfileRow *selected[FVM_FUNCTION_PROFILE_TOP];
    unsigned i;
    memset(out, 0, sizeof(*out));
    if (!profile)
    {
        return;
    }
    out->enabled = 1;
    out->dropped = profile->dropped;
    for (i = 0; i < profile->count; ++i)
    {
        const FVM_FunctionProfileRow *row = &profile->rows[i];
        unsigned rank = 0;
        unsigned tail;
        if (!row->calls)
        {
            continue;
        }
        ++out->sites;
        while (rank < out->used && selected[rank]->total_ns >= row->total_ns)
        {
            ++rank;
        }
        if (rank == FVM_FUNCTION_PROFILE_TOP)
        {
            continue;
        }
        if (out->used < FVM_FUNCTION_PROFILE_TOP)
        {
            ++out->used;
        }
        for (tail = out->used - 1; tail > rank; --tail)
        {
            selected[tail] = selected[tail - 1];
        }
        selected[rank] = row;
    }
    for (i = 0; i < out->used; ++i)
    {
        const FVM_FunctionProfileRow *source = selected[i];
        FVM_FunctionProfileSampleRow *row = &out->rows[i];
        const char *path = source->module;
        const char *file = strrchr(path, '/');
        if (file && file[1] && strlen(path) >= FVM_FUNCTION_PROFILE_LABEL)
        {
            snapshot_label(row->module, file + 1);
        }
        else
        {
            snapshot_label(row->module, path);
        }
        snapshot_label(row->function, source->function);
        row->site = source->site;
        row->calls = source->calls;
        row->total_ns = source->total_ns;
        row->max_ns = source->max_ns;
    }
}


/* EN/RU: See function_profile_store.h. / См. function_profile_store.h. */
size_t fvm_function_profile_line(const FVM_FunctionProfileSampleRow *row, char *bytes, size_t capacity)
{
    int size = snprintf(bytes, capacity, "%s %s %" PRIu64 " %" PRIu64 " %" PRIu64 " %" PRIu64,
        row->module, row->function, row->site, row->calls, row->total_ns, row->max_ns);
    return size > 0 && (size_t)size < capacity ? (size_t)size : 0;
}


/* EN: Print a delimited site field with nonidentifier bytes escaped.
 * RU: Напечатать поле позиции, экранируя байты за пределами идентификатора. */
static void emit_label(const char *label)
{
    const unsigned char *byte = (const unsigned char *)label;
    if (!*byte)
    {
        fputc('-', stderr);
    }
    for (; *byte; ++byte)
    {
        if (label_byte(*byte))
        {
            fputc(*byte, stderr);
        }
        else
        {
            fprintf(stderr, "%%%02X", (unsigned)*byte);
        }
    }
}


/* EN/RU: See function_profile_store.h. / См. function_profile_store.h. */
void fvm_function_profile_emit(FVM_FunctionProfile *profile, const char *vm)
{
    unsigned i;
    for (i = 0; i < profile->count; ++i)
    {
        FVM_FunctionProfileRow *row = &profile->rows[i];
        if (row->calls)
        {
            fprintf(stderr, "NATIVEVM_FUNCTION engine=%s module=", vm);
            emit_label(row->module);
            fputs(" function=", stderr);
            emit_label(row->function);
            fprintf(stderr, " site=%" PRIu64 " calls=%" PRIu64 " total_ns=%" PRIu64 " max_ns=%" PRIu64 "\n",
                row->site, row->calls, row->total_ns, row->max_ns);
        }
        free(row->module);
        free(row->function);
    }
    if (profile->dropped)
    {
        fprintf(stderr, "NATIVEVM_FUNCTION_DROPS engine=%s count=%" PRIu64 "\n", vm, profile->dropped);
    }
    memset(profile, 0, sizeof(*profile));
}
