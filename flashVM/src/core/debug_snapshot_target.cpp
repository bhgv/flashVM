/* Copyright (c) 2026 bhgv
 * EN: Expose the stopped action's display target to the copied Watch graph.
 * RU: Предоставить цель остановленного действия для копии графа Watch.
 */
#include "runtime.hpp"
#include "debug_snapshot.h"


/* [GC:] EN: Borrow the already rooted clip. Watch copies its raw data at this
 * boundary. No property lookup, allocation, or user callback is involved.
 * RU: Заимствовать клип с удерживаемым корнем. Watch копирует данные на этой
 * границе без поиска свойств, выделения памяти и пользовательских вызовов. */
int fvm_debug_snapshot_target(FVM_Context *context, FVM_Value *out)
{
    if (!context || !out || !context->execution_mode.breakpoint_busy)
    {
        return 0;
    }
    FVM_Object *clip = context->avm1_target_clip;
    if (!clip)
    {
        clip = context->avm1_base_clip ? context->avm1_base_clip : context->swf_root;
    }
    if (!clip)
    {
        return 0;
    }
    fvm_value_undefined(out);
    out->type = FVM_VALUE_OBJECT;
    out->object = clip;
    return 1;
}


/* EN/RU: See debug_snapshot.h. / См. debug_snapshot.h. */
int fvm_debug_snapshot_return(FVM_Context *context, FVM_Value *out)
{
    if (!context || !out || !context->execution_mode.breakpoint_return)
    {
        return 0;
    }
    *out = *context->execution_mode.breakpoint_return;
    return 1;
}
