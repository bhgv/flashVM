/* Copyright (c) 2027 bhgv
 * EN: Shared coverage bound for GPU-skinned bitmap and texture previews.
 * RU: Общая граница отрисовки деформированной сетки в bitmap и текстуру GPU.
 */
#ifndef FVM_PREVIEW_SKIN_BOUNDS_HPP
#define FVM_PREVIEW_SKIN_BOUNDS_HPP
#include "preview_bounds.hpp"
#include "../standard/bitmap_skin.hpp"
#include <cfloat>

namespace fvm_preview
{


/* EN: Project eight corners per group. Positive perspective divisors ensure that
 * every fragment lies in the resulting rectangle. Reject excessive overdraw.
 * RU: Спроецировать восемь углов группы. При положительном знаменателе проекции
 * прямоугольник содержит все фрагменты. Ограничить суммарное перекрытие. */
inline unsigned long skin_samples(const FvmBitmapSkin &skin, const FvmPreviewCamera &camera,
    unsigned int width, unsigned int height, FvmPreviewRect &region)
{
    unsigned long total = 0;
    for (size_t i = 0; i < skin.boxes.size(); ++i)
    {
        const FvmSkinBox &box = skin.boxes[i];
        double low[2] = {DBL_MAX,DBL_MAX};
        double high[2] = {-DBL_MAX,-DBL_MAX};
        for (unsigned int corner = 0; corner < 8; ++corner)
        {
            FvmPreviewVertex vertex;
            for (unsigned int a = 0; a < 3; ++a)
            {
                vertex.position[a] = static_cast<float>((corner & (1U << a)) ? box.high[a] : box.low[a]);
            }
            double xy[3];
            project(camera,vertex,xy);
            for (unsigned int a = 0; a < 2; ++a)
            {
                low[a] = std::min(low[a],xy[a]);
                high[a] = std::max(high[a],xy[a]);
            }
        }
        unsigned long area = 0;
        const size_t faces = std::min<size_t>(FVM_SKIN_BATCH,skin.faces.size()-i*FVM_SKIN_BATCH);
        if (!fvm_preview::add_face(low,high,high,width,height,false,area,region) ||
            area > (FVM_GRAPHICS_DRAW_MAX_SAMPLES-total)/faces)
        {
            return FVM_GRAPHICS_DRAW_MAX_SAMPLES+1UL;
        }
        total += area*faces;
    }
    return total;
}
}
#endif
