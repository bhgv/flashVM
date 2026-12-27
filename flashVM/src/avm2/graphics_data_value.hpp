/* Copyright (c) 2026 bhgv
 * EN: Sealed managed records for SWF 10 TrianglePath, SolidFill, BitmapFill, GradientFill and EndFill.
 * RU: Фиксированные управляемые записи SWF 10 TrianglePath, SolidFill, BitmapFill, GradientFill и EndFill.
 */
#ifndef FVM_AVM2_GRAPHICS_DATA_VALUE_HPP
#define FVM_AVM2_GRAPHICS_DATA_VALUE_HPP
#include "library_values.hpp"

namespace fvm_avm2
{
inline bool graphics_data_object(GlobalNative id)
{
    return id == NativeGraphicsShaderFill || (id >= NativeGraphicsPath && id <= NativeGraphicsEndFill) ||
        (id >= NativeGraphicsBitmapFill && id <= NativeGraphicsStroke);
}

inline bool graphics_data_record(GlobalNative id)
{
    return id == NativeGraphicsShaderFill || (id >= NativeGraphicsTrianglePath && id <= NativeGraphicsEndFill) ||
        (id >= NativeGraphicsBitmapFill && id <= NativeGraphicsStroke);
}

/* EN: Indices in the public GraphicsGradientFill constructor order.
 * RU: Индексы в открытом порядке аргументов GraphicsGradientFill. */
enum GradientField
{
    GradientKind,          /* EN: Type string. / RU: Тип градиента. */
    GradientColors,        /* EN: Color Array. / RU: Массив цветов. */
    GradientAlphas,        /* EN: Alpha Array. / RU: Массив прозрачности. */
    GradientRatios,        /* EN: Position Array. / RU: Массив позиций. */
    GradientMatrix,        /* EN: Affine Matrix. / RU: Аффинная Matrix. */
    GradientSpread,        /* EN: Spread selector. / RU: Режим повторения. */
    GradientInterpolation, /* EN: Color policy. / RU: Интерполяция цвета. */
    GradientFocal,         /* EN: Radial focus. / RU: Радиальный фокус. */
    GradientFieldCount     /* EN: Field count. / RU: Количество полей. */
};


/* EN: Indices in the public GraphicsStroke constructor order.
 * RU: Индексы в открытом порядке аргументов GraphicsStroke. */
enum StrokeField
{
    StrokeThickness, /* EN: Width. / RU: Толщина. */
    StrokeHinting,   /* EN: Pixel hint. / RU: Привязка к пикселям. */
    StrokeScale,     /* EN: Scale mode. / RU: Масштабирование. */
    StrokeCap,       /* EN: Cap. / RU: Торец. */
    StrokeJoin,      /* EN: Joint. / RU: Соединение. */
    StrokeMiter,     /* EN: Miter limit. / RU: Предел скоса. */
    StrokeFill,      /* EN: Live IGraphicsFill. / RU: Живая IGraphicsFill. */
    StrokeFieldCount
};


/* EN: Preserve the constructor slot used by earlier records; fields beyond
 * the first four continue after it. Index is the zero-based public field.
 * RU: Сохранить поле конструктора прежних записей; поля после первых
 * четырёх продолжаются за ним. index — номер открытого поля с нуля. */
inline unsigned long graphics_data_slot(size_t index)
{
    return static_cast<unsigned long>(LibraryFirst + index +
        (index >= LibraryFifth - LibraryFirst ? 1 : 0));
}

/* EN: Recognize declared fields; read/write managed references without copying.
 * RU: Распознать объявленные поля; читать/писать управляемые ссылки без копирования. */
bool graphics_data_property(GlobalNative id, const FVM_Value &name);
FVM_Result read_graphics_data_field(FVM_Object &record, GlobalNative id, const FVM_Value &name, FVM_Value &out);
FVM_Result write_graphics_data_field(FVM_Object &record, GlobalNative id, const FVM_Value &name, const FVM_Value &value);
}
#endif
