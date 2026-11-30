/* Copyright (c) 2026 bhgv
 * EN: Accumulate inclusive function durations with bounded native storage.
 * RU: Накапливать длительности функций с вложенными вызовами в ограниченной памяти.
 */
#include "../core/function_profile_store.h"
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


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
    if (profile->dropped < UINT64_MAX)
    {
        ++profile->dropped;
    }
    return FVM_FUNCTION_PROFILE_NONE;
}


/* EN/RU: See function_profile_store.h. / См. function_profile_store.h. */
void fvm_function_profile_add(FVM_FunctionProfile *profile, unsigned slot, uint64_t elapsed)
{
    FVM_FunctionProfileRow *row = &profile->rows[slot];
    if (row->calls < UINT64_MAX)
    {
        ++row->calls;
    }
    row->total_ns = UINT64_MAX - row->total_ns < elapsed ? UINT64_MAX : row->total_ns + elapsed;
    if (row->max_ns < elapsed)
    {
        row->max_ns = elapsed;
    }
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
        if ((*byte >= 'a' && *byte <= 'z') || (*byte >= 'A' && *byte <= 'Z') ||
            (*byte >= '0' && *byte <= '9') || *byte == '.' || *byte == '_' || *byte == '/')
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
