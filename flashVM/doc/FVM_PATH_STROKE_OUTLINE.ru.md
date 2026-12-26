# C ABI локального покрытия обводки

[English](FVM_PATH_STROKE_OUTLINE.md) · [Урок C89](../examples/embedding/stroke_outline/README.ru.md) · [Урок AS3](../examples/actionscript/swf10_projective_stroke/README.ru.md)

[Объявление](../include/flashvm/stroke_outline.h) · [Реализация](../src/capi/stroke_outline.cpp) · [Тест](../tests/stroke_outline.cpp)

```c
FVM_Result fvm_path_stroke_outline(
    const FVM_Path *centerline, double width,
    unsigned start_cap, unsigned end_cap, unsigned join,
    double miter_limit, double tolerance, unsigned long max_work,
    FVM_Path **out);
```

Функция преобразует заимствованную локальную осевую линию в собственный набор замкнутых полигонов покрытия. Тела, торцы и внешние угловые соединения имеют одинаковый положительный обход. Заливать с правилом **nonzero** и нулевой толщиной; пересечения образуют единое покрытие, а не многократное смешивание отдельных примитивов. Прямые стыки используют прежнюю геометрию clipped miter. У замкнутых контуров нет торцов. Повторные и изолированные точки не создают тела.

| Параметр | Значение |
|---|---|
| centerline | Локальный путь move, line, quadratic, cubic, close. |
| width | Положительная толщина до 4096 локальных пикселей. Hairline не принимается. |
| start_cap, end_cap | 0 круглый, 1 плоский, 2 квадратный. |
| join | 0 круглый, 1 скошенный, 2 ограниченный miter. |
| miter_limit | Отношение в половинах толщины: от 1 до 255.99609375. |
| tolerance | От 0.000001 до 1 локального пикселя — допуск кривых/дуг. |
| max_work | От 1 до [FVM_PATH_STROKE_OUTLINE_MAX_WORK](../include/flashvm/stroke_outline.h#L30), учитывает команды, разбиение и выдачу. |
| out | Доступный для записи выходной указатель, владение при успехе у вызывающего. |

Операция независима от SDK растеризации и VM. При ошибке out неизменен: неверные селекторы/координаты — [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47), бюджет/глубина исчерпаны — [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48), отказ выделения — [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46). Пустой путь успешно возвращается. Координаты результата должны уложиться в прежние пределы [FVM_Path](../src/capi/path_c.cpp#L33).

## Пространственная отрисовка

Обводка normal положительной толщины без pixelHinting использует локальный допуск 1/32 пикселя и затем прежнее [отсечение устройства](FVM_SCENE3D_PROJECT_FILL_PATH_DEVICE.ru.md). Итоговые полигоны заливаются, а не обводятся, поэтому рёбра отсечения камерой/viewport не создают новых торцов или стыков. Solid, bitmap и gradient используют одинаковое покрытие; bitmap/gradient выполняют выборку через [обратную карту](FVM_PROJECTIVE_PAINT.ru.md). Независимая запись хранит проецируемую геометрию и копию стиля. Hit-тест normal продолжает использовать локальную геометрию.

Это ограниченное локальное приближение. Кривые разбиваются с round-стыками внутри кривой; сильный zoom или увеличение возле камеры могут показать допуск. Точное AA Adobe не заявляется. PixelHinting, одноосевые режимы scale mode, авторские линии тегов SWF и пространственный базис BitmapData.draw требуют отдельных проверок/работ.

Для экранного пера сначала применить [проекцию оси](FVM_SCENE3D_PROJECT_CENTERLINE_DEVICE.ru.md), затем развернуть проецированную цепочку. Этот путь используется для none и hairline без pixelHinting; ограничения по ссылке.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Path` | struct | [src/capi/path_c.cpp:33](../src/capi/path_c.cpp#L33) |
| `fvm_path_stroke_outline` | function | [include/flashvm/stroke_outline.h:48](../include/flashvm/stroke_outline.h#L48) |
| `FVM_PATH_STROKE_OUTLINE_MAX_WORK` | macro / define | [include/flashvm/stroke_outline.h:30](../include/flashvm/stroke_outline.h#L30) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
