# Применение нативного растрового фильтра Pixel Bender

[English](README.md) · [Справочник API](../../../doc/FVM_PBJ_FILTER_RENDER_RGBA8.ru.md)

## Что показывает пример

Приложение может использовать C-сервис PBJ FlashVM без создания списка
отображения, объекта ShaderFilter или BitmapData. Пример компилирует
оригинальный шейдер из одной команды и фильтрует принадлежащий хосту RGBA
со знаковыми расширениями результата. Те же нижние сервисы текстуры, сетки и
преобразования используются в AVM2 ShaderFilter. Это пока не пример
присваивания фильтра объекту сцены.

## Сборка и запуск

Включить примеры встраивания FlashVM обычной сборкой и собрать цель
`flashvm_examples_embedding_pbj_filter_render_main`. Flex/ASC или графический
бэкенд не нужны. Для отдельной демонстрации C90 из каталога компонента
`flashVM`:

```sh
cc -std=c90 -Iinclude src/capi/pbj*.c \
    examples/embedding/pbj_filter_render/main.c -lm -o /tmp/pbj-filter-render
/tmp/pbj-filter-render
```

## Разбор

1. [main.c](main.c) задаёт оригинальные команды формата PBJ: версия 1,
   float2 `_OutCoord` в регистре 0, float4 выход в регистре 1, текстура с
   индексом 7 и ближайшая выборка в регистр 1.
2. [fvm_pbj_open](../../../doc/PBJ_RECORDS.ru.md) декодирует байты.
   [fvm_pbj_number_plan_create](../../../doc/PBJ_NUMBER_PLAN.ru.md) компилирует
   CPU-план с выборкой. Декодер немедленно освобождается.
3. Нативный источник — один пиксель RGBA. Цель имеет три пикселя и два
   байта заполнения, первоначально равных 42. Снимок из четырёх float и
   выход из двенадцати float дают всю промежуточную память.
4. Запрос указывает индекс текстуры источника 7 и смещение координат 0.
   Расширения слева/справа = 1 помещают исходный пиксель в x=1 назначения.
   За границами источника получается ноль. Установить transparent=1,
   сохраняя прямые RGB и альфу, и вызвать
   [fvm_pbj_filter_render_rgba8](../../../doc/FVM_PBJ_FILTER_RENDER_RGBA8.ru.md).
5. Освободить скомпилированный план, проверить статус и вывести цель.
   Буферы на стеке не требуют освобождения.

Ожидаемый вывод:

```text
0 0 0 0
23 45 67 255
0 0 0 0
padding: 42 42
```

Замените число ячеек выходного буфера с 12 на 11: вызов вернёт
[FVM_INVALID_ARGUMENT](../../../include/flashvm/flashvm.h#L47), программа завершится с кодом 2 без вывода.
Ошибка программы или декодера даёт 1. [Нативная регрессия](../../../tests/pbj_filter_render.c)
дополнительно проверяет пересекающиеся растры, выборку внешней текстуры
и отмену после всех отсчётов, кроме последнего. Для произвольных размеров
используйте [fvm_pbj_filter_extended_grid](../../../doc/FVM_PBJ_FILTER_EXTENDED_GRID.ru.md),
чтобы получить размеры и проверить арифметику до выделения массивов.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../../../include/flashvm/flashvm.h#L47) |
| `fvm_pbj_filter_extended_grid` | function | [include/flashvm/pbj_filter.h:95](../../../include/flashvm/pbj_filter.h#L95) |
| `fvm_pbj_filter_render_rgba8` | function | [include/flashvm/pbj_filter_render.h:60](../../../include/flashvm/pbj_filter_render.h#L60) |
| `fvm_pbj_number_plan_create` | function | [include/flashvm/pbj_number_plan.h:22](../../../include/flashvm/pbj_number_plan.h#L22) |
| `fvm_pbj_open` | function | [include/flashvm/pbj.h:70](../../../include/flashvm/pbj.h#L70) |
<!-- source-links:end -->
