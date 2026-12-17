/* Copyright (c) 2026 bhgv
 * EN: Expose the context's overall PCM routing as a copyable AS3 SoundTransform.
 * RU: Предоставить общую маршрутизацию PCM как копируемый SoundTransform AS3.
 */
#ifndef FVM_AVM2_LIBRARY_MIXER_HPP
#define FVM_AVM2_LIBRARY_MIXER_HPP
#include "flashvm/value.h"

namespace fvm_avm2
{
/* [GC:] EN: Read or replace the transform of a display object or microphone. A null target selects the master mixer.
 * RU: Прочитать или заменить матрицу объекта сцены или микрофона. Null выбирает общий микшер. */
FVM_Result read_sound_transform(FVM_Context &context, FVM_Object *target, FVM_Value &out);
FVM_Result write_sound_transform(FVM_Context &context, FVM_Object *target, const FVM_Value &value);
}
#endif
