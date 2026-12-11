/* Copyright (c) 2026 bhgv
 * EN: Generic world-space picking for application-owned display lists.
 * RU: Общие запросы попадания в приложениях со своим списком отображения.
 */

/* EN: Read a borrowed world-space point; require finite coordinates.
 * RU: Получить мировую точку с конечными координатами. */
FVM_Result pick_point(FVM_Context *c, unsigned count, const FVM_Value *values, double &x, double &y)
{
    FVM_Result result = count == 2 ? args(c, count, values, 0, 0, x) : FVM_INVALID_ARGUMENT;
    if (result == FVM_OK)
    {
        result = args(c, count, values, 1, 0, y);
    }
    return result;
}

/* EN: Use a layout-owned local rectangle when it is available. The clip's
 * current transform still determines its screen position and scale.
 * RU: Использовать заданный компоновкой локальный прямоугольник. Положение
 * и масштаб на экране определяет текущая матрица клипа. */
static FVM_Result child_contains(FVM_Context *c, FVM_Object *child, double x, double y, bool &hit)
{
    const Properties::const_iterator width = child->properties.find("_hitWidth");
    const Properties::const_iterator height = child->properties.find("_hitHeight");
    if (width != child->properties.end() && width->second.type == FVM_VALUE_NUMBER &&
        height != child->properties.end() && height->second.type == FVM_VALUE_NUMBER &&
        width->second.number > 0 && width->second.number <= DBL_MAX &&
        height->second.number > 0 && height->second.number <= DBL_MAX)
    {
        const double w = width->second.number, h = height->second.number;
        FVM_Affine world;
        FVM_Result result = matrix(c, child, world);
        hit = false;
        if (result == FVM_OK && invert(world))
        {
            double local_x = world.xx * x + world.xy * y + world.x0;
            double local_y = world.yx * x + world.yy * y + world.y0;
            hit = local_x >= 0 && local_x < w && local_y >= 0 && local_y < h;
        }
        return result;
    }
    bool any = false;
    FVM_PathBounds extent;
    FVM_Result result = bounds(c, child, identity(), false, extent, any, 0);
    hit = result == FVM_OK && any && x >= extent.x_min && x < extent.x_max && y >= extent.y_min && y < extent.y_max;
    return result;
}


/* EN: Return the public depth of the frontmost visible MovieClip child whose bounds contain the point.
 * RU: Вернуть глубину переднего видимого дочернего MovieClip, содержащего мировую точку. */
FVM_Result pick_child_depth(FVM_Context *c, FVM_Object *clip, unsigned count, const FVM_Value *values,
    FVM_Value *out, void *)
{
    FVM_Object *data = 0, *children = 0;
    double x, y;
    FVM_Result result = state(clip, data);
    if (result == FVM_OK)
    {
        result = private_object(data, "children", children);
    }
    if (result == FVM_OK)
    {
        result = pick_point(c, count, values, x, y);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_NativeCallGuard guard(c);
    fvm_value_undefined(out);
    /* [GC:] Capture the same ordering as the painter, then test from the front.
     * Снять порядок отрисовки и проверить потомков начиная с переднего. */
    Slots snapshot = children->indexed;
    fvm_scene_order::Order order;
    for (Slots::const_iterator i = snapshot.begin(); i != snapshot.end(); ++i)
    {
        order.push_back(i->first);
    }
    FVM_ExecutionWorkScope work(c);
    result = fvm_scene_order::sort(*children, snapshot, order, work);
    if (result != FVM_OK)
    {
        return result;
    }
    for (size_t i = order.size(); i; --i)
    {
        const FVM_Value &value = snapshot.find(order[i - 1])->second;
        FVM_Object *child = value.type == FVM_VALUE_OBJECT ? value.object : 0;
        if (!child || static_art(child))
        {
            continue;
        }
        double visible;
        result = numeric(c, child, "_visible", visible);
        if (result != FVM_OK)
        {
            return result;
        }
        if (!visible)
        {
            continue;
        }
        bool hit;
        result = child_contains(c, child, x, y, hit);
        if (result != FVM_OK)
        {
            return result;
        }
        if (hit)
        {
            long depth;
            result = state(child, data);
            if (result == FVM_OK)
            {
                result = depth_field(data, depth);
            }
            if (result != FVM_OK)
            {
                return result;
            }
            *out = number(depth);
            return FVM_OK;
        }
    }
    return FVM_OK;
}


/* EN: Propose a scalar insertion point in the TextField at a supplied public depth.
 * RU: Предложить позицию вставки в TextField на заданной публичной глубине. */
FVM_Result pick_text_scalar(FVM_Context *c, FVM_Object *clip, unsigned count, const FVM_Value *values,
    FVM_Value *out, void *)
{
    if (count != 3)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_NativeCallGuard guard(c);
    FVM_Value field_value;
    FVM_Result result = at_depth(c, clip, 1, values, &field_value, 0);
    if (result != FVM_OK)
    {
        return result;
    }
    long scalar = -1;
    if (field_value.type == FVM_VALUE_OBJECT && field_value.object->resource_kind == FVM_RESOURCE_TEXT_FIELD)
    {
        double x, y, field_x, field_y;
        result = pick_point(c, 2, values + 1, x, y);
        if (result == FVM_OK)
        {
            result = numeric(c, field_value.object, "_x", field_x);
        }
        if (result == FVM_OK)
        {
            result = numeric(c, field_value.object, "_y", field_y);
        }
        FVM_Affine local;
        if (result == FVM_OK)
        {
            result = matrix(c, clip, local);
        }
        if (result != FVM_OK)
        {
            return result;
        }
        if (invert(local))
        {
            double local_x = x * local.xx + y * local.xy + local.x0;
            double local_y = x * local.yx + y * local.yy + local.y0;
            result = fvm_textfield_scalar_at(c, field_value.object, local_x - field_x, local_y - field_y, scalar);
        }
    }
    *out = number(scalar);
    return result;
}
