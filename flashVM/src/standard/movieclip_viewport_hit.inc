/* Copyright (c) 2026 bhgv
 * EN: Clip point admission to the same viewport used for rendering.
 * RU: Ограничить попадание той же областью, которая участвует в отрисовке.
 */


/* [GC:] EN: Test a world point against the half-open rectangle in content coordinates.
 * RU: Проверить мировую точку по полуоткрытому прямоугольнику в координатах содержимого. */
FVM_Result fvm_movieclip_viewport_hit(FVM_Context *context, FVM_Object *clip, FVM_Object *data, double x, double y, bool &inside, bool spatial)
{
    inside = true;
    double rect[4];
    if (!fvm_movieclip_viewport::rectangle(*data, rect))
    {
        return FVM_OK;
    }
    if (spatial)
    {
        bool projected = false, visible = false;
        double lx = x, ly = y;
        const FVM_Result result = spatial_shape_point(context, clip, x, y, projected, visible, lx, ly);
        if (result != FVM_OK || projected)
        {
            inside = result == FVM_OK && visible && viewport_contains(rect, lx, ly);
            return result;
        }
    }
    FVM_Affine world;
    const FVM_Result result = matrix(context, clip, world);
    inside = false;
    if (result == FVM_OK && invert(world))
    {
        const double local_x = world.xx * x + world.xy * y + world.x0;
        const double local_y = world.yx * x + world.yy * y + world.y0;
        inside = local_x >= rect[0] && local_x < rect[0] + rect[2] &&
                 local_y >= rect[1] && local_y < rect[1] + rect[3];
    }
    return result;
}
