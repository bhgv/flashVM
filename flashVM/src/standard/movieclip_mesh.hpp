/* Copyright (c) 2026 bhgv
 * [GC:] EN: Decode the retained mesh snapshot through the numeric C API.
 * RU: Декодировать сохранённый снимок mesh через численный C API.
 */
#ifndef FVM_MOVIECLIP_MESH_HPP
#define FVM_MOVIECLIP_MESH_HPP
#include "flashvm/graphics_mesh.h"

/* EN: Borrow and validate the managed mesh data, return owned device mesh.
 * RU: Проверить заимствованные данные mesh, вернуть собственный mesh устройства. */
FVM_Result fvm_movieclip_mesh_device(FVM_Context *context, FVM_Object *part,
    const FVM_Affine &world, FVM_GraphicsMesh **out);

#endif
