# fvm_pbj_number_grid_run_affine_range

[English](FVM_PBJ_NUMBER_GRID_RUN_AFFINE_RANGE.md) · [Руководство сетки](PBJ_GRID.ru.md) · [Туториал](../examples/embedding/pbj_affine_grid/README.ru.md)

Заголовок: [flashvm/pbj_number_plan.h](../include/flashvm/pbj_number_plan.h). Библиотека: flashvm; C90/C++98, с v0.2614.

Исполнить ограниченный непрерывный интервал той же полной построчной сетки, что и [fvm_pbj_number_grid_run](FVM_PBJ_NUMBER_GRID_RUN.ru.md). Координаты, смещения выхода и индексы опроса остаются абсолютными; переход интервала на следующую строку не меняет соглашение о координатах. Функция не хранит состояния между вызовами и не выделяет память. Хост может сохранять отдельный снимок и кооперативно исполнять разные задания.

Так можно сдвигать, отражать и вращать координаты без изменения существующей структуры сетки. [Прежний API](FVM_PBJ_NUMBER_GRID_RUN_RANGE.ru.md) использует тот же обход с нулевыми перекрёстными членами.

## Синтаксис

```c
FVM_Result fvm_pbj_number_grid_run_affine_range(const FVM_PbjFloatPlan *plan,
    const FVM_PbjFloatGrid *grid, double x_per_row, double y_per_column,
    const double *input, size_t input_count,
    size_t first, size_t count, FVM_PbjSampleFunction sample, void *sample_opaque,
    float *output, size_t output_count, FVM_PbjGridPoll poll, void *poll_opaque,
    size_t *completed);
```

## Параметры

- **plan:** обязательный заимствованный неизменяемый план; содержит точные арности float и signed32.
- **grid:** обязательное заимствованное описание полной сетки. Положительные ширина и высота в отсчётах; coordinate — маркер отсутствия координат либо индекс двух соседних float-ячеек. Начало и шаг заданы в координатах отсчётов, как у полной сетки.
- **x_per_row / y_per_column:** перекрёстные приращения в единицах шейдера за строку и столбец. Для абсолютных индексов столбца c и строки r используются x = origin_x + step_x*c + x_per_row*r и y = origin_y + step_y*r + y_per_column*c; результат округляется в binary32 после проверки диапазона. Нулевые перекрёстные члены сохраняют прежний порядок вычислений. При [FVM_PBJ_GRID_NO_COORDINATE](../include/flashvm/pbj_grid.h#L13) координаты и шаги игнорируются.
- **input / input_count:** заимствованный массив double-ячеек в порядке объявлений, точное число входов плана, NULL лишь при нуле. Снимок входов делается перед первым опросом *каждого* вызова. Сохраняйте исходные значения между вызовами одного задания; не полагайтесь на пересечение, если предыдущая порция изменила исходные данные.
- **first / count:** абсолютный индекс первого отсчёта с нуля и точное число отсчётов (не float-ячеек). Требования: first <= width * height, count <= width * height - first. При нулевом count не вызываются poll и sample.
- **sample / sample_opaque:** заимствованные функция выборки и состояние; функция обязательна при текстурах. См. [контракт семплера](PBJ_SAMPLE_PLAN.ru.md). Сохраняйте снимки текстур между вызовами.
- **output / output_count:** обязательный записываемый массив всей сетки, ровно width * height * арность выхода, с проверкой переполнения. Записываются только успешные отсчёты запрошенного интервала.
- **poll / poll_opaque:** необязательные синхронная функция учёта работы/отмены и заимствованное состояние. Перед отсчётом получает его абсолютный индекс и полное число отсчётов сетки. Не-OK немедленно останавливает вызов.
- **completed:** необязательный отдельный записываемый абсолютный индекс *следующего* отсчёта. Устанавливается в first перед вычислением и продвигается после каждой успешной записи. При структурной ошибке допуска не изменяется.

## Результаты и время жизни

[FVM_OK](../include/flashvm/flashvm.h#L44) означает завершение всех запрошенных отсчётов (в том числе пустого интервала). [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) отвергает неверную форму, количество, диапазон, банк координат или числовой вход. [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) отвергает отсутствие выборки у текстурного плана. [FVM_ERROR](../include/flashvm/flashvm.h#L45) означает ошибку чисел. Не-OK обеих функций обратного вызова передаётся наружу. При ошибке исполнения неудачный отсчёт и необработанные ячейки неизменны; вне интервала ячейки всегда неизменны. Для атомарной публикации всего изображения держите частный буфер и отбрасывайте его при отказе задания.

Нет вызовов хоста или AS, кроме переданных sample и poll, общих регистров или управляемых ссылок. Функция сама не переключает задания; вызывающий ограничивает count и возвращает управление планировщику. Параллельные вызовы допустимы при неизменных входах и отдельных выходах либо непересекающихся интервалах выхода и потокобезопасном состоянии callback. Не освобождайте план и заимствованные данные во время вызова. Для продолжения используется та же полная сетка и стабильные входы.

[Реализация](../src/capi/pbj_grid.c) · [Регрессия](../tests/pbj_grid.c) · [продолжение точного целого плана](../tests/pbj_number.c).

Для обратных проекций или областей выборки с маской используйте [C API отображаемых интервалов](FVM_PBJ_NUMBER_GRID_RUN_MAPPED_RANGE.ru.md); скрытые отсчёты продвигают интервал без исполнения PBJ и чтения текстур.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_PBJ_GRID_NO_COORDINATE` | macro / define | [include/flashvm/pbj_grid.h:13](../include/flashvm/pbj_grid.h#L13) |
| `fvm_pbj_number_grid_run` | function | [include/flashvm/pbj_number_plan.h:47](../include/flashvm/pbj_number_plan.h#L47) |
| `fvm_pbj_number_grid_run_affine_range` | function | [include/flashvm/pbj_number_plan.h:85](../include/flashvm/pbj_number_plan.h#L85) |
| `FVM_PbjFloatGrid` | struct | [include/flashvm/pbj_grid.h:21](../include/flashvm/pbj_grid.h#L21) |
| `FVM_PbjFloatPlan` | struct | [src/capi/pbj_float_private.h:116](../src/capi/pbj_float_private.h#L116) |
| `FVM_PbjGridPoll` | callback typedef | [include/flashvm/pbj_grid.h:39](../include/flashvm/pbj_grid.h#L39) |
| `FVM_PbjSampleFunction` | callback typedef | [include/flashvm/pbj_sample_plan.h:23](../include/flashvm/pbj_sample_plan.h#L23) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
