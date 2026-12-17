/* Copyright (c) 2026 bhgv
 * [GC:] EN: Bind the owner's protected mixer snapshot provider.
 * RU: Привязка поставщика защищённого снимка микшера у владельца.
 */
#include "sound_analysis.h"
#include "../core/runtime.hpp"


/* [GC:] EN/RU: See sound_analysis.h. / См. sound_analysis.h. */
extern "C" FVM_Result fvm_sound_analysis_set(FVM_Context *context, FVM_SoundAnalysisCallback callback, void *userdata)
{
    if (!context || context->destroying || context->gc_collecting || context->gc_releasing)
    {
        return FVM_INVALID_ARGUMENT;
    }
    context->sound_analysis = callback;
    context->sound_analysis_userdata = callback ? userdata : 0;
    return FVM_OK;
}
