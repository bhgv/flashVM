/* Copyright (c) 2026 bhgv
 * EN: Adapt DisplayObject translation to the shared scene3d C ABI.
 * RU: Связать перенос DisplayObject с общим C ABI scene3d.
 */
#ifndef FVM_AVM2_DISPLAY_SPATIAL_HPP
#define FVM_AVM2_DISPLAY_SPATIAL_HPP
#include "flashvm/scene3d.h"
#include "flashvm/value.h"

namespace fvm_avm2
{


/* EN: Identify x/y or version-gated z; COUNT denotes another property.
 * RU: Определить x/y или z с учётом версии; COUNT означает другое свойство. */
unsigned int display_translation_axis(const FVM_Value &name, unsigned int version);


/* EN: Report only the newly introduced SWF 10 property.
 * RU: Сообщить только о новом свойстве SWF 10. */
bool spatial_display_property(const FVM_Value &name, unsigned int version);


/* [GC:] EN: Read or write the local translation through the shared C ABI.
 * NOT_FOUND keeps the ordinary typed affine path in the caller.
 * RU: Прочитать или записать перенос через общий C ABI.
 * NOT_FOUND сохраняет обычный типизированный affine-путь вызывающего. */
FVM_Result read_display_translation(FVM_Object &clip, const FVM_Value &name,
                                    unsigned int version, FVM_Value &out);
FVM_Result write_display_translation(FVM_Object &clip, const FVM_Value &name,
                                     unsigned int version, FVM_Value value);
}
#endif
