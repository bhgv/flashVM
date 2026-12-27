/* Copyright (c) 2026 bhgv
 * [GC:] EN: Native paint data for the common retained Graphics C ABI.
 * RU: Нативные данные стилей для общего сохраняющего C ABI Graphics.
 */
#include "graphics_paint_data.hpp"
#include "../standard/shader_paint.hpp"
#include "graphics_gradient_data.hpp"
#include "../avm2/graphics_data_value.hpp"
#include "../avm2/matrix.hpp"
#include "../avm2/loader_state.hpp"
#include "../standard/bitmap_fill.hpp"
#include "../standard/line_style_state.hpp"
#include "../standard/line_style_constants.h"
#include "../standard/movieclip_storage.hpp"

namespace
{
using namespace fvm_avm2;


/* EN: Read raw solid paint. Number slots contain no user callbacks.
 * RU: Прочитать исходный сплошной стиль. Числовые слоты не вызывают скрипт. */
FVM_Result solid_values(FVM_Object &record, unsigned long &rgb, double &alpha_percent)
{
    const FVM_Value color = load_slot(&record, LibraryFirst);
    const FVM_Value alpha = load_slot(&record, LibrarySecond);
    if (color.type != FVM_VALUE_NUMBER || alpha.type != FVM_VALUE_NUMBER ||
        !(color.number >= 0 && color.number <= 4294967295.0))
    {
        return FVM_INVALID_ARGUMENT;
    }
    rgb = static_cast<unsigned long>(color.number) & 0xffffffUL;
    alpha_percent = alpha.number == alpha.number ? alpha.number * 100.0 : 0;
    return FVM_OK;
}
}


/* [GC:] EN: The same solid conversion is used for fills and strokes.
 * RU: Одинаковое преобразование сплошного цвета для заливок и обводок. */
FVM_Result fvm_graphics_batch_solid(FVM_Object &record, FVM_Object &data)
{
    unsigned long rgb;
    double alpha;
    const FVM_Result result = solid_values(record, rgb, alpha);
    if (result == FVM_OK)
    {
        fvm_movieclip_storage::set_solid_fill(data, rgb, alpha);
    }
    return result;
}


/* [GC:] EN: Snapshot matrix coefficients, but retain the live bitmap source.
 * RU: Копировать коэффициенты матрицы, удерживая живой bitmap. */
FVM_Result fvm_graphics_batch_bitmap(FVM_Context *context, FVM_Object &record,
    FVM_Object &data, bool stroke)
{
    using namespace fvm_avm2;
    const FVM_Value image = load_slot(&record, LibraryFirst);
    const FVM_Value matrix = load_slot(&record, LibrarySecond);
    const FVM_Value repeat = load_slot(&record, LibraryThird);
    const FVM_Value smooth = load_slot(&record, LibraryFourth);
    if ((image.type != FVM_VALUE_NULL && image.type != FVM_VALUE_OBJECT) ||
        repeat.type != FVM_VALUE_BOOLEAN || smooth.type != FVM_VALUE_BOOLEAN)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Affine transform = {1, 0, 0, 1, 0, 0};
    if (matrix.type != FVM_VALUE_NULL)
    {
        const FVM_Object *value = matrix_value(context, matrix);
        if (!value)
        {
            return FVM_INVALID_ARGUMENT;
        }
        transform = matrix_snapshot(*value);
    }
    return fvm_movieclip_bitmap_style(context, &data,
        image.type == FVM_VALUE_OBJECT ? image.object : 0,
        transform, repeat.boolean != 0, smooth.boolean != 0, stroke);
}


