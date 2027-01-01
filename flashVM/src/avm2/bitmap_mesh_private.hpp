/* Copyright (c) 2026 bhgv
 * EN: Shared private reference mesh submission for projected and retained models.
 * RU: Общий эталонный вывод спроецированных и сохранённых моделей.
 */
#ifndef FVM_BITMAP_MESH_PRIVATE_HPP
#define FVM_BITMAP_MESH_PRIVATE_HPP
#include "../core/stage_planes.hpp"
#include "../core/execution_work_scope.hpp"

#define FVM_MESH_STRIDE 32U /* Eight float lanes / Восемь float. */
#define FVM_MESH_FIELDS 10U /* Three positions and RGB / Три позиции и RGB. */

namespace fvm_avm2
{
namespace mesh_detail
{
/* EN: Prepare the private device and, if requested, configure CPU depth storage.
 * RU: Подготовить отдельное устройство и при необходимости память глубины CPU. */
FVM_Result prepare(FVM_Stage3DHostState &host, unsigned int width, unsigned int height, bool reference);

/* EN: Pack a checked projected triangle into caller storage; optional shades supplies three RGB24 colors.
 * RU: Упаковать проверенный треугольник; shades задаёт три цвета RGB24 либо NULL. */
bool triangle(const double *row, unsigned int width, unsigned int height, unsigned char *dst,
    const unsigned long *shades = 0);

/* EN: Draw borrowed packed geometry to private reference storage.
 * RU: Вывести заимствованную упакованную геометрию в закрытую цель. */
FVM_Result submit(FVM_GraphicsDevice *device, FVM_ExecutionWorkScope &work, size_t count,
    const unsigned char *vertices, const unsigned char *indices);
}
}
#endif
