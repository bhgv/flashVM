/* Copyright (c) 2027 bhgv
 * EN: Compute local and inherited transforms, including viewport geometry.
 * RU: Рассчитать локальные и унаследованные преобразования с учётом видимой области.
 */


/* Compute and return identity. */
FVM_Affine identity()
{
    FVM_Affine m;

    /* Computation / Вычисление и обновление состояния. */
    m.xx = m.yy = 1;
    m.xy = m.yx = m.x0 = m.y0 = 0;
    return m;
}


/* Compute and return multiply. */
FVM_Affine multiply(const FVM_Affine &a, const FVM_Affine &b)
{
    FVM_Affine m;

    /* Computation / Вычисление и обновление состояния. */
    m.xx = a.xx * b.xx + a.xy * b.yx;
    m.xy = a.xx * b.xy + a.xy * b.yy;
    m.yx = a.yx * b.xx + a.yy * b.yx;
    m.yy = a.yx * b.xy + a.yy * b.yy;
    m.x0 = a.xx * b.x0 + a.xy * b.y0 + a.x0;
    m.y0 = a.yx * b.x0 + a.yy * b.y0 + a.y0;
    return m;
}


/* Compose one local affine transform while preserving an authored skew basis. */
FVM_Result local_matrix(FVM_Context *c, FVM_Object *o, FVM_Affine &out)
{
    double x = 0, y = 0, sx = 0, sy = 0, rotation = 0;
    FVM_Result r = numeric(c, o, "_x", x);
    if (r == FVM_OK)
    {
        r = numeric(c, o, "_y", y);
    }
    if (r == FVM_OK)
    {
        r = numeric(c, o, "_xscale", sx);
    }
    if (r == FVM_OK)
    {
        r = numeric(c, o, "_yscale", sy);
    }
    if (r == FVM_OK)
    {
        r = numeric(c, o, "_rotation", rotation);
    }
    if (r != FVM_OK)
    {
        return r;
    }
    FVM_Object *data = 0;
    r = state(o, data);
    if (r != FVM_OK)
    {
        return r;
    }
    double bx = 0, by = 1;
    if (data->properties.find("basis_x") != data->properties.end())
    {
        r = numeric(c, data, "basis_x", bx);
        if (r == FVM_OK)
        {
            r = numeric(c, data, "basis_y", by);
        }
        if (r != FVM_OK)
        {
            return r;
        }
    }
    if (rotation == 0 && bx == 0 && by == 1)
    {
        out = identity();
        out.xx = sx / 100;
        out.yy = sy / 100;
        out.x0 = x;
        out.y0 = y;
        return FVM_OK;
    }
    double radians =
        std::fmod(rotation, FVM_MOVIECLIP_DEGREES_PER_TURN) * std::acos(-1.0) / FVM_MOVIECLIP_DEGREES_PER_HALF_TURN;
    double cs = std::cos(radians), sn = std::sin(radians);
    out.xx = cs * sx / 100;
    out.yx = sn * sx / 100;
    out.xy = (cs * bx - sn * by) * sy / 100;
    out.yy = (sn * bx + cs * by) * sy / 100;
    out.x0 = x;
    out.y0 = y;
    return FVM_OK;
}


/* Compute a vector length without squaring extremely large or tiny components. */
double vector_length(double x, double y)
{
    x = std::fabs(x);
    y = std::fabs(y);
    if (x < y)
    {
        double temporary = x;
        x = y;
        y = temporary;
    }
    if (!x)
    {
        return 0;
    }
    double ratio = y / x;
    return x * std::sqrt(1 + ratio * ratio);
}


/* EN: Resolve width in the measurement space of world. One-axis modes use the
 * signed component of the transformed unit diagonal as in Flash Player 8.
 * RU: Вычислить толщину в координатах world. Одноосевые режимы используют
 * знаковую компоненту преобразованной единичной диагонали, как Flash Player 8. */
