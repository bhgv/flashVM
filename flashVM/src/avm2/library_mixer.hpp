/* Copyright (c) 2026 bhgv
 * EN: Expose the context's overall PCM routing as a copyable AS3 SoundTransform.
 * RU: Предоставить общую маршрутизацию PCM как копируемый SoundTransform AS3.
 */
#ifndef FVM_AVM2_LIBRARY_MIXER_HPP
#define FVM_AVM2_LIBRARY_MIXER_HPP
#include "flashvm/value.h"

namespace fvm_avm2
{
/* [GC:] EN: Read a detached transform or apply a copy at the owner mixer.
 * RU: Прочитать независимое преобразование или применить копию в микшере владельца. */
FVM_Result read_master_transform(FVM_Context &context, FVM_Value &out);
FVM_Result write_master_transform(FVM_Context &context, const FVM_Value &value);
}
#endif