/* [GC:] EN/RU: See graphics_paint_data.hpp. / См. graphics_paint_data.hpp. */
FVM_Result fvm_graphics_batch_shader(FVM_Context *context, FVM_Object &record,
    FVM_Object &data, bool stroke)
{
    using namespace fvm_avm2;
    const FVM_Value shader = load_slot(&record, LibraryFirst);
    const FVM_Value matrix = load_slot(&record, LibrarySecond);
    FVM_Affine transform = {1, 0, 0, 1, 0, 0};
    if (matrix.type != FVM_VALUE_NULL)
    {
        const FVM_Object *value = matrix_value(context, matrix);
        if (!value)
        {
            return FVM_INVALID_ARGUMENT;
        }
        transform = matrix_snapshot(*value);
    }
    return fvm_movieclip_shader_style(context, &data, shader, transform, stroke);
}


/* [GC:] EN/RU: See graphics_paint_data.hpp. / См. graphics_paint_data.hpp. */
FVM_Result fvm_graphics_batch_stroke(FVM_Context *context, FVM_ExecutionWorkScope &work,
    FVM_Object &record, FVM_Object &data, size_t &remaining)
{
    using namespace fvm_avm2;
    const FVM_Value width = load_slot(&record, graphics_data_slot(StrokeThickness));
    const FVM_Value hint = load_slot(&record, graphics_data_slot(StrokeHinting));
    const FVM_Value miter = load_slot(&record, graphics_data_slot(StrokeMiter));
    const FVM_Value fill = load_slot(&record, graphics_data_slot(StrokeFill));
    if (width.type != FVM_VALUE_NUMBER || hint.type != FVM_VALUE_BOOLEAN ||
        miter.type != FVM_VALUE_NUMBER)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_LineStyle style;
    for (unsigned int i = StrokeScale; i <= StrokeJoin; ++i)
    {
        if (fvm_line_selector(FVM_LINE_STYLE_SCALE + i - StrokeScale,
                load_slot(&record, graphics_data_slot(i)), style) != FVM_OK)
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    const GlobalNative paint = library_value_id(context, fill);
    if (fill.type != FVM_VALUE_NULL && paint != NativeGraphicsSolidFill &&
        paint != NativeGraphicsGradientFill && paint != NativeGraphicsBitmapFill &&
        paint != NativeGraphicsEndFill && paint != NativeGraphicsShaderFill)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (fill.type != FVM_VALUE_NULL)
    {
        /* EN: Bound nested record processing with the same work budget.
         * RU: Ограничить обработку вложенной записи тем же бюджетом. */
        if (!remaining)
        {
            return FVM_OUT_OF_MEMORY;
        }
        const FVM_Result status = work.step();
        if (status != FVM_OK)
        {
            return status;
        }
        --remaining;
    }
    style.enabled = width.number == width.number &&
        fill.type != FVM_VALUE_NULL && paint != NativeGraphicsEndFill;
    style.width = style.enabled ? width.number : 0;
    style.hint = hint.boolean != 0;
    style.miter = miter.number == miter.number ? miter.number : FVM_STROKE_MITER_DEFAULT_LIMIT;
    if (style.enabled && paint == NativeGraphicsSolidFill)
    {
        const FVM_Result status = solid_values(*fill.object, style.rgb, style.alpha);
        if (status != FVM_OK)
        {
            return status;
        }
    }

    /* EN: The current pen change and any second descriptor are private until
     * the enclosing drawGraphicsData swaps the whole drawing-state map.
     * RU: Изменение пера и второй дескриптор остаются закрытыми до обмена
     * всей таблицы состояния в drawGraphicsData. */
    fvm_movieclip_line_style(data, style);
    if (style.enabled && paint == NativeGraphicsGradientFill)
    {
        return fvm_graphics_batch_gradient(context, work, *fill.object, data, remaining, true);
    }
    if (style.enabled && paint == NativeGraphicsShaderFill)
    {
        return fvm_graphics_batch_shader(context, *fill.object, data, true);
    }
    if (style.enabled && paint == NativeGraphicsBitmapFill)
    {
        return fvm_graphics_batch_bitmap(context, *fill.object, data, true);
    }
    return FVM_OK;
}
