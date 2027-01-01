/* Copyright (c) 2027 bhgv
 * EN: Check live MovieClip prototype bindings before direct numeric Graphics calls.
 * RU: Проверять актуальные привязки прототипа MovieClip до прямого числового вызова Graphics.
 */
namespace fvm_pen
{


/* [GC:] EN: A foreign or rooted callback must retain the ordinary dispatch
 * path. Only the exact built-in function for name can be bypassed.
 * RU: Для чужой функции или функции с корнем нужен обычный вызов.
 * Обход возможен только для точного встроенного обработчика имени name. */
static bool original(const FVM_Object &prototype, const char *name, FVM_NativeFunction expected)
{
    const fvm_detail::map<fvm_detail::string, FVM_NativeEntry>::const_iterator entry =
        prototype.methods.find(name);
    return entry != prototype.methods.end() && entry->second.callback == expected &&
        !entry->second.root && !entry->second.collector_entry && !entry->second.userdata;
}


/* EN/RU: See movieclip_pen.hpp. / См. movieclip_pen.hpp. */
bool bound(const FVM_Object &clip, Operation op)
{
    const FVM_Object *p = clip.prototype;
    if (!p || p->owner != clip.owner)
    {
        return false;
    }
    switch (op)
    {
    case Move:
        return original(*p, "moveTo", move_to);
    case Line:
        return original(*p, "lineTo", line_to);
    case Quadratic:
        return original(*p, "curveTo", curve_to);
    case Cubic:
        return original(*p, "cubicCurveTo", cubic_curve_to);
    case Fill:
        return original(*p, "beginFill", fill);
    case EndFill:
        return original(*p, "endFill", end_fill);
    case Stroke: case NoStroke:
        return original(*p, "lineStyle", line_style);
    case Clear:
        return original(*p, "clear", clear);
    case Rectangle: case Circle: case Ellipse: case Rounded: case Corners:
        return original(*p, "moveTo", move_to) &&
            (op == Circle || op == Ellipse || original(*p, "lineTo", line_to)) &&
            (op == Rectangle || original(*p, "curveTo", curve_to));
    default:
        return false;
    }
}


/* [GC:] EN/RU: See movieclip_pen.hpp. / См. movieclip_pen.hpp. */
FVM_Result append(FVM_Object &data, FVM_Object &paths, Operation op, double x, double y,
                  double x1, double y1, double x2, double y2)
{
    const double values[] = {x, y, x1, y1, x2, y2};
    const int verb = op == Move ? FVM_PATH_MOVE : op == Line ? FVM_PATH_LINE :
        op == Quadratic ? FVM_PATH_QUADRATIC : FVM_PATH_CUBIC;
    return append_coordinates(data.owner, &data, &paths, verb, values);
}


/* [GC:] EN/RU: See movieclip_pen.hpp. / См. movieclip_pen.hpp. */
FVM_Result simple(FVM_Object &clip, Operation op, double a, double b, double c, double d, double e, double f)
{
    FVM_Object *data = 0;
    FVM_Result status = state(&clip, data);
    if (status != FVM_OK)
    {
        return status;
    }
    switch (op)
    {
    case Move: case Line: case Quadratic: case Cubic: case Clear:
    {
        FVM_Object *paths = 0;
        status = private_object(data, "paths", paths);
        if (status != FVM_OK)
        {
            return status;
        }
        if (op == Clear)
        {
            clear_drawing(data, paths);
            return FVM_OK;
        }
        return append(*data, *paths, op, a, b, c, d, e, f);
    }
    case Fill:
        fvm_movieclip_storage::set_solid_fill(*data, packed_rgb(a), b);
        return FVM_OK;
    case EndFill:
        fvm_movieclip_storage::end_current_fill(*data);
        return FVM_OK;
    case Stroke: case NoStroke:
    {
        FVM_LineStyle style;
        style.enabled = op == Stroke;
        if (style.enabled)
        {
            style.width = a;
            style.rgb = packed_rgb(b);
            style.alpha = c;
        }
        fvm_movieclip_line_style(*data, style);
        return FVM_OK;
    }
    default:
        return FVM_INVALID_ARGUMENT;
    }
}
}
