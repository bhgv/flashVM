/* Copyright (c) 2026 bhgv
 * EN: Adapt DisplayObject spatial scalars to the shared scene3d C ABI.
 * RU: Связать пространственные скаляры DisplayObject с общим C ABI scene3d.
 */
#ifndef FVM_AVM2_DISPLAY_SPATIAL_HPP
#define FVM_AVM2_DISPLAY_SPATIAL_HPP
#include "flashvm/scene3d.h"
#include "flashvm/value.h"

namespace fvm_avm2
{


/* EN: Identify a scalar dispatched to the common C ABI.
 * RU: Определить скаляр, направляемый в общий C ABI. */
bool display_spatial_scalar(const FVM_Value &name, unsigned int version);


/* EN: Report only the newly introduced SWF 10 properties.
 * RU: Сообщить только о новых свойствах SWF 10. */
bool spatial_display_property(const FVM_Value &name, unsigned int version);


/* [GC:] EN: Read or write the local spatial scalar through the shared C ABI.
 * NOT_FOUND keeps the ordinary typed affine path in the caller.
 * RU: Прочитать или записать пространственный скаляр через общий C ABI.
 * NOT_FOUND сохраняет обычный типизированный affine-путь вызывающего. */
FVM_Result read_display_spatial(FVM_Object &clip, const FVM_Value &name,
                                    unsigned int version, FVM_Value &out);
FVM_Result write_display_spatial(FVM_Object &clip, const FVM_Value &name,
                                     unsigned int version, FVM_Value value);
}
#endif
