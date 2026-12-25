/* Copyright (c) 2026 bhgv
 * [GC:] EN: Share native clip pose storage validation between queries and transactions.
 * RU: Общая проверка состояния пространственных поз клипов для запросов и транзакций.
 */
#ifndef FVM_SCENE3D_CLIP_STATE_HPP
#define FVM_SCENE3D_CLIP_STATE_HPP
#include "flashvm/scene3d.h"

namespace fvm_scene3d_detail
{
extern const char PoseKey[]; /* [GC:] EN: Private managed clip-to-matrix edge. / RU: Закрытая управляемая ссылка клип-матрица. */


/* [GC:] EN: Borrow private data of a live clip in context; reject collector teardown.
 * RU: Заимствовать закрытые данные живого clip контекста; отклонить фазу сборки/разрушения. */
FVM_Result clip_state(FVM_Context *context, FVM_Object *clip, FVM_Object *&data);


/* [GC:] EN: Copy finite spatial coefficients from data into out; absent pose is NOT_FOUND.
 * RU: Копировать конечные пространственные коэффициенты из data в out; нет позы — NOT_FOUND. */
FVM_Result read_pose(FVM_Context *context, FVM_Object *data, FVM_Scene3DMatrix &out);
}
#endif
