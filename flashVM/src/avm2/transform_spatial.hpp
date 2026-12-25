/* Copyright (c) 2026 bhgv
 * [GC:] EN: Bind SWF 10 Transform spatial members to the common clip C API.
 * RU: Связать пространственные члены Transform SWF 10 с общим C API клипов.
 */
#ifndef FVM_AVM2_TRANSFORM_SPATIAL_HPP
#define FVM_AVM2_TRANSFORM_SPATIAL_HPP
#include "names.hpp"

namespace fvm_avm2
{


/* EN: Identify a spatial Transform name, regardless of caller version.
 * RU: Распознать пространственное имя Transform независимо от версии вызывающего. */
bool spatial_transform_member(const FVM_Value &name);


/* EN: Return the version-gated method arity, or NO_METHOD.
 * RU: Вернуть арность метода с учётом версии либо NO_METHOD. */
size_t spatial_transform_arity(const FVM_Value &name, unsigned int version);


/* [GC:] EN: Read a new Matrix3D snapshot from the target's private pose or null.
 * RU: Прочитать новую копию Matrix3D из закрытой позы target либо null. */
FVM_Result read_spatial_transform(FVM_Object &target, FVM_Value &out);


/* [GC:] EN: Validate a rooted Matrix3D or null and copy/clear the target's pose.
 * RU: Проверить удерживаемый Matrix3D либо null, скопировать/удалить позу target. */
FVM_Result write_spatial_transform(FVM_Object &target, FVM_Value value);


/* [GC:] EN: Promote target's local affine to a spatial pose on matrix=null.
 * Existing spatial poses remain unchanged. Use the same context and C ABI
 * transaction; no camera. Affine conversion may call script, propagate errors.
 * RU: При matrix=null перевести локальную affine target в пространственную позу.
 * Существующая поза неизменна. Тот же контекст и транзакция C ABI, без камеры.
 * Приведение affine может вызвать скрипт; ошибки передаются вызывающему. */
FVM_Result promote_spatial_transform(FVM_Object &target);


/* [GC:] EN: Query the source in relativeTo coordinates using the native C ABI.
 * Both receiver and args are rooted by the activation. Return a copied Matrix3D
 * or null for a wholly affine source; invalid arguments raise script errors.
 * RU: Запросить source в координатах relativeTo через C ABI. Активация удерживает
 * получателя и args. Вернуть копию Matrix3D либо null для чисто 2D-источника;
 * неверные аргументы дают исключение скрипта. */
FVM_Result call_spatial_transform(FVM_Object &source, const FVM_Value &name,
                                 size_t count, const FVM_Value *args, FVM_Value &out,
                                 unsigned int version);
}
#endif
