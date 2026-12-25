/* Copyright (c) 2026 bhgv
 * EN: Expose the static SWF 10 projection operations shared by AVM2 engines.
 * RU: Предоставить статические операции проекции SWF 10 для обоих движков AVM2.
 */
#ifndef FVM_AVM2_UTILS3D_HPP
#define FVM_AVM2_UTILS3D_HPP
#include "matrix3d_math.hpp"
#include "flashvm/value.h"

namespace fvm_avm2
{
class Activation; /* EN: Rooted call frame. / RU: Кадр вызова под корнем GC. */
class Script; /* EN: Owner context and active execution budget. / RU: Контекст владельца и активный бюджет исполнения. */


/* EN: Return the arity of an implemented Utils3D member or the no-method sentinel.
 * RU: Вернуть арность реализованного метода Utils3D либо признак отсутствия метода. */
size_t utils3d_arity(const FVM_Value &key);


/* EN: Project point as a position through matrix. Keep the computed depth in w.
 * RU: Спроецировать точку point матрицей matrix и сохранить вычисленную глубину в w. */
Vector3DData project_point(const Matrix3DData &matrix, const Vector3DData &point);


/* [GC:] EN: Dispatch key on the active frame and its script. Read count rooted arguments
 * from args. Return a new Vector3D or fill the supplied output vectors and return undefined.
 * RU: Выполнить key в кадре frame сценария script с count удерживаемыми аргументами args.
 * Вернуть новый Vector3D либо заполнить выходные векторы и вернуть undefined. */
FVM_Result call_utils3d(Activation &frame, Script &script, const FVM_Value &key,
                        size_t count, const FVM_Value *args, FVM_Value &out);
}
#endif
