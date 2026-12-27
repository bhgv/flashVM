# fvm_pbj_filter_extended_grid

[English](FVM_PBJ_FILTER_EXTENDED_GRID.md) · [Описание](PBJ_FILTER_BOUNDS.ru.md) · [Туториал C](../examples/embedding/pbj_filter/README.ru.md)

Заголовок: [flashvm/pbj_filter.h](../include/flashvm/pbj_filter.h). Библиотека: flashvm; C90/C++98 с 0.2617.

Спланировать полную выходную область ShaderFilter целого растра со знаковыми
расширениями, без выделения пикселей и доступа к VM. Начало исходного растра
попадает в (x,y) назначения. Расширения увеличивают или сокращают область
относительно этого начала. Возвращаемая сетка описывает координаты центров
пикселей численного плана PBJ; поле clip выбирает видимое пересечение с назначением
без смещения начала выборки.

## Синтаксис

```c
FVM_Result fvm_pbj_filter_extended_grid(uint32_t source_width, uint32_t source_height,
    const FVM_PbjFilterExtensions *extensions, uint32_t dest_width, uint32_t dest_height,
    int32_t x, int32_t y, FVM_PbjFilterGrid *out);
```

| Аргумент | Назначение |
|---|---|
| source_width, source_height | Ненулевые размеры исходного растра, пиксели. |
| extensions | Обязательный заимствованный дескриптор; знаковые числа пикселей слева, сверху, справа, снизу. По умолчанию вызывающий задаёт нули, отрицательные значения обрезают. |
| dest_width, dest_height | Ненулевые размеры назначения, пиксели. |
| x, y | Знаковый сдвиг исходного начала, не расширенного прямоугольника, в пикселях. |
| out | Обязательный доступный для записи результат; без передачи владения. Не пересекается с входами. |

## Результат и ошибки

При [FVM_OK](../include/flashvm/flashvm.h#L44) origin_x = 0.5 − leftExtension, origin_y = 0.5 − topExtension.
Ширина = source_width + leftExtension + rightExtension;
высота = source_height + topExtension + bottomExtension.
В clip source_x/source_y — **индексы расширенной сетки**, dest_x/dest_y — индексы
самого назначения. Начало сетки в назначении равно (x − leftExtension, y − topExtension).
Используйте шаг в один пиксель; сохраняйте полное начало независимо от размера
видимого пересечения.

Нулевой или отрицательный размер даёт оба размера нуль и нулевые поля clip;
полностью невидимая положительная область сохраняет размеры сетки с нулевым clip.
Положительные размеры выше UINT32_MAX возвращают [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) (граница
представления); нулевые размеры источника/назначения или null — [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47).
При любой ошибке out неизменен. Промежуточная арифметика целых параметров точна в double,
включая сдвиги вне int32. Функция проверяет представимость, а не физическую память
или бюджет исполнения; вызывающий проверяет и резервирует их отдельно.

Без выделений, чтения пикселей, обратных вызовов, блокировок и GC.
Потокобезопасна с независимым выходом. Существующая операция [границ](PBJ_FILTER_BOUNDS.ru.md)
сохраняет отрицательные размеры для generateFilterRect, а планировщик растра
нормализует неположительную область в пустую сетку.

## Пример

Источник 10 × 8 с расширениями слева/сверху/справа/снизу 5/6/7/8 даёт
сетку 22 × 22 с первым центром (−4.5,−5.5). При назначении 8 × 6 и начале (2,1)
видимое окно начинается в сетке (3,5), в назначении (0,0), размер 8 × 6.
Вычислите [план выборки](PBJ_GRID.ru.md) для допущенных полных отсчётов,
а окно используйте для публикации только пикселей назначения в пересечении.

[Реализация](../src/capi/pbj_filter.c) · [Регрессия](../tests/pbj_filter.c) ·
[Адаптер BitmapData](AVM2_SWF10_SHADER_FILTER.ru.md). Это явный конечный CPU-профиль
FlashVM, а не заявление о побитовой исторической совместимости Player.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `fvm_pbj_filter_extended_grid` | function | [include/flashvm/pbj_filter.h:95](../include/flashvm/pbj_filter.h#L95) |
| `FVM_PbjFilterExtensions` | struct | [include/flashvm/pbj_filter.h:14](../include/flashvm/pbj_filter.h#L14) |
| `FVM_PbjFilterGrid` | struct | [include/flashvm/pbj_filter.h:73](../include/flashvm/pbj_filter.h#L73) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
