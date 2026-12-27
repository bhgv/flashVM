# SWF 10: Shader-стили удерживаемого Graphics

[English](AVM2_SWF10_GRAPHICS_SHADER_FILL.md) · [Туториал](../examples/actionscript/swf10_graphics_shader_fill/README.ru.md) · [C API](FVM_GRAPHICS_CLIP_SHADER_FILL.ru.md)

В отличие от [ShaderJob](AVM2_SWF10_SHADER_JOB.ru.md), записывающего прямоугольный
результат в цель, Shader-стиль участвует в существующем рендерере векторных
контуров. [ShaderFilter](AVM2_SWF10_SHADER_FILTER.ru.md) преобразует уже имеющееся
изображение; заливка или обводка задаёт цвет до учёта покрытия и композиции.

## Интерфейсы AS3

```actionscript
graphics.beginShaderFill(shader:Shader, matrix:Matrix = null):void
graphics.lineShaderStyle(shader:Shader, matrix:Matrix = null):void
new GraphicsShaderFill(shader:Shader = null, matrix:Matrix = null)
```

GraphicsShaderFill реализует IGraphicsData и IGraphicsFill. Типизированные
изменяемые свойства shader и matrix равны переданным ссылкам (по умолчанию null).
Создание и изменение записи не рисуют. Её можно включить в список
[Graphics.drawGraphicsData](FVM_GRAPHICS_CLIP_DRAW_DATA.ru.md) и использовать
как fill [GraphicsStroke](AVM2_SWF10_GRAPHICS_STROKE.ru.md). До lineShaderStyle
включите линию через lineStyle; вызов без активной линии не включает её.

Выход PBJ должен иметь RGB либо RGBA. Все привязки ShaderInput задаются заранее.
При успешном выборе копируются программа, значения параметров и идентичности
привязок текстур; последующие изменения полей Shader или матрицы не меняют
выбранный стиль старой геометрии. Изменения пикселей *удерживаемого* изображения
считываются при рисовании. Управляемый дескриптор сохраняет изображение даже
после исчезновения всех локальных переменных ActionScript. Null или несовместимый
активный Shader, вырожденная матрица, отсутствующие изображения и неверное число
каналов отклоняются (ArgumentError 2004 для неверных нативных аргументов,
обычные ошибки типизированного приведения AS3 для неверных типов,
IllegalOperationError для неподдерживаемых прямых планов).
Неверный пакет сохраняет прежнюю геометрию, позицию и стили.

## Координаты и растеризация

Matrix переводит пиксели шейдера в локальные пиксели клипа. CPU составляет её
с аффинным преобразованием клипа в цель. Для центра каждого пикселя применяется
обратное преобразование, получая _OutCoord. Перекрёстные шаги по строкам и столбцам
обрабатывает [fvm_pbj_number_grid_run_affine_range](FVM_PBJ_NUMBER_GRID_RUN_AFFINE_RANGE.ru.md).
Общий конечный исполнитель вычисляет RGB/RGBA, ограничивает и преобразует каналы,
затем обычный рендерер выборки контура учитывает покрытие, преобразование цвета
и композицию. Запись изображения хранит отдельные байты тайла, при повторном
воспроизведении управляемые ссылки не нужны.

## Поддержка и ограничения

- Профиль вызывающего SWF 10 и выше; SWF 9 не содержит класса и новых методов.
- Конечный CPU аффинный стиль в нативной растровой цели и BitmapData.draw.
  Размер цели до 4096 по каждой стороне, существующие пределы сетки, работы,
  резерва текстур. Заливка использует отсечённые границы контура с запасом
  в один пиксель; положительная толщина линии пока вычисляет всю цель до отсечения.
- Только нативные PBJ-операции, допущенные общим числовым планом. Явные UVT сеток
  и мировая перспективная проекция не поддерживаются; эти пути отклоняются
  вместо использования неверной UV или аффинной карты.
- GPU, цвет исходного Player в GPU, векторная печать/экспорт, предварительная
  проверка необязательного bitmap-кэша, полное историческое округление и точная
  совместимость размеров текстур остаются открытыми. Текстуры ByteArray/Vector
  проверяются текущим ShaderGrid по ёмкости, а не сертифицированным оракулом
  точной длины. Поведение живых пикселей проверено в FlashVM, но не сверено
  независимо с исходным Flash Player.

См. [регрессию из исходника](../examples/actionscript/swf10_graphics_shader_fill/GraphicsShaderFillMovie.as)
и [допуск SWF9](../tests/fixtures/avm2/swf9_spatial_gate/GraphicsShaderGateMovie.as).
Историческая справка API: [Graphics](https://doc.neolao.com/as3_langref/flash/display/Graphics.html).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_pbj_number_grid_run_affine_range` | function | [include/flashvm/pbj_number_plan.h:85](../include/flashvm/pbj_number_plan.h#L85) |
<!-- source-links:end -->
