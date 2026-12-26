/* Copyright (c) 2026 bhgv
 * EN: Share the prepared local plane with native shape and viewport queries.
 * RU: Использовать подготовленную плоскость в запросах формы и области показа.
 */
/* [GC:] EN: Query the local plane only for a spatial ancestry. Preserve the
 * legacy path for a flat tree; a plane with no visible ray is a local miss,
 * not a failure of a descendant's independently transformed plane.
 * RU: Запросить локальную плоскость только при пространственных предках.
 * Сохранить прежний путь для 2D; отсутствие видимого луча — локальный
 * промах, а не отказ независимо преобразованной плоскости потомка. */
FVM_Result spatial_shape_point(FVM_Context *context, FVM_Object *clip, double x, double y,
                               bool &projected, bool &visible, double &lx, double &ly)
{
    projected = false;
    visible = true;
    FVM_Scene3DMatrix world;
    FVM_Scene3DCamera camera;
    const FVM_Result result = fvm_scene3d_clip_projection_state(context, clip, 1, &world, &camera);
    if (result == FVM_NOT_FOUND)
    {
        return FVM_OK;
    }
    if (result != FVM_OK)
    {
        return result;
    }
    projected = true;
    FVM_Scene3DPlane plane;
    visible = fvm_scene3d_plane_prepare(&world, &camera, &plane) == FVM_OK &&
        fvm_scene3d_plane_unproject(&plane, x, y, &lx, &ly) == FVM_OK;
    return FVM_OK;
}


/* EN: Test the existing half-open viewport in its own content pixels.
 * RU: Проверить прежнюю полуоткрытую область в её локальных пикселях. */
bool viewport_contains(const double rect[4], double x, double y)
{
    return x >= rect[0] && x < rect[0] + rect[2] &&
           y >= rect[1] && y < rect[1] + rect[3];
}


/* EN: Reuse the normal stroke policy for either world or local geometry.
 * RU: Повторно использовать прежнюю политику обводки для мировой или локальной геометрии. */
FVM_Result stroke_hit(FVM_Path *geometry, const FVM_Affine &world, double width, int even_odd,
                      FVM_StrokeCaps cap, unsigned join, double miter_limit, unsigned scale_mode,
                      unsigned pixel_hinting, double x, double y, int &hit)
{
    const double effective = stroke_width(width, world, scale_mode);
    if (width < 0)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Result result = FVM_OK;
    if (pixel_hinting && effective > 0)
    {
        result = hint_stroke(geometry, effective);
    }
    if (result == FVM_OK && effective > 0)
    {
        result = fvm_path_hit_test_style(geometry, x, y, effective, even_odd, &hit, cap, join, miter_limit);
    }
    return result;
}


