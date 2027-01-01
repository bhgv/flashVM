/* Copyright (c) 2027 bhgv
 * EN: Shared AS3 drawing method table, arity, availability and numeric targets.
 * RU: Общая таблица методов рисования AS3, аргументов, версий и числовых операций.
 */


/* EN: Describe a pen method's argument range and dispatch.
 * RU: Описать диапазон параметров и вызов метода пера. */
struct PenMethod
{
    const char *name;        /* Public AS3 and legacy name. */
    unsigned int minimum;  /* Required argument count. */
    unsigned int maximum;  /* Formal argument count. */
    fvm_pen::Operation op;    /* Direct numeric implementation, or None. */
    bool composite;        /* Emits a native path with several commands. */
    unsigned int swf_version; /* EN: Minimum container. / RU: Минимальная версия. */
};

const PenMethod Methods[] = { /* Shared signature and minimum SWF version. */
    {"clear", 0, 0, fvm_pen::Clear, false, 9},
    {"beginFill", 1, 2, fvm_pen::Fill, false, 9},
    {"endFill", 0, 0, fvm_pen::EndFill, false, 9},
    {"lineStyle", 0, 8, fvm_pen::Stroke, false, 9},
    {"moveTo", 2, 2, fvm_pen::Move, false, 9},
    {"lineTo", 2, 2, fvm_pen::Line, false, 9},
    {"curveTo", 4, 4, fvm_pen::Quadratic, false, 9},
    {"drawRect", 4, 4, fvm_pen::Rectangle, true, 9},
    {"drawCircle", 3, 3, fvm_pen::Circle, true, 9},
    {"drawEllipse", 4, 4, fvm_pen::Ellipse, true, 9},
    {"drawRoundRect", 5, 6, fvm_pen::Rounded, true, 9},
    {"drawRoundRectComplex", 8, 8, fvm_pen::Corners, true, 9},
    {"beginGradientFill", 4, 8, fvm_pen::None, false, 9},
    {"lineGradientStyle", 4, 8, fvm_pen::None, false, 9},
    {"beginBitmapFill", 1, 4, fvm_pen::None, false, 9},
    {"beginShaderFill", 1, 2, fvm_pen::None, false, 10},
    {"lineShaderStyle", 1, 2, fvm_pen::None, false, 10},
    {"lineBitmapStyle", 1, 4, fvm_pen::None, false, 10},
    {"drawPath", 2, 3, fvm_pen::None, false, 10},
    {"drawTriangles", 1, 4, fvm_pen::None, false, 10},
    {"drawGraphicsData", 1, 1, fvm_pen::None, false, 10},
    {"cubicCurveTo", 6, 6, fvm_pen::Cubic, false, 13}
};
