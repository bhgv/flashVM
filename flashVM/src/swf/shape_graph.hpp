/* FlashVM: managed graph encoding of immutable SWF vector resources. */
#ifndef FVM_SWF_SHAPE_GRAPH_HPP
#define FVM_SWF_SHAPE_GRAPH_HPP /* Include guard for managed shape construction. */
#include "shape.hpp"
#include "../core/runtime.hpp"


/* [GC:] Build a definition whose owned paths/commands survive ordinary graph transport. */
FVM_Result fvm_swf_shape_build(FVM_Context *, const FVM_SWFShape &, FVM_Object **, FVM_Object *bitmap_definitions = 0);


/* EN: Construct rectangle geometry for a bitmap definition or an embedded video surface.
 * RU: Построить прямоугольник для изображения или встроенного видео. */
void fvm_swf_bitmap_geometry(unsigned id, unsigned width, unsigned height, unsigned style, FVM_SWFShape &out);
#endif
