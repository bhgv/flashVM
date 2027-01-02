/* Copyright (c) 2027 bhgv
 * [GC:] EN: Optional linker wrapper for the paired SDL viewer test. Observe
 * full collections without adding a collection or retaining a context.
 * RU: Необязательная обёртка линкера для парной проверки просмотрщика.
 * Наблюдать полные сборки без дополнительных вызовов GC и удержания контекста.
 */
#include "flashvm/gc.h"
#include <stdio.h>
#include <stdlib.h>

extern FVM_Result __real_fvm_gc_collect(FVM_Context *, unsigned long *);


/* [GC:] EN: Forward the original request once. On success log reclaimed,
 * live, pinned and managed string storage after that pass. The test reader
 * checks these rows between two consecutive playback intervals.
 * RU: Передать исходный запрос один раз. После прохода записать число
 * освобождённых, живых и закреплённых объектов и объём памяти строк.
 * Тест проверяет строки между двумя соседними интервалами воспроизведения. */
FVM_Result __wrap_fvm_gc_collect(FVM_Context *context, unsigned long *reclaimed)
{
    FVM_GCStats heap;
    FVM_GCStringStats strings;
    unsigned long count = 0;
    FVM_Result status = __real_fvm_gc_collect(context,reclaimed ? reclaimed : &count);
    const char *path = getenv("FVM_TEST_ASSET_METRICS");
    heap.struct_size = sizeof(heap);
    if (path && getenv("FVM_TEST_ASSET_CHECK_GC"))
    {
        FILE *out = fopen(path,"a");
        if (!out)
        {
            perror("GC metrics");
            exit(1);
        }
        if (status != FVM_OK || fvm_gc_stats(context,&heap) != FVM_OK ||
            fvm_gc_string_stats(context,&strings) != FVM_OK)
        {
            fprintf(out,"failed_gc\n");
        }
        else
        {
            fprintf(out,"full_gc %lu %lu %lu %llu\n",reclaimed ? *reclaimed : count,
                    heap.live_objects,heap.pinned_objects,(unsigned long long)strings.allocated_bytes);
        }
        if (ferror(out) || fclose(out))
        {
            fprintf(stderr,"Cannot save GC metrics\n");
            exit(1);
        }
    }
    return status;
}
