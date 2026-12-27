# fvm_pbj_number_grid_run_mapped_range

[English](FVM_PBJ_NUMBER_GRID_RUN_MAPPED_RANGE.md) · [Руководство сетки](PBJ_GRID.ru.md) · [Туториал](../examples/actionscript/swf10_shader_projective/README.ru.md)

Заголовок: [flashvm/pbj_number_plan.h](../include/flashvm/pbj_number_plan.h). Библиотека: flashvm; C90/C++98, с v0.2615.

Исполнить ограниченный непрерывный интервал той же полной построчной сетки, что и [fvm_pbj_number_grid_run](FVM_PBJ_NUMBER_GRID_RUN.ru.md). Координаты, смещения выхода и индексы опроса остаются абсолютными; переход интервала на следующую строку не меняет соглашение о координатах. Функция не хранит состояния между вызовами и не выделяет память. Хост может сохранять отдельный снимок и кооперативно исполнять разные задания.

Вместо аффинных шагов обязательное внешнее отображение может выполнять обратную перспективную проекцию либо иную область выборки с явным сокрытием точек. Управляемые ссылки не нужны. [Аффинная сетка](FVM_PBJ_NUMBER_GRID_RUN_AFFINE_RANGE.ru.md) — отдельный быстрый путь.

## Синтаксис

```c
FVM_Result fvm_pbj_number_grid_run_mapped_range(const FVM_PbjFloatPlan *plan,
    const FVM_PbjFloatGrid *grid, FVM_PbjGridCoordinateMap map, void *map_opaque,
    const double *input, size_t input_count,
    size_t first, size_t count, FVM_PbjSampleFunction sample, void *sample_opaque,
    float *output, size_t output_count, unsigned char *valid, size_t valid_count,
    FVM_PbjGridPoll poll, void *poll_opaque,
    size_t *completed);
```

## Параметры

- **plan:** обязательный заимствованный неизменяемый план; содержит точные арности float и signed32.
- **grid:** обязательное заимствованное описание полной сетки. Положительные ширина и высота в отсчётах; coordinate — маркер отсутствия координат либо индекс двух соседних float-ячеек. Начало и шаг в этом варианте игнорируются.
- **map / map_opaque:** обязательный синхронный callback координат и заимствованное состояние. Сигнатура [FVM_Result](../include/flashvm/flashvm.h#L42) (*)(void *, size_t column, size_t row, double *x, double *y). Абсолютные столбец/строка. [FVM_OK](../include/flashvm/flashvm.h#L44) передаёт конечные, представимые binary32 координаты при запросе; [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) фиксирует скрытый отсчёт (все float-каналы и маска нулевые) без PBJ/выборки. Иной результат останавливает. Вызывается после poll даже без координатных входов; исходные аффинные коэффициенты игнорируются.
- **input / input_count:** заимствованный массив double-ячеек в порядке объявлений, точное число входов плана, NULL лишь при нуле. Снимок входов делается перед первым опросом *каждого* вызова. Сохраняйте исходные значения между вызовами одного задания; не полагайтесь на пересечение, если предыдущая порция изменила исходные данные.
- **first / count:** абсолютный индекс первого отсчёта с нуля и точное число отсчётов (не float-ячеек). Требования: first <= width * height, count <= width * height - first. При нулевом count не вызываются poll и sample.
- **sample / sample_opaque:** заимствованные функция выборки и состояние; функция обязательна при текстурах. См. [контракт семплера](PBJ_SAMPLE_PLAN.ru.md). Сохраняйте снимки текстур между вызовами.
- **output / output_count:** обязательный записываемый массив всей сетки, ровно width * height * арность выхода, с проверкой переполнения. Записываются только успешные отсчёты запрошенного интервала.
- **valid / valid_count:** обязательная отдельная записываемая байтовая маска, ровно width*height. 1 при успешно вычисленном отсчёте, 0 при скрытом. Не перекрывать с выходом, входом, completed и остальными данными. Записываются только зафиксированные отсчёты.
- **poll / poll_opaque:** необязательные синхронная функция учёта работы/отмены и заимствованное состояние. Перед отсчётом получает его абсолютный индекс и полное число отсчётов сетки. Не-OK немедленно останавливает вызов.
- **completed:** необязательный отдельный записываемый абсолютный индекс *следующего* отсчёта. Устанавливается в first перед вычислением и продвигается после каждой успешной записи. При структурной ошибке допуска не изменяется.

## Результаты и время жизни

[FVM_OK](../include/flashvm/flashvm.h#L44) означает завершение всех запрошенных отсчётов (в том числе пустого интервала). [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) отвергает неверную форму, количество, диапазон, банк координат или числовой вход. [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) отвергает отсутствие выборки у текстурного плана. [FVM_ERROR](../include/flashvm/flashvm.h#L45) означает ошибку чисел. Не-OK функций обратного вызова передаётся наружу, кроме [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) от отображения координат. При ошибке исполнения неудачный отсчёт и необработанные ячейки неизменны; вне интервала ячейки всегда неизменны. Для атомарной публикации всего изображения держите частный буфер и отбрасывайте его при отказе задания.

Нет вызовов хоста или AS, кроме переданных map, sample и poll, общих регистров или управляемых ссылок. Функция сама не переключает задания; вызывающий ограничивает count и возвращает управление планировщику. Параллельные вызовы допустимы при неизменных входах и отдельных выходах либо непересекающихся интервалах выхода и потокобезопасном состоянии callback. Не освобождайте план и заимствованные данные во время вызова. Для продолжения используется та же полная сетка и стабильные входы и отображение.

[Реализация](../src/capi/pbj_grid.c) · [Регрессия](../tests/pbj_grid.c) · [продолжение точного целого плана](../tests/pbj_number.c).

Скрытые отсчёты считаются завершёнными и не обращаются к текстурной выборке. Успешный mapper сам выход не пишет; при отказе PBJ маска и выход неудачного отсчёта неизменны. Map и poll не должны менять plan, grid и заимствованные буферы.

[Исполняемый туториал C90](../examples/embedding/pbj_affine_grid/README.ru.md): повторное использование плана с рациональной картой и скрытым отсчётом.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `fvm_pbj_number_grid_run` | function | [include/flashvm/pbj_number_plan.h:47](../include/flashvm/pbj_number_plan.h#L47) |
| `fvm_pbj_number_grid_run_mapped_range` | function | [include/flashvm/pbj_number_plan.h:120](../include/flashvm/pbj_number_plan.h#L120) |
| `FVM_PbjFloatGrid` | struct | [include/flashvm/pbj_grid.h:21](../include/flashvm/pbj_grid.h#L21) |
| `FVM_PbjFloatPlan` | struct | [src/capi/pbj_float_private.h:116](../src/capi/pbj_float_private.h#L116) |
| `FVM_PbjGridCoordinateMap` | callback typedef | [include/flashvm/pbj_number_plan.h:101](../include/flashvm/pbj_number_plan.h#L101) |
| `FVM_PbjGridPoll` | callback typedef | [include/flashvm/pbj_grid.h:39](../include/flashvm/pbj_grid.h#L39) |
| `FVM_PbjSampleFunction` | callback typedef | [include/flashvm/pbj_sample_plan.h:23](../include/flashvm/pbj_sample_plan.h#L23) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
