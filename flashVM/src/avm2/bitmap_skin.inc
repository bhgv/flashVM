/* Copyright (c) 2027 bhgv
 * [GC:] EN: Skin a private point buffer before constructing face normals.
 * RU: Деформировать частный буфер точек перед вычислением нормалей граней.
 */
namespace
{


struct SkinTransform
{
    double v[FVM_SKIN_FIELDS]; /* Row-major 3x3, bind XYZ, posed XYZ / Матрица по строкам и центры. */
};


/* EN: Keep the AS3 accumulation order. Reject invalid influences before indexing
 * the palette. The caller also checks the final radius, including NaN and overflow.
 * RU: Сохранить порядок сложений AS3. Проверить веса до обращения к матрицам.
 * Вызывающий код проверяет итоговый радиус, включая NaN и переполнение. */
bool skin_point(double *point, const double *links, unsigned long length,
    const fvm_detail::vector<SkinTransform> &palette)
{
    if (!length || length % 2)
    {
        return false;
    }
    double result[3] = {};
    double sum = 0;
    for (unsigned long i = 0; i < length; i += 2)
    {
        const double id = links[i];
        const double weight = links[i+1];
        if (!(id >= 0 && id < palette.size() && std::floor(id) == id && weight >= 0 && weight <= 1))
        {
            return false;
        }
        sum += weight;
        const double *m = palette[static_cast<size_t>(id)].v;
        const double x = point[0] - m[9], y = point[1] - m[10], z = point[2] - m[11];
        for (unsigned int j = 0; j < 3; ++j)
        {
            const double *row = m + 3*j;
            result[j] += (row[0]*x + row[1]*y + row[2]*z + m[12+j])*weight;
        }
    }
    std::copy(result, result+3, point);
    return sum >= 1 && sum <= FVM_SKIN_MAX_SUM;
}


/* EN: Validate a whole pose off to the side. Only the expanded vertex buffer
 * and its renderer ticket change. Camera indices stay valid across poses.
 * RU: Сначала проверить позу целиком. Заменить буфер углов и номер ревизии.
 * Индексы проекции остаются действительными для любой позы. */
FVM_Result apply_pose(FVM_Object &target, const fvm_detail::vector<SkinTransform> &palette,
    FVM_ExecutionWorkScope &work, FVM_Value &out)
{
    FVM_BitmapState *bitmap = fvm_bitmap_pixels(&target);
    if (!bitmap || bitmap->disposed || bitmap->deferred || bitmap->skin.bones != palette.size())
    {
        return FVM_OK;
    }
    const FvmBitmapSkin &skin = bitmap->skin;
    const FVM_Result status = work.step(4U*skin.points.size()+5U*skin.faces.size());
    if (status != FVM_OK)
    {
        return status;
    }
    fvm_detail::vector<FvmPreviewPoint> points(skin.points.size());
    for (size_t i = 0; i < skin.points.size(); ++i)
    {
        const FvmSkinPoint &p = skin.points[i];
        double *v = points[i].values;
        std::copy(p.rest, p.rest+3, v);
        if (!skin_point(v, p.links, p.length, palette) ||
            !(v[0]*v[0]+v[1]*v[1]+v[2]*v[2] <= FVM_PREVIEW_RADIUS*FVM_PREVIEW_RADIUS))
        {
            return FVM_OK;
        }
    }
    fvm_detail::vector<FvmPreviewVertex> vertices(skin.faces.size()*3U);
    for (size_t i = 0; i < skin.faces.size(); ++i)
    {
        const FvmSkinFace &face = skin.faces[i];
        fvm_preview_face(points.begin(), face.indices, face.rgb, vertices.begin()+3*i);
    }
    bitmap->preview_vertices.swap(vertices);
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
