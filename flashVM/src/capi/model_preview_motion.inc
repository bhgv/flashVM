/* Copyright (c) 2027 bhgv
 * [GC:] EN: Return a local pose table from GLB without touching retained geometry.
 * RU: Выдать таблицу поз из GLB без изменения сохранённой геометрии.
 */
#ifdef FVM_MODEL_PREVIEW_MODELIO
#include "modelio/gltf_motion.h"
#include "../avm2/data_literals.hpp"

namespace
{


/* EN: Keep the names and poses alive until packed_array has copied them.
 * RU: Сохранять имена и позы до завершения копирования в packed_array. */
struct MotionSource
{
    modelio_gltf_motion *clip; /* Private local samples / Закрытые локальные позы. */


    /* EN/RU: Start empty / Начать без данных. */
    MotionSource() : clip(0)
    {
    }


    /* EN/RU: Release on all exits / Освободить на всех выходах. */
    ~MotionSource()
    {
        modelio_gltf_motion_free(clip);
    }
};
}
#endif


/* [GC:] EN/RU: Contract/Договор — bitmap_skin_import.hpp. */
FVM_Result fvm_avm2::import_glb_motion(FVM_Context &owner, const void *data, size_t size, size_t index,
    size_t budget, FVM_ExecutionWorkScope &work, FVM_Value &out)
{
#ifdef FVM_MODEL_PREVIEW_MODELIO
    MotionSource source;
    if (modelio_gltf_decode_motion(data,size,index,budget,&source.clip) != MODELIO_GLB_OK)
    {
        return FVM_OK;
    }
    const modelio_gltf_motion &clip = *source.clip;
    const size_t joints = clip.joint_count;
    const size_t poses = clip.key_count*joints;
    size_t masks = 0;
    for (size_t j = 0; j < joints; ++j)
    {
        if (clip.step[j] || clip.cubic[j])
        {
            masks = joints;
            break;
        }
    }
    const size_t curves = clip.curves ? poses : 0;
    const size_t width = 15; /* EN/RU: Two XYZ+XYZW slopes and raw length / Две касательные и длина. */
    const size_t count = 3+2*joints+clip.key_count+7*poses+masks+width*curves;
    if (!take(budget,1,sizeof(clip)) || !take(budget,poses,sizeof(modelio_gltf_pose)) ||
        (curves && !take(budget,curves,sizeof(modelio_gltf_curve))) ||
        !take(budget,count,2*sizeof(FVM_Value)) || !take(budget,joints,MODELIO_SKIN_NAME))
    {
        return FVM_OK;
    }
    const FVM_Result status = work.step(count);
    if (status != FVM_OK)
    {
        return status;
    }
    fvm_detail::vector<FVM_Value> values(count);
    FVM_Value *row = values.begin();
    fvm_value_number(row++,static_cast<double>(clip.clip_count));
    fvm_value_number(row++,static_cast<double>(joints));
    fvm_value_number(row++,static_cast<double>(clip.key_count));
    for (size_t j = 0; j < joints; ++j)
    {
        fvm_value_string(row++,clip.joints[j].name);
        fvm_value_number(row++,clip.joints[j].parent);
    }
    for (size_t t = 0; t < clip.key_count; ++t)
    {
        fvm_value_number(row++,static_cast<double>(clip.seconds[t]));
        for (size_t j = 0; j < joints; ++j)
        {
            const modelio_gltf_pose &pose = clip.poses[t*joints+j];
            for (size_t k = 0; k < 3; ++k)
            {
                if (std::fabs(pose.translation[k]) > FVM_RIG_COMPONENT)
                {
                    return FVM_OK;
                }
                fvm_value_number(row++,pose.translation[k]);
            }
            for (size_t k = 0; k < 4; ++k)
            {
                fvm_value_number(row++,pose.rotation[k]);
            }
        }
    }
    for (size_t j = 0; j < masks; ++j)
    {
        fvm_value_number(row++,clip.step[j] | (clip.cubic[j] << 2));
    }
    for (size_t i = 0; i < curves; ++i)
    {
        const modelio_gltf_curve &curve = clip.curves[i];
        fvm_value_number(row++,curve.magnitude);
        for (size_t side = 0; side < 2; ++side)
        {
            const modelio_gltf_pose &slope = side ? curve.outgoing : curve.incoming;
            for (size_t k = 0; k < 3; ++k)
            {
                fvm_value_number(row++,slope.translation[k]);
            }
            for (size_t k = 0; k < 4; ++k)
            {
                fvm_value_number(row++,slope.rotation[k]);
            }
        }
    }
    return packed_array(&owner,work,count,values.begin(),out);
#else
    (void)owner;
    (void)data;
    (void)size;
    (void)index;
    (void)budget;
    (void)work;
    (void)out;
    return FVM_OK;
#endif
}
