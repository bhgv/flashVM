/* Copyright (c) 2026 bhgv
 * EN: Shared device-space homogeneous plane for vector and mesh projection.
 * RU: Общая однородная плоскость устройства для проекции контуров и mesh.
 */
#ifndef FVM_SCENE3D_DEVICE_PLANE_HPP
#define FVM_SCENE3D_DEVICE_PLANE_HPP
#include "flashvm/scene3d.h"


/* EN: Copy validated world/camera and compose the host affine before division.
 * Return INVALID_ARGUMENT without publishing on nonfinite input.
 * RU: Копировать проверенные world/camera и применить affine хоста до деления.
 * При неконечных аргументах INVALID_ARGUMENT без публикации результата. */
FVM_Result fvm_scene3d_device_plane(const FVM_Scene3DMatrix *world,
    const FVM_Scene3DCamera *camera, const FVM_Affine *stage_to_device, FVM_Scene3DPlane &out);
#endif
