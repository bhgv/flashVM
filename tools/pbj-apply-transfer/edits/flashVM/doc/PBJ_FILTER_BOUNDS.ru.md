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
