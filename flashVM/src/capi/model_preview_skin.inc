/* Copyright (c) 2027 bhgv
 * [GC:] EN: Convert a ModelIO skin into the same first-use point order,
 * palette layout and preview mesh as the native SMD reader.
 * RU: Привести скелетную сетку ModelIO к порядку вершин, палитре
 * и геометрии нативного чтения SMD.
 */
#include "../avm2/bitmap_skin_import.hpp"

#ifdef FVM_MODEL_PREVIEW_MODELIO
#include "modelio/gltf_skin.h"
#include "swf_image_internal.h"
#include "swf_jpeg_internal.h"
#include "../standard/bitmap_decode.hpp"
#include <cstdlib>

namespace
{


/* EN: Keep the decoder's mesh and optional texture alive until publication.
 * RU: Сохранить выход декодера и текстуру до публикации. */
struct SkinSource
{
    modelio_gltf_skin *rig;  /* Owned joint and mesh data / Скелет и сетка. */
    unsigned char *pixels;   /* Decoded RGBA or null / RGBA либо null. */
    unsigned width;          /* Atlas columns / Ширина атласа. */
    unsigned height;         /* Atlas rows / Высота атласа. */


    /* EN/RU: Begin with no allocations. / Начать без выделений. */
    SkinSource() : rig(0), pixels(0), width(0), height(0)
    {
    }


    /* EN/RU: Release on every exit. / Освободить на любом выходе. */
    ~SkinSource()
    {
        modelio_gltf_skin_free(rig);
        std::free(pixels);
    }


    /* EN: Bound both source and conversion arrays by the remaining byte
     * budget. Sample only embedded color maps with the existing image codecs.
     * RU: Учесть исходные и рабочие массивы в остатке бюджета budget.
     * Встроенные карты цвета читать существующими декодерами. */
    bool prepare(size_t budget)
    {
        const modelio_gltf_mesh &mesh = *rig->mesh;
        const size_t points = mesh.vertex_count;
        const size_t corners = mesh.index_count;
        const size_t faces = corners/3;
        if (rig->joint_count > FVM_SKIN_BONES || faces > FVM_PREVIEW_FACES ||
            points > FVM_PREVIEW_POINTS || !take(budget,1,sizeof(*rig)+sizeof(mesh)) ||
            !take(budget,points,sizeof(*mesh.vertices)+sizeof(*rig->links)+sizeof(uint32_t)) ||
            !take(budget,points,sizeof(FvmSkinPoint)+sizeof(uint32_t)+sizeof(FvmPreviewProjected)) ||
            !take(budget,corners,sizeof(size_t)+sizeof(FvmPreviewVertex)+sizeof(uint32_t)) ||
            !take(budget,faces,sizeof(FvmSkinFace)) ||
            !take(budget,(faces+FVM_SKIN_BATCH-1)/FVM_SKIN_BATCH,2*sizeof(FvmSkinBatch)) ||
            !take(budget,FVM_SKIN_FIT+rig->joint_count*FVM_SKIN_BONE_ROW,sizeof(FVM_Value)))
        {
            return false;
        }
        const modelio_gltf_image_view &map = rig->image;
        if (!map.data)
        {
            return true;
        }
        const size_t limit = std::min<size_t>(budget,FVM_BITMAP_DECODE_RGBA_LIMIT);
        if (!limit)
        {
            return false;
        }
        const FVM_Result status = map.type == MODELIO_GLTF_IMAGE_PNG ?
            fvm_swf_decode_png(map.data,map.size,limit,&width,&height,&pixels) :
            fvm_swf_decode_jpeg(map.data,map.size,limit,&width,&height,&pixels);
#ifndef FVM_HAS_IMAGE_CODECS
        /* [GC:] EN: The optional decoder is absent. Keep the validated mesh,
         * links and animation available with the ordinary untextured tint.
         * Never hide malformed headers or memory failures.
         * RU: Необязательный декодер отсутствует. Оставить проверенную
         * сетку, веса и движения с обычным цветом без текстуры. Ошибки
         * заголовка и нехватку памяти по-прежнему возвращать вызывающему. */
        if (status == FVM_UNSUPPORTED && !pixels)
        {
            return true;
        }
#endif
        return status == FVM_OK && pixels && width && height;
    }


    /* EN: Average UVs at the triangle centroid and use a clamped nearest
     * sample. The skin shader currently consumes one opaque color per face.
     * RU: Для центра треугольника выбрать ближайший тексель с ограничением
     * на краях. Шейдер скелета принимает один непрозрачный цвет на грань. */
    unsigned long color(const size_t *indices) const
    {
        if (!pixels)
        {
            return FVM_SKIN_DEFAULT_RGB;
        }
        double u = 0;
        double v = 0;
        for (size_t i = 0; i < 3; ++i)
        {
            const float *uv = rig->mesh->vertices[indices[i]].texcoord;
            u += uv[0];
            v += uv[1];
        }
        const size_t x = static_cast<size_t>(std::min<double>(width-1,std::max(0.0,u*width/3)));
        const size_t y = static_cast<size_t>(std::min<double>(height-1,std::max(0.0,v*height/3)));
        const unsigned char *pixel = pixels+4*(y*width+x);
        return (static_cast<unsigned long>(pixel[0]) << 16) |
            (static_cast<unsigned long>(pixel[1]) << 8) | pixel[2];
    }

