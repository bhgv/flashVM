# C API границ фильтра PBJ

[English](PBJ_FILTER_BOUNDS.md) · [Заголовок](../include/flashvm/pbj_filter.h) · [Реализация](../src/capi/pbj_filter.c) · [Пример](../examples/embedding/pbj_filter/README.ru.md) · [Адаптер AS3](AVM2_SWF10_SHADER_FILTER.ru.md)

```c
FVM_Result fvm_pbj_filter_bounds(uint32_t width, uint32_t height,
    const FVM_PbjFilterExtensions *extensions, FVM_PbjFilterBounds *out);
```

Функция не зависит от VM, GC и бэкенда вывода. Передайте ненулевые размеры исходного растра и четыре знаковых расширения в порядке слева, сверху, справа, снизу. При успехе результат — прямоугольник относительно начала растра: x = −left, y = −top, width = width + left + right, height = height + top + bottom. Отрицательные размеры сохраняются. Арифметика double точна для всех аргументов uint32/int32, знаковое переполнение исключено. При неверных аргументах выход не изменяется.

Это геометрия, а не выделение памяти или фильтрация. Исторический wrap крайних значений ещё не проверен. Интерпретатор и нативный JIT вызывают единый адаптер AS3 и C-функцию. См. [тест](../tests/pbj_filter.c).

## Обрезка области результата

`fvm_pbj_filter_region(source_width, source_height, dest_width, dest_height, x, y, out)` вычисляет смещение окна источника и совпадающее начало назначения со знаковым сдвигом int32. Все измерения uint32; при непересечении возвращает нулевую область, при неверном размере/указателе оставляет out неизменным. Не обращается к пикселям. Вызывающий отвечает за выделение буферов и копирование строк.

Для применения фильтра используйте [fvm_pbj_filter_extended_grid](FVM_PBJ_FILTER_EXTENDED_GRID.ru.md), чтобы сохранить локальные координаты источника и получить видимое выходное окно.

См. [fvm_pbj_filter_render_rgba8](FVM_PBJ_FILTER_RENDER_RGBA8.ru.md) для полного исполнения нативного фильтра над RGBA с частными буферами.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_pbj_filter_bounds` | function | [include/flashvm/pbj_filter.h:40](../include/flashvm/pbj_filter.h#L40) |
| `fvm_pbj_filter_extended_grid` | function | [include/flashvm/pbj_filter.h:95](../include/flashvm/pbj_filter.h#L95) |
| `fvm_pbj_filter_region` | function | [include/flashvm/pbj_filter.h:64](../include/flashvm/pbj_filter.h#L64) |
| `fvm_pbj_filter_render_rgba8` | function | [include/flashvm/pbj_filter_render.h:60](../include/flashvm/pbj_filter_render.h#L60) |
| `FVM_PbjFilterBounds` | struct | [include/flashvm/pbj_filter.h:21](../include/flashvm/pbj_filter.h#L21) |
| `FVM_PbjFilterExtensions` | struct | [include/flashvm/pbj_filter.h:14](../include/flashvm/pbj_filter.h#L14) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