double stroke_width(double width, const FVM_Affine &world, unsigned scale_mode)
{
    if (!width)
    {
        return 1;
    }
    if (scale_mode == FVM_STROKE_SCALE_NONE)
    {
        return width;
    }
    if (scale_mode != FVM_STROKE_SCALE_NORMAL)
    {
        const double scale = scale_mode == FVM_STROKE_NO_HORIZONTAL_SCALE ?
            world.yx + world.yy : world.xx + world.xy;
        const double effective = width * scale;
        return width > 0 && effective < 1 ? 1 : effective;
    }
    const double scale = vector_length(world.xx, world.yx) / 2 + vector_length(world.xy, world.yy) / 2;
    return width * scale;
}


/* Update native display components from an affine matrix without losing reflection or shear. */
FVM_Result apply_matrix(FVM_Object *o, const FVM_Affine &matrix)
{
    const double components[] = {matrix.xx, matrix.yx, matrix.xy, matrix.yy, matrix.x0, matrix.y0};
    for (unsigned int i = 0; i < 6; ++i)
    {
        if (!(components[i] == components[i]) || std::fabs(components[i]) > DBL_MAX)
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    double sx = vector_length(matrix.xx, matrix.yx);
    double sy = vector_length(matrix.xy, matrix.yy);
    if (sx > DBL_MAX / 100 || sy > DBL_MAX / 100)
    {
        return FVM_INVALID_ARGUMENT;
    }
    double radians = sx ? std::atan2(matrix.yx, matrix.xx) : sy ? std::atan2(-matrix.xy, matrix.yy) : 0;
    double cs = std::cos(radians), sn = std::sin(radians);
    double bx = sy ? (cs * matrix.xy + sn * matrix.yy) / sy : 0;
    double by = sy ? (-sn * matrix.xy + cs * matrix.yy) / sy : 1;
    FVM_Object *data = 0;
    FVM_Result r = state(o, data);
    if (r != FVM_OK)
    {
        return r;
    }
    /* [GC:] Stage both maps before publishing, preserving all existing managed edges on failure. */
    fvm_detail::map<fvm_detail::string, FVM_Value> properties = o->properties;
    fvm_detail::map<fvm_detail::string, FVM_Value> private_state = data->properties;
    properties["_x"] = number(matrix.x0);
    properties["_y"] = number(matrix.y0);
    properties["_xscale"] = number(sx * 100);
    properties["_yscale"] = number(sy * 100);
    properties["_rotation"] = number(radians * FVM_MOVIECLIP_DEGREES_PER_HALF_TURN / std::acos(-1.0));
    private_state["basis_x"] = number(bx);
    private_state["basis_y"] = number(by);
    o->properties.swap(properties);
    data->properties.swap(private_state);
    fvm_pointer::geometry(*o);
    return FVM_OK;
}


#include "movieclip_viewport_geometry.inc"


/* Compose a clip's local transform with every ancestor, rejecting cyclic parent chains. */
FVM_Result matrix(FVM_Context *c, FVM_Object *o, FVM_Affine &out)
{
    out = identity();
    unsigned int levels = 0;
    while (o && levels++ < FVM_MOVIECLIP_MATRIX_MAX_ANCESTORS)
    {
        FVM_Affine local;
        FVM_Result r = visual_matrix(c, o, local);
        if (r != FVM_OK)
        {
            return r;
        }
        out = multiply(local, out);
        o = parent(o);
    }
    return o ? FVM_INVALID_ARGUMENT : FVM_OK;
}


/* Compute and return invert. */
bool invert(FVM_Affine &m)
{
    double d = m.xx * m.yy - m.xy * m.yx;
    if (d == 0 || d != d)
    {
        return false;
    }
    FVM_Affine old = m;

    /* Computation / Вычисление и обновление состояния. */
    m.xx = old.yy / d;
    m.xy = -old.xy / d;
    m.yx = -old.yx / d;
    m.yy = old.xx / d;
    m.x0 = -(m.xx * old.x0 + m.xy * old.y0);
    m.y0 = -(m.yx * old.x0 + m.yy * old.y0);
    return true;
}
