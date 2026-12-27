# flash.display.GraphicsStroke (SWF 10)

[English](AVM2_SWF10_GRAPHICS_STROKE.md) · [Урок](../examples/actionscript/swf10_graphics_stroke/README.ru.md) · [Graphics data](AVM2_SWF10_GRAPHICS_DATA.ru.md) · [C ABI пакета](FVM_GRAPHICS_CLIP_DRAW_DATA.ru.md)

Фиксированная редактируемая запись обводки реализует IGraphicsStroke и IGraphicsData, но не IGraphicsFill. Скрипт может подготовить стиль линии и геометрию, затем передать список в Graphics.drawGraphicsData. Вложенная fill задаёт цвет и текстуру внутри линии, не меняет отдельную текущую заливку фигуры.

## Сигнатура и поля

```actionscript
new GraphicsStroke(thickness:Number = NaN, pixelHinting:Boolean = false,
    scaleMode:String = "normal", caps:String = "none", joints:String = "round",
    miterLimit:Number = 3, fill:IGraphicsFill = null);
```

| Поле | По умолчанию и поддерживаемая семантика |
|---|---|
| thickness | NaN отключает обводку. Другие Number при рисовании ограничены 0–255 локальных пикселей; 0 — существующая тонкая линия. |
| pixelHinting | false; true включает привязку к пикселям существующего растра. |
| scaleMode | normal, none, horizontal или vertical, как у lineStyle. |
| caps | none (плоский торец), round или square; оба торца одинаковы. |
| joints | round, bevel или miter. |
| miterLimit | 3; предел miter ограничивается [1,255]. NaN использует значение по умолчанию. |
| fill | Null, GraphicsSolidFill, GraphicsGradientFill, GraphicsBitmapFill или GraphicsEndFill; удерживается исходная управляемая ссылка. |

Все семь полей доступны для чтения и записи без рисования. Неверный селектор вызывает ArgumentError 2008 (политика FlashVM); несовместимый тип не проходит приведение. FlashVM также допускает отсутствующий thickness как NaN. Интерфейс ActionScript сверялся с [открытой справкой AIR SDK](https://airsdk.dev/reference/actionscript/3.0/flash/display/GraphicsStroke.html).

## Рисование и срок жизни

Передайте Vector.<IGraphicsData> со stroke, затем GraphicsPath или GraphicsTrianglePath. Null fill, GraphicsEndFill или NaN thickness отключают обводку (политика FlashVM). RGB и alpha, точки/матрица градиента и матрица/флаги bitmap копируются в сохраняемый стиль при рисовании; источник пикселей bitmap остаётся живым. Изменение записи не меняет прежние пути. Текущая заливка фигуры не меняется.

Декодирование записи и вложенной заливки не вызывает callback, требует нативных объектов одного контекста и использует общий бюджет пакета. Неверная вложенная заливка, ошибка памяти или исчерпание работы откатывает весь пакет вместе с предыдущими путями и обводками. Один [модуль публикации стиля линии](../src/standard/line_style_state.cpp) обслуживает AS1/AS2 lineStyle, AS3 lineStyle и GraphicsStroke. [Градиентная](AVM2_SWF10_GRAPHICS_GRADIENT_FILL.ru.md) и [bitmap](AVM2_SWF10_GRAPHICS_BITMAP_FILL.ru.md) обводки используют общие дескрипторы стиля заливки, но независимые поля пера. Новый стиль заменяет только текущий bitmap/gradient, не уже нарисованные контуры.

[Graphics.lineBitmapStyle](AVM2_GRAPHICS_LINEBITMAPSTYLE.ru.md) применяет тот же нативный издатель bitmap-стиля напрямую через обычное перо.

## Реализация и ограничения

[Конструктор/таблица полей](../src/avm2/graphics_data_value.cpp) · [Интерфейсы](../src/avm2/native_library.cpp) · [Декодирование вложенной записи](../src/capi/graphics_paint_data.cpp) · [Диспетчер AS3](../src/avm2/graphics.cpp) · [Headless-регрессия](../tests/avm2_graphics_stroke_data.cpp) · [Пиксельная регрессия](../tests/avm2_graphics_stroke_data_render.cpp).

Произвольные реализации IGraphicsStroke/IGraphicsFill, произвольные специализации Vector, readGraphicsData, точная растеризация физического Flash Player и экранозависимые перспективные режимы не сертифицированы. [Обводки normal положительной ширины](FVM_PATH_STROKE_OUTLINE.ru.md) используют проекцию локального покрытия и обратную выборку. Допуск SWF 13 и Stage3D остаются открытыми.
[Аффинная сетка PBJ](FVM_PBJ_NUMBER_GRID_RUN_AFFINE_RANGE.ru.md) · [Удерживаемый Shader-стиль](AVM2_SWF10_GRAPHICS_SHADER_FILL.ru.md).
