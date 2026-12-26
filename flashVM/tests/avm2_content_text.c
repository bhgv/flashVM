/* Copyright (c) 2026 bhgv
 * [GC:] EN: Exercise the counted FTE text helpers from a C90 caller.
 * RU: Проверить помощники FTE для строк с длиной из программы C90.
 */
#include "../src/avm2/content_text.h"
#include "flashvm/gc_roots.h"
#include "flashvm/gc.h"
#include <stdio.h>
#include <string.h>


/* EN: Query and compare exact units, including NUL and surrogate code units.
 * RU: Запросить и сравнить точные единицы, включая NUL и суррогаты. */
static int same(const FVM_Value *value, const unsigned short *expected, size_t count)
{
    unsigned short units[16];
    size_t written = 0;
    return count <= sizeof(units) / sizeof(*units) &&
        fvm_value_get_utf16(value, units, sizeof(units) / sizeof(*units), &written) == FVM_OK &&
        written == count && (!count || !memcmp(units, expected, count * sizeof(*units)));
}


/* [GC:] EN: Stage and root values, check rejected operations do not touch the
 * destination, collect, and verify exact UTF-16 after edits.
 * RU: Подготовить и удерживать значения, проверить неизменность результата
 * при отказе, выполнить GC и проверить точные UTF-16 после редактирования. */
static int checks(FVM_Context *context)
{
    const unsigned short sample[] = {65, 0xD83D, 0xDE00, 0, FVM_FTE_GRAPHIC_ELEMENT, 66};
    const unsigned short expected[] = {65, 0xD83D, 0xDE00, 0, 66};
    const unsigned short replacement[] = {0x042F, 0};
    const unsigned short edited[] = {65, 0xD83D, 0x042F, 0, 0, 66};
    FVM_Value raw, visible, insert, result, nil;
    FVM_GCRootScope *roots = 0;
    unsigned long reclaimed = 0;
    int passed = 0;
    fvm_value_undefined(&nil);
    nil.type = FVM_VALUE_NULL;
    if (fvm_gc_roots_begin(context, &roots) != FVM_OK)
    {
        return 0;
    }
    if (fvm_value_string_utf16(context, sample, sizeof(sample) / sizeof(*sample), &raw) != FVM_OK ||
        fvm_gc_roots_add(roots, &raw) != FVM_OK ||
        fvm_fte_visible_text(context, &raw, &visible) != FVM_OK ||
        !same(&visible, expected, sizeof(expected) / sizeof(*expected)) ||
        fvm_gc_roots_add(roots, &visible) != FVM_OK ||
        fvm_value_string_utf16(context, replacement, sizeof(replacement) / sizeof(*replacement), &insert) != FVM_OK ||
        fvm_gc_roots_add(roots, &insert) != FVM_OK ||
        fvm_gc_collect(context, &reclaimed) != FVM_OK)
    {
        fprintf(stderr, "Cannot prepare retained text inputs\n");
    }
    else
    {
        fvm_value_number(&result, 314);
        if (fvm_fte_replace_text(context, &visible, 2, 1, &insert, &result) != FVM_INVALID_ARGUMENT ||
            fvm_fte_replace_text(context, &visible, -1, 0, &insert, &result) != FVM_INVALID_ARGUMENT ||
            fvm_fte_replace_text(context, &visible, 0, 6, &insert, &result) != FVM_INVALID_ARGUMENT ||
            result.type != FVM_VALUE_NUMBER || result.number != 314 ||
            fvm_fte_replace_text(context, &visible, 2, 3, &insert, &result) != FVM_OK ||
            !same(&result, edited, sizeof(edited) / sizeof(*edited)) ||
            fvm_gc_roots_add(roots, &result) != FVM_OK ||
            fvm_gc_collect(context, &reclaimed) != FVM_OK ||
            !same(&result, edited, sizeof(edited) / sizeof(*edited)) ||
            fvm_fte_replace_text(context, &nil, 0, 0, &insert, &result) != FVM_OK ||
            !same(&result, replacement, sizeof(replacement) / sizeof(*replacement)) ||
            fvm_fte_replace_text(context, &result, 0, 2, &nil, &result) != FVM_OK ||
            !same(&result, 0, 0))
        {
            fprintf(stderr, "Counted edit or atomic rejection failed\n");
        }
        else
        {
            passed = 1;
        }
    }
    if (fvm_gc_roots_end(roots) != FVM_OK)
    {
        passed = 0;
    }
    return passed;
}


/* EN: Check both unrestricted normal operations and a work-limited runtime.
 * RU: Проверить обычные операции и runtime с ограниченным бюджетом работы. */
int main(void)
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    FVM_Value source, replacement, result;
    int passed;
    if (fvm_config_init(&config) != FVM_OK)
    {
        return 1;
    }
    config.instruction_limit = 0;
    if (fvm_runtime_create(&config, &runtime) != FVM_OK ||
        fvm_context_create(runtime, &context) != FVM_OK)
    {
        fvm_runtime_destroy(runtime);
        return 1;
    }
    passed = checks(context);
    fvm_context_destroy(context);
    fvm_runtime_destroy(runtime);
    if (!passed)
    {
        return 1;
    }
    config.instruction_limit = 1;
    runtime = 0;
    context = 0;
    if (fvm_runtime_create(&config, &runtime) != FVM_OK ||
        fvm_context_create(runtime, &context) != FVM_OK)
    {
        fvm_runtime_destroy(runtime);
        return 1;
    }
    fvm_value_string(&source, "abc");
    fvm_value_string(&replacement, "x");
    fvm_value_number(&result, 314);
    passed = fvm_fte_replace_text(context, &source, 0, 1, &replacement, &result) == FVM_ERROR &&
        result.type == FVM_VALUE_NUMBER && result.number == 314;
    fvm_context_destroy(context);
    fvm_runtime_destroy(runtime);
    if (!passed)
    {
        fprintf(stderr, "Work limit failed\n");
        return 1;
    }
    return 0;
}
