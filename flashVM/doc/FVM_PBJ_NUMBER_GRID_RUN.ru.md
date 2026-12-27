# fvm_pbj_number_grid_run

[English](FVM_PBJ_NUMBER_GRID_RUN.md) · [Руководство](PBJ_NUMBER_PLAN.ru.md) · [Туториал](../examples/embedding/pbj_number/README.ru.md)

Заголовок: [flashvm/pbj_number_plan.h](../include/flashvm/pbj_number_plan.h).

Обойти сетку по строкам по тому же плану. Скопировать входы до опроса, при необходимости заменить две float-ячейки координатами; публиковать лишь целые отсчёты. Действуют прежние контракты ёмкости, опроса и выборки.

[Исходник](../src/capi/pbj_grid.c).

## Синтаксис и параметры

```c
FVM_Result fvm_pbj_number_grid_run(const FVM_PbjFloatPlan *plan,
    const FVM_PbjFloatGrid *grid, const double *input, size_t input_count,
    FVM_PbjSampleFunction sample, void *sample_opaque, float *output,
    size_t output_count, FVM_PbjGridPoll poll, void *poll_opaque, size_t *completed);
```

- **plan / grid:** заимствованные действующий неизменяемый план и описание сетки. Ширина/высота — положительное число отсчётов; coordinate — [FVM_PBJ_GRID_NO_COORDINATE](../include/flashvm/pbj_grid.h#L13) или индекс двух соседних ячеек **float-банка**; origin и step в координатах отсчётов.
- **input / input_count:** точное число из info, NULL только при нуле. Входы копируются до первого poll; последующие изменения массива не влияют на отсчёты.
- **sample / sample_opaque:** необязательные заимствованные callback семплера и контекст; при текстурах callback обязателен. Контракт как у [одного отсчёта](FVM_PBJ_NUMBER_PLAN_RUN.ru.md).
- **output / output_count:** обязательный записываемый массив float, длина ровно ширина * высота * число выходных ячеек; переполнение проверяется. Запись по строкам.
- **poll / poll_opaque:** необязательный синхронный callback бюджета/отмены, перед каждым отсчётом получает число завершённых и общее число. Не-OK останавливает работу; нельзя уничтожать заимствованные данные.
- **completed:** необязательный отдельный записываемый счётчик отсчётов, не ячеек. Не меняется при ошибке структуры, обнуляется до обхода.

## Результат и владение

[FVM_OK](../include/flashvm/flashvm.h#L44) — все отсчёты опубликованы; [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) — неверные размеры, ёмкость, целые координаты или значение; [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) — отсутствие семплера; [FVM_ERROR](../include/flashvm/flashvm.h#L45) — числовая ошибка. Ошибка callback передаётся наружу. Записан только завершённый префикс, ошибочный отсчёт и хвост неизменны. Для атомарности всей картинки используйте собственный промежуточный буфер. Нет постоянной аллокации и выделенного потока. План, сетка, выход и контексты живут до возврата; параллельные вызовы используют независимые буферы.

Библиотека flashvm, C90/C++98, с v0.2604. [Контракт сетки](PBJ_GRID.ru.md).

[Порционный вызов](FVM_PBJ_NUMBER_GRID_RUN_RANGE.ru.md) сохраняет абсолютную геометрию и позиции записи.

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
| `FVM_PbjFloatGrid` | struct | [include/flashvm/pbj_grid.h:21](../include/flashvm/pbj_grid.h#L21) |
| `FVM_PbjFloatPlan` | struct | [src/capi/pbj_float_private.h:116](../src/capi/pbj_float_private.h#L116) |
| `FVM_PbjGridPoll` | callback typedef | [include/flashvm/pbj_grid.h:39](../include/flashvm/pbj_grid.h#L39) |
| `FVM_PbjSampleFunction` | callback typedef | [include/flashvm/pbj_sample_plan.h:23](../include/flashvm/pbj_sample_plan.h#L23) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
