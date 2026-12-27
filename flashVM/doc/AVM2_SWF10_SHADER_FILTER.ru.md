# Геометрия ShaderFilter в SWF 10

[English](AVM2_SWF10_SHADER_FILTER.md) · [ShaderJob](AVM2_SWF10_SHADER_JOB.ru.md) · [C API](PBJ_FILTER_BOUNDS.ru.md) · [Туториал](../examples/actionscript/swf10_shader_filter/README.ru.md) · [Адаптер](../src/avm2/shader_filter.cpp)

`flash.filters.ShaderFilter` — управляемый нативный подкласс BitmapFilter, доступный с SWF 10. Конструктор принимает необязательную ссылку Shader (по умолчанию null). Записываемое поле shader сохраняет идентичность ссылки, а leftExtension, rightExtension, topExtension и bottomExtension — знаковые ячейки int, изначально нулевые. Наследуемый clone пока возвращает null, как в исторической реализации совместимости. Ссылки хранятся в управляемых ячейках объекта. При присваивании shader одновременно создаётся отдельный закрытый [снимок исполнения](../src/avm2/shader_snapshot.cpp): программа, массивы параметров, значения размеров и привязки входов. Изменение публичного Shader применяется только после повторного присваивания; содержимое удержанных объектов изображений снимается непосредственно при исполнении. Это отражает [описание Adobe ShaderFilter](https://www.3gpp2.org/cfdocs/htmldocs/ASDoc/flash/filters/ShaderFilter.html), включая внутреннюю копию при сохранении публичной ссылки. [Туториал](../examples/actionscript/swf10_shader_filter_snapshot/README.ru.md).

`BitmapData.generateFilterRect(sourceRect:Rectangle, filter:BitmapFilter):Rectangle` использует для ShaderFilter размер целого растра независимо от sourceRect. Для BitmapData 100 × 80 и расширений слева/сверху/справа/снизу 5/6/7/8 результат (-5,-6,112,94). Отрицательные расширения сохраняют знак. Конечная формула C намеренно избегает знакового wrap. Геометрия и clone согласуются с [независимой реализацией совместимости Ruffle](https://github.com/ruffle-rs/ruffle/blob/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/core/src/avm2/globals/flash/filters/ShaderFilter.as) и её [регрессией generateFilterRect](https://github.com/ruffle-rs/ruffle/blob/f6e1b2d7f1350948931688b242840338887be56a/tests/tests/swfs/avm2/bitmapdata_generatefilterrect/output.txt); это не исчерпывающее сравнение исторического Flash.

## Растровый профиль CPU

`BitmapData.applyFilter(source, sourceRect, destPoint, filter)` выполняет фильтр, когда sourceRect имеет нулевые x/y и конечные ширину/высоту (размеры прямоугольника игнорируются), расширения — знаковые числа пикселей, destPoint приводится к знаковому слову AS3, выход PBJ float3/4 и первая объявленная текстура имеет 4 канала. Первая объявленная текстура берётся из source вместо присвоенного ShaderInput, остальные — из текущих входов ShaderData. Внешние центры дают ноль. Снимки делаются до вычисления, поэтому разрешено фильтровать растр на месте. Общий [сервис сетки](../src/avm2/shader_grid.cpp) используется и для ShaderJob, и для ShaderFilter. Результат сдвигается и обрезается общей C-геометрией, пиксели назначения вне области сохраняются; RGBA проходит общую конверсию. Частичного результата при ошибке вычисления и бюджета нет. [Туториал](../examples/actionscript/swf10_shader_filter_apply/README.ru.md).

[C API расширенной сетки](FVM_PBJ_FILTER_EXTENDED_GRID.ru.md) планирует полный
локальный выход: первый центр равен (0.5 − leftExtension, 0.5 − topExtension),
исходное начало остаётся в destPoint, шаг отсчёта — один пиксель. Положительные
расширения увеличивают результат, отрицательные обрезают его. PBJ видит неизменный
снимок источника; за его границей применяется прежняя нулевая выборка.
Расширенная сетка вычисляется отдельно до отсечения и преобразования пикселей,
поэтому отсчёты вне назначения также расходуют работу и могут вызвать численный
отказ. Неположительный размер даёт пустой результат после проверки программы
и числа выходных каналов, без подготовки привязок текстур; непредставимая или
превышающая бюджет положительная сетка отклоняется без публикации пикселей.
Это явный конечный CPU-профиль FlashVM на основе [описанного назначения расширений](https://m.3gpp2.org/cfdocs/htmldocs/ASDoc/flash/filters/ShaderFilter.html),
а не измеренное совпадение исторического расположения расширений.

Пока явно отклоняются sourceRect с ненулевым origin и неконечные размеры. GPU/async, исторические сравнения альфы и сложных координат остаются открытыми. Поведение нулевого origin отражает наблюдение в [совместимой реализации](https://github.com/ruffle-rs/ruffle/blob/f6e1b2d7f1350948931688b242840338887be56a/core/src/avm2/globals/flash/display/bitmap_data.rs); ненулевой origin и аппаратные расхождения требуют отдельной исторической проверки.
[Аффинная сетка PBJ](FVM_PBJ_NUMBER_GRID_RUN_AFFINE_RANGE.ru.md) · [Удерживаемый Shader-стиль](AVM2_SWF10_GRAPHICS_SHADER_FILL.ru.md).

Снимки текстур и отсечённая публикация используют [прямой RGBA C API](FVM_PBJ_RGBA8_TEXTURE.ru.md) и [C API записи области](FVM_PBJ_FLOAT_RGBA8_REGION.ru.md). Эти функции не удерживают объектов VM, учитывают шаг строк и не изменяют цель при некорректной видимой ячейке. Это базовые операции независимого фильтра сцены.

[Нативный независимый слой PBJ](PBJ_SHADER_LAYER.ru.md) выполняет копии фильтров с несколькими текстурами над растровой записью. С 0.2621 setter DisplayObject.filters обращается к этому рендереру; порядок смешанных фильтров и независимый типизированный getter проверяет [туториал сцены](../examples/actionscript/swf10_shader_filter_layer/README.ru.md). Пустая или ошибочная программа и неподдержанные текстуры слоя отвергаются до замены списка. С 0.2623 setter снимает дополнительные ShaderInput при присваивании сцене; входы getter — независимые LE ByteArray. См. [туториал с несколькими текстурами](../examples/actionscript/swf10_shader_filter_layer_textures/README.ru.md). Текущий профиль и семантика getter описаны в [справке слоя](PBJ_SHADER_LAYER.ru.md).
