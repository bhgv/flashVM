# Объекты графических данных SWF 10 и интерфейсы-маркеры

[English](AVM2_SWF10_GRAPHICS_DATA.md) · [Исполняемый урок AS3](../examples/actionscript/swf10_graphics_data/README.ru.md) · [GraphicsPath](AVM2_SWF10_GRAPHICS_PATH_OBJECT.ru.md) · [Graphics.drawTriangles](AVM2_GRAPHICS_DRAWTRIANGLES.ru.md)

## Доступные записи

| Класс | Поля конструктора и значения по умолчанию | Нативные интерфейсы-маркеры |
|---|---|---|
| GraphicsPath | commands=null, data=null, winding="evenOdd" | IGraphicsData, IGraphicsPath |
| GraphicsTrianglePath | vertices=null, indices=null, uvtData=null, culling="none" | IGraphicsData, IGraphicsPath |
| GraphicsSolidFill | color:uint=0, alpha:Number=1 | IGraphicsData, IGraphicsFill |
| [GraphicsBitmapFill](AVM2_SWF10_GRAPHICS_BITMAP_FILL.ru.md) | bitmapData=null, matrix=null, repeat=true, smooth=false | IGraphicsData, IGraphicsFill |
| [GraphicsGradientFill](AVM2_SWF10_GRAPHICS_GRADIENT_FILL.ru.md) | type="linear", colors/alphas/ratios/matrix=null, spread="pad", interpolation="rgb", focal=0 | IGraphicsData, IGraphicsFill |
| [GraphicsShaderFill](AVM2_SWF10_GRAPHICS_SHADER_FILL.ru.md) | shader=null, matrix=null | IGraphicsData, IGraphicsFill |
| [GraphicsStroke](AVM2_SWF10_GRAPHICS_STROKE.ru.md) | thickness=NaN, pixelHinting=false, scaleMode="normal", caps="none", joints="round", miterLimit=3, fill=null | IGraphicsData, IGraphicsStroke |
| GraphicsEndFill | без аргументов | IGraphicsData, IGraphicsFill |

Нативный GraphicsTrianglePath удерживает точные векторы Number/int/Number; при создании и редактировании не происходит неявного копирования mesh или рисования. Setter culling допускает none, positive, negative; неверный селектор поднимает ArgumentError 2008 (политика проверки FlashVM). SolidFill приводит color к uint, alpha к Number. Маркер завершения заливки не содержит операндов рисования.

[Реестр нативных классов](../src/avm2/native_library_table.inc) сохраняет стабильные ID токенов. [Общая реализация записей](../src/avm2/graphics_data_value.cpp) приводит поля конструктора до выделения, удерживает управляемые связи и обновляет только выбранное типизированное поле при успешной записи. Рендер остаётся на существующих проверяемых C ABI через [Graphics.drawPath](AVM2_GRAPHICS_DRAWPATH.ru.md) и [Graphics.drawTriangles](AVM2_GRAPHICS_DRAWTRIANGLES.ru.md); дубликата декодера mesh нет.

## Типизированные векторы маркеров

- `Vector.<IGraphicsData>` принимает восемь перечисленных нативных записей.
- `Vector.<IGraphicsPath>` принимает GraphicsPath и GraphicsTrianglePath.
- `Vector.<IGraphicsFill>` принимает GraphicsSolidFill, GraphicsBitmapFill, GraphicsGradientFill, GraphicsShaderFill и GraphicsEndFill.
- `Vector.<IGraphicsStroke>` принимает GraphicsStroke.

У всех четырёх точные отдельные идентичности классов; ссылочные элементы инициализируются null, несовместимые значения отклоняются. [Таблица специализаций](../src/avm2/vector_types.cpp) обслуживает статический TypeName и динамический applytype; общая реализация векторов обслуживает также приведение, GC, fixed и операции над последовательностями.

Данный этап реализует интерфейсы только для допущенных нативных классов. Авторские реализации маркеров, типизированные псевдонимы AMF3, обмен записями графики между worker, остальные записи заливок/линий, readGraphicsData и смешанные Loader пока не сертифицированы. SWF 9 исключает эти нативные имена; воспроизведение SWF 13 не включено.

[Ролик SWF 10](../tests/fixtures/avm2/graphics_data_objects/GraphicsDataObjectsMovie.as) · [Ворота SWF 9](../tests/fixtures/avm2/graphics_data_gate/GraphicsDataGateMovie.as).

[Тест позднего кадра после GC](../tests/fixtures/avm2/graphics_data_gc/GraphicsDataGCMovie.as) удерживает весь список полем документа; записи и их внутренние векторы должны пережить сборку хоста.

[Graphics.drawGraphicsData](FVM_GRAPHICS_CLIP_DRAW_DATA.ru.md) принимает все восемь нативных записей в ограниченном транзакционном списке.
