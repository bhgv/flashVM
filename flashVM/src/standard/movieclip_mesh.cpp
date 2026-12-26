/* Copyright (c) 2026 bhgv
 * [GC:] EN: Replay a managed numeric mesh snapshot without script callbacks.
 * RU: Воспроизвести управляемый численный снимок mesh без скриптовых вызовов.
 */
#include "movieclip_mesh.hpp"
#include "../core/runtime.hpp"
#include "movieclip_storage.hpp"
#include "../details/vector.hpp"
#include <new>

namespace
{
using namespace fvm_movieclip_storage;
struct OwnedMesh
{
    FVM_GraphicsMesh *value;
    OwnedMesh() : value(0) {}
    ~OwnedMesh() { fvm_graphics_mesh_destroy(value); }
private:
    OwnedMesh(const OwnedMesh &);
    OwnedMesh &operator=(const OwnedMesh &);
};


/* [GC:] EN: Copy raw flattened local triangles; publication and culling
 * have already occurred. No script runs while copying private slots.
 * RU: Скопировать локальные развёрнутые треугольники; публикация и
 * culling уже выполнены. При чтении закрытых слотов скрипт не выполняется. */
FVM_Result local_mesh(FVM_Context *context, FVM_Object *part, FVM_GraphicsMesh **out)
try
{
    FVM_Object *storage = 0;
    unsigned long components = 0;
    if (!context || !part || part->owner != context || !out ||
        private_object(part, "mesh", storage) != FVM_OK || !storage || storage->owner != context ||
        integer_field(storage, "components", 3, components) != FVM_OK || components == 1 ||
        storage->indexed.size() % 15 || storage->indexed.size() / 5 > FVM_GRAPHICS_MESH_MAX_VERTICES)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const size_t vertices = storage->indexed.size() / 5;
    fvm_detail::vector<double> xy(vertices * 2), uv(vertices * components);
    for (size_t i = 0; i < vertices; ++i)
    {
        double fields[5];
        for (unsigned int j = 0; j < 5; ++j)
        {
            Slots::const_iterator value = storage->indexed.find(static_cast<unsigned long>(i * 5 + j));
            if (value == storage->indexed.end() || value->second.type != FVM_VALUE_NUMBER)
            {
                return FVM_INVALID_ARGUMENT;
            }
            fields[j] = value->second.number;
        }
        xy[i * 2] = fields[0];
        xy[i * 2 + 1] = fields[1];
        for (unsigned int j = 0; j < components; ++j)
        {
            uv[i * components + j] = fields[j + 2];
        }
    }
    return fvm_graphics_mesh_build(xy.begin(), xy.size(), 0, 0,
        components ? uv.begin() : 0, uv.size(), FVM_GRAPHICS_MESH_CULL_NONE, 10, out);
}
catch (const std::bad_alloc &)
{
    return FVM_OUT_OF_MEMORY;
}
}


/* [GC:] EN/RU: See movieclip_mesh.hpp. / См. movieclip_mesh.hpp. */
FVM_Result fvm_movieclip_mesh_device(FVM_Context *context, FVM_Object *part,
    const FVM_Affine &world, FVM_GraphicsMesh **out)
{
    OwnedMesh local;
    const FVM_Result result = local_mesh(context, part, &local.value);
    return result == FVM_OK ? fvm_graphics_mesh_copy_affine(local.value, &world, out) : result;
}


/* [GC:] EN/RU: See movieclip_mesh.hpp. / См. movieclip_mesh.hpp. */
FVM_Result fvm_movieclip_mesh_project_device(FVM_Context *context, FVM_Object *part,
    const FVM_Scene3DMatrix &world, const FVM_Scene3DCamera &camera,
    const FVM_Affine &device, const FVM_PathBounds &viewport, FVM_GraphicsMesh **out)
{
    OwnedMesh local;
    const FVM_Result result = local_mesh(context, part, &local.value);
    return result == FVM_OK ? fvm_graphics_mesh_project_device(local.value,
        &world, &camera, &device, &viewport, 1e-6, FVM_GRAPHICS_MESH_MAX_PROJECT_WORK, out) : result;
}
