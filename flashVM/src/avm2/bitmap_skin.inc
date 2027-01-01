/* Copyright (c) 2027 bhgv
 * [GC:] EN: Skin a private point buffer before constructing face normals.
 * RU: Деформировать частный буфер точек перед вычислением нормалей граней.
 */
namespace
{


/* EN: Publish either a bounded GPU palette or fully validated CPU corners.
 * RU: Опубликовать проверенные границы и матрицы GPU или полную сетку CPU. */
FVM_Result apply_pose(FVM_Object &target, const fvm_detail::vector<SkinTransform> &palette,
    FVM_ExecutionWorkScope &work, FVM_Value &out)
{
    FVM_BitmapState *bitmap = fvm_bitmap_pixels(&target);
    if (!bitmap || bitmap->disposed || bitmap->deferred || bitmap->skin.bones != palette.size())
    {
        return FVM_OK;
    }
    FvmBitmapSkin &skin = bitmap->skin;
    const FVM_Result status = work.step(4U*skin.points.size()+5U*skin.faces.size());
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_GraphicsDevice *device = target.owner->stage3d_host.mesh;
    const bool accelerate = (device && device->renderer.gles) || target.owner->stage3d_host.presentation;
    if (!(accelerate && defer_skin(skin,palette)) &&
        !fvm_materialize_skin(bitmap,palette))
    {
        return FVM_OK;
    }
    bitmap->preview_materialized = false;
    bitmap->preview_admission = 0;
    bitmap->preview_revision = target.owner->stage3d_host.next_preview_revision();
    fvm_value_boolean(&out, true);
    return FVM_OK;
}
}


/* [GC:] EN/RU: Contract/Договор — bitmap.hpp. */
FVM_Result BitmapOperation::model_row(const FVM_Value &array, unsigned long index, double *fields,
    unsigned long capacity, unsigned long &length)
{
    length = 0;
    Script &script = frame_.script_;
    FVM_Result result = script.work.step(capacity + 1);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_Value row;
    result = frame_.array_scan_element(array, index, row);
    if (result != FVM_OK || !plain_array(script.context, row))
    {
        return result == FVM_NOT_FOUND ? FVM_OK : result;
    }
    unsigned long count;
    result = frame_.array_scan_length(row, count);
    if (result != FVM_OK || count > capacity)
    {
        return result;
    }
    for (unsigned long j = 0; j < count; ++j)
    {
        FVM_Value value;
        result = frame_.array_scan_element(row, j, value);
        if (result != FVM_OK || value.type != FVM_VALUE_NUMBER ||
            !(std::fabs(value.number) <= DBL_MAX))
        {
            return result == FVM_NOT_FOUND ? FVM_OK : result;
        }
        fields[j] = value.number;
    }
    length = count;
    return FVM_OK;
}