  private:
    SkinSource(const SkinSource &);
    SkinSource &operator=(const SkinSource &);
};


/* EN: Convert one validated row. Give the last positive lane the residual
 * so the common double-precision skinning path always sees unit weight.
 * RU: Перенести проверенную строку. Последнему положительному весу отдать
 * остаток, чтобы общий расчёт в double получил единичную сумму. */
bool skin_vertex(const modelio_gltf_skin &source, size_t index, FvmSkinPoint &point)
{
    const modelio_gltf_influence &row = source.links[index];
    double total = 0;
    for (size_t i = 0; i < MODELIO_SKIN_LINKS; ++i)
    {
        total += row.weight[i];
    }
    for (size_t i = 0; i < 3; ++i)
    {
        point.rest[i] = source.mesh->vertices[index].position[i];
        if (std::fabs(point.rest[i]) > FVM_RIG_COMPONENT)
        {
            return false;
        }
    }
    double sum = 0;
    for (size_t i = 0; i < MODELIO_SKIN_LINKS && sum < 1; ++i)
    {
        if (row.weight[i] > 0)
        {
            const double weight = std::min(1-sum,row.weight[i]/total);
            point.links[point.length++] = row.joint[i];
            point.links[point.length++] = weight;
            sum += weight;
        }
    }
    point.links[point.length-1] += 1-sum;
    return true;
}


/* [GC:] EN: Copy referenced vertices once in face order. Keep the compact
 * skeleton as scalar arguments until packed_array copies all borrowed names.
 * RU: Скопировать вершины в порядке первого упоминания. Хранить параметры
 * скелета как скаляры до копирования заимствованных имён в packed_array. */
bool prepare_skin(const SkinSource &input, FvmBitmapSkin &skin, FVM_Value *row)
{
    const modelio_gltf_skin &rig = *input.rig;
    const modelio_gltf_mesh &mesh = *rig.mesh;
    skin.bones = rig.joint_count;
    size_t cursor = FVM_SKIN_FIT;
    for (size_t i = 0; i < skin.bones; ++i)
    {
        const modelio_gltf_joint &j = rig.joints[i];
        fvm_value_string(row+cursor++,j.name);
        fvm_value_number(row+cursor++,j.parent);
        for (size_t k = 0; k < 3; ++k)
        {
            if (std::fabs(j.translation[k]) > FVM_RIG_COMPONENT)
            {
                return false;
            }
            fvm_value_number(row+cursor++,j.translation[k]);
        }
        for (size_t k = 0; k < 4; ++k)
        {
            fvm_value_number(row+cursor++,j.rotation[k]);
        }
    }
    fvm_detail::vector<uint32_t> remap(mesh.vertex_count);
    std::fill(remap.begin(),remap.end(),FVM_PREVIEW_EMPTY_POINT);
    skin.points.reserve(mesh.vertex_count);
    skin.faces.resize(mesh.index_count/3);
    for (size_t i = 0; i < skin.faces.size(); ++i)
    {
        FvmSkinFace &face = skin.faces[i];
        const size_t *indices = mesh.indices+3*i;
        face.rgb = input.color(indices);
        for (size_t j = 0; j < 3; ++j)
        {
            const size_t index = indices[j];
            if (remap[index] == FVM_PREVIEW_EMPTY_POINT)
            {
                FvmSkinPoint point = {};
                if (!skin_vertex(rig,index,point))
                {
                    return false;
                }
                remap[index] = static_cast<uint32_t>(skin.points.size());
                skin.points.push_back(point);
            }
            face.indices[j] = remap[index];
        }
    }
    return true;
}
}
#endif


/* [GC:] EN/RU: Contract/Договор — bitmap_skin_import.hpp. */
FVM_Result fvm_avm2::import_glb_skin(FVM_Context &owner, FVM_BitmapState &bitmap, const void *data,
    size_t size, size_t budget, FVM_ExecutionWorkScope &work, FVM_Value &out)
{
#ifdef FVM_MODEL_PREVIEW_MODELIO
    SkinSource input;
    if (modelio_gltf_decode_skin(data,size,budget,&input.rig) != MODELIO_GLB_OK ||
        !input.prepare(budget))
    {
        return FVM_OK;
    }
    const FVM_Result status = work.step(input.rig->mesh->index_count);
    if (status != FVM_OK)
    {
        return status;
    }
    FvmBitmapSkin skin;
    fvm_detail::vector<FVM_Value> row(FVM_SKIN_FIT+input.rig->joint_count*FVM_SKIN_BONE_ROW);
    if (!prepare_skin(input,skin,row.begin()))
    {
        return FVM_OK;
    }
    return publish_skin(owner,bitmap,skin,work,row.begin(),row.size(),out);
#else
    (void)owner;
    (void)bitmap;
    (void)data;
    (void)size;
    (void)budget;
    (void)work;
    (void)out;
    return FVM_OK;
#endif
}
