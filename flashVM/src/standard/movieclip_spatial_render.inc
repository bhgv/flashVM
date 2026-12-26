/* Copyright (c) 2026 bhgv
 * EN: Shared perspective fill projection for surface and detached recording.
 * RU: Общая перспективная проекция заливок для поверхности и независимой записи.
 */


/* EN: Copy numeric state once per render node; no managed edges in this snapshot.
 * RU: Копировать числовое состояние один раз на узел; снимок без ссылок в кучу. */
struct SpatialRender
{
    FVM_Scene3DMatrix world;
    FVM_Scene3DCamera camera;
    FVM_Affine device;
    FVM_PathBounds viewport;
};


/* [GC:] EN: Snapshot normal Stage drawing or a retained BitmapData.draw
 * subtree. Basis ignores the root pose and supplies the post-projection
 * device matrix; absent spatial descendants retain the affine path.
 * RU: Снять состояние штатного вывода сцены или поддерева BitmapData.draw.
 * Basis исключает позу корня и задаёт матрицу после проекции; при отсутствии
 * пространственных потомков сохранить affine-путь. */
FVM_Result spatial_render_state(FVM_Context *context, FVM_Object *clip,
    FVM_RasterSurface *surface, const FVM_Affine *viewport, FVM_MovieRaster *recording,
    SpatialRender &out, bool &active, const SpatialDrawingBasis *basis)
{
    active = false;
    FVM_Result result = basis ? fvm_scene3d_clip_subtree_projection_state(context, clip,
        basis->root, 1, &out.world, &out.camera) :
        fvm_scene3d_clip_projection_state(context, clip, 1, &out.world, &out.camera);
    if (result == FVM_NOT_FOUND)
    {
        return FVM_OK;
    }
    if (result != FVM_OK)
    {
        return result;
    }
    unsigned int width = 0, height = 0;
    if (!fvm_movie_raster_extent(recording, width, height))
    {
        if (!surface)
        {
            return FVM_UNSUPPORTED;
        }
        width = surface->width;
        height = surface->height;
    }
    if (!width || !height)
    {
        return FVM_INVALID_ARGUMENT;
    }
    out.viewport.x_min = out.viewport.y_min = 0;
    out.viewport.x_max = width;
    out.viewport.y_max = height;
    out.device = basis ? basis->device : viewport ? *viewport : identity();
    active = true;
    return FVM_OK;
}


/* EN: Clip in device space, then feed the usual solid fill/coverage recorder.
 * Use a 1/8-pixel curve tolerance and a positive normalized depth threshold;
 * this is a bounded implementation policy, not a Flash eye-plane claim.
 * RU: Отсечь в координатах устройства, передать в обычную заливку/запись.
 * Допуск кривых 1/8 пикселя и положительный порог однородной глубины —
 * ограниченная политика реализации, не утверждение о near plane Flash. */
FVM_Result spatial_fill_path(const SpatialRender &projection, const FVM_Path *local, FVM_Path **out)
{
    return fvm_scene3d_project_fill_path_device(&projection.world, &projection.camera,
        &projection.device, local, &projection.viewport, 1e-6, 0.125,
        FVM_SCENE3D_PROJECTED_PATH_MAX_WORK, out);
}
