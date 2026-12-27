# Туториал AS3: удерживаемые Shader-заливки и обводки

[English](README.md) · [Исходник](GraphicsShaderFillMovie.as) · [Справка](../../../doc/AVM2_SWF10_GRAPHICS_SHADER_FILL.ru.md)

Ролик формирует инструкции PBJ из ActionScript, рисует нативные контуры
и читает реальные пиксели через BitmapData. В отличие от ShaderJob, шейдер
служит только краской; геометрия определяет покрытие. Соберите растровый
профиль с JIT и подготовьте закреплённый ASC как в [туториале геометрии](../swf10_geometry/README.ru.md).

Из корня репозитория:

```sh
cmake --build build-r04 --target flashvm_tests_avm2_timeline
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_timeline --ticks 2 --swf-version 10 flashVM/examples/actionscript/swf10_graphics_shader_fill/GraphicsShaderFillMovie.as
```

Runner компилирует с оптимизацией ASC и без неё, проверяет каждый SWF
через интерпретатор и нативный JIT. Второй такт проверяет удержание через
сборку мусора. Бинарные SWF и PBJ в Git не добавляются.

## Порядок действий

1. Создать координатную программу с float2 _OutCoord и выходом RGB.
   Цвет зависит от x/y и параметра синего. Единичная и транспонирующая Matrix
   позволяют различить шаги по столбцам и строкам.
2. Выбрать beginShaderFill, нарисовать прямоугольник, завершить endFill.
   BitmapData.draw вычисляет покрытые пиксели цели. Второе рисование добавляет
   неединичный мировой масштаб. Вне прямоугольника пиксель прозрачен.
3. Создать GraphicsShaderFill, GraphicsPath, GraphicsEndFill в типизированном
   векторе. Проверить идентичности ссылок записи, затем опубликовать пакет.
   Изменение исходных параметров/матрицы не меняет старый стиль. Проверить
   вырожденную матрицу, одноканальный выход и явный UVT; отказ сохраняет
   прежнюю геометрию и стиль.
4. Использовать lineStyle и lineShaderStyle, а также GraphicsStroke с Shader
   в fill. Сравнить покрытые и непокрытые пиксели. Заменить стиль сплошной
   краской; неверный пакет не должен её менять.
5. Вторая программа читает BitmapData 2 × 2 через ShaderInput.
   Перепривязать исходный Shader к другому изображению, изменить пиксель
   в старом. Удерживаемый стиль читает прежнее изображение с новым пикселем,
   в том числе после GC. Отсутствующий вход отклоняется до публикации.

[Полный ожидаемый trace](GraphicsShaderFillMovie.trace.txt).
Основные строки: `transpose ff206040 ff602040 0`, `stroke ff9f6080 0`,
`image ffff0000 ff00ff00`, `gc ffff0000 ff00ff00`.
Это значения ARGB, а не внешний оракул исходного исторического Player.

| API | Назначение |
|---|---|
| [GraphicsShaderFill, beginShaderFill, lineShaderStyle](../../../doc/AVM2_SWF10_GRAPHICS_SHADER_FILL.ru.md) | Снять конечную CPU-краску; живые ссылки записи сами не рисуют. |
| [GraphicsStroke](../../../doc/AVM2_SWF10_GRAPHICS_STROKE.ru.md) | Переиспользуемая геометрия и стиль линии. |
| [Graphics.drawGraphicsData](../../../doc/FVM_GRAPHICS_CLIP_DRAW_DATA.ru.md) | Транзакционный упорядоченный список. |
| [Входы ShaderJob и план](../../../doc/AVM2_SWF10_SHADER_JOB.ru.md) | Текстуры и параметры. |
| [C API аффинной сетки](../../../doc/FVM_PBJ_NUMBER_GRID_RUN_AFFINE_RANGE.ru.md) | Общее преобразование координат отсчётов цель→шейдер. |

Управляемые записи вручную освобождать не нужно; вызывайте BitmapData.dispose,
только когда удерживаемой краске больше не нужны эти пиксели. GPU, перспектива
и явные UVT для Shader-рисования вне профиля.
