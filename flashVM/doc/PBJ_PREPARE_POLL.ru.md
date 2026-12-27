# Опрос подготовки PBJ из C90

[English](PBJ_PREPARE_POLL.md) · [Декодер записей](PBJ_RECORDS.ru.md) · [Числовой план](PBJ_NUMBER_PLAN.ru.md) · [Учебный пример C](../examples/embedding/pbj_prepare/README.ru.md)

Существующий конечный CPU-сервис PBJ теперь можно прервать при подготовке,
до публикации неизменяемой программы или плана. Одни функции доступны
автономному хосту без управляемой VM, а также общей реализации
интерпретатора и JIT у владельца. Старые функции C ABI сохранили поведение.

## Интерфейс и владение

Заголовки: [flashvm/pbj.h](../include/flashvm/pbj.h) и
[flashvm/pbj_number_plan.h](../include/flashvm/pbj_number_plan.h).

```c
FVM_Result fvm_pbj_open_diagnostic_poll(const unsigned char *data, size_t size,
    FVM_Pbj **out, size_t *error_offset, FVM_PbjOpenIssue *issue,
    FVM_PbjPreparePoll poll, void *opaque);

FVM_Result fvm_pbj_number_plan_create_profile_poll(const FVM_Pbj *source,
    unsigned int flags, FVM_PbjFloatPlan **out, FVM_PbjFloatInfo *info,
    FVM_PbjPreparePoll poll, void *opaque);
```

| Аргумент | Назначение |
| --- | --- |
| data, size | Заимствованные байты PBJ, до существующего предела 1 МиБ. Сохранить неизменными до возврата. |
| source | Живая неизменяемая разобранная программа, заимствованная до завершения создания плана. |
| flags | Существующие флаги числового профиля sampled и zero-output; неизвестные биты отклоняются. |
| out, info | Обязательные независимые записываемые ячейки; неизменны при любом отказе подготовки. |
| error_offset, issue | Необязательная диагностика структуры. При отказе callback неизменна, даже если его код совпадает с ошибкой входа. |
| poll, opaque | Необязательный синхронный callback и заимствованное состояние; NULL эквивалентен прежнему входу без опроса. |

Лишь успешное открытие передаёт владение программой; освободить через
[`fvm_pbj_close`](../include/flashvm/pbj.h#L134). Лишь успешное создание плана передаёт владение планом;
освободить через [`fvm_pbj_float_plan_destroy`](../include/flashvm/pbj_float.h#L65). Готовый план больше не
нуждается в декодере. При отказе освобождаются неопубликованные данные и
временные снимки ветвей. Прежние объекты в выходных ячейках остаются у
вызывающего. Не менять заимствованные входы, выходные ячейки и не вызывать
подготовку повторно из callback. Указатель callback после возврата не хранится.

## Прогресс и отказ

Callback имеет тип `[FVM_Result](../include/flashvm/flashvm.h#L42) (*[FVM_PbjPreparePoll](../include/flashvm/pbj.h#L114))(void *,
[FVM_PbjPrepareStage](../include/flashvm/pbj.h#L94), size_t completed, size_t total)`. Он вызывается
перед указанной единицей работы. Вернуть [`FVM_OK`](../include/flashvm/flashvm.h#L44) либо любой другой
результат для остановки. Первый отказ возвращается без преобразования в
ошибку структуры или числа. Конечный вызов не гарантирован.

| Проход | completed / total |
| --- | --- |
| [FVM_PBJ_PREPARE_COUNT](../include/flashvm/pbj.h#L95) | Смещение следующей записи в байтах / размер входа, подсчёт. |
| [FVM_PBJ_PREPARE_FILL](../include/flashvm/pbj.h#L96) | Смещение следующей записи / размер входа, запись каталога. |
| [FVM_PBJ_PREPARE_COMPILE](../include/flashvm/pbj.h#L97) | Номер записи / число записей. |
| [FVM_PBJ_PREPARE_CHECK](../include/flashvm/pbj.h#L98) | Номер команды / число команд, проверка применимости анализа дополнения. |
| [FVM_PBJ_PREPARE_FORWARD](../include/flashvm/pbj.h#L99) | Номер команды / число команд, прямой анализ происхождения дополнения. |
| [FVM_PBJ_PREPARE_BACKWARD](../include/flashvm/pbj.h#L100) | Число посещённых команд / число команд, обратный анализ живости. |

Область прогресса начинается с нуля на каждом проходе. Смещения растут
на размер полной записи. Компилятор не обязательно дойдёт до всех
последующих проходов: при неподходящих командах или отсутствии
синтетических каналов анализ успешно завершится раньше. Опрос не
прерывает одну запись, ограниченное копирование входа, операцию с маской
регистров, выделение или освобождение памяти. Существующие пределы байтов,
записей, глубины ветвлений и команд сохранены.

## Управляемое исполнение

[Адаптер владельца](../src/core/pbj_work.hpp) учитывает одну единицу за
посещённую запись или команду подготовки. Создание ShaderData, закрытый
снимок шейдера, ShaderGrid, setter/getter снятого ShaderFilter заимствуют
общий бюджет владельца. Изолированный рендерер также учитывает подготовку
и одну единицу за отсчёт **плюс статическое число декодированных команд**,
то есть прежнюю консервативную оценку ShaderGrid (включая команды
пропущенных ветвей). Вложенные вызовы AVM2 не сбрасывают общий бюджет.
Сохраняется существующая проверка остановки рабочего потока.

Публичный [атомарный опрос отсчётов растра](FVM_MOVIE_RASTER_DRAW_SHADER_POLL.ru.md)
по-прежнему вызывает исходный callback хоста один раз на фактический
отсчёт; в этот ABI не добавлены вызовы подготовки. Готовый кэш не
компилирует и не исполняет шейдер. Прочее рисование, обработка входов за
границами учитываемых путей владельца и GPU не покрыты API подготовки.

## Проверка

[Регрессия C90](../tests/pbj_prepare.c) отклоняет первое и последнее
посещение всех шести проходов, сохраняет выходные ячейки, повторяет
подготовку, проверяет точный результат и отклоняет компиляцию при двух
открытых снимках IF. [Растровая регрессия](../tests/display_shader_filter.cpp)
проверяет отказ подготовки и на последней единице последнего отсчёта
при общем бюджете интерпретатора/JIT, без частичной публикации слоя.

[Независимый растровый вход с учётом работы](FVM_MOVIE_RASTER_DRAW_SHADER_WORK_POLL.ru.md) передаёт этот необязательный callback подготовки автономному хосту, не меняя ABI только отсчётов.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Pbj` | struct | [src/capi/pbj_private.h:25](../src/capi/pbj_private.h#L25) |
| `fvm_pbj_close` | function | [include/flashvm/pbj.h:134](../include/flashvm/pbj.h#L134) |
| `fvm_pbj_float_plan_destroy` | function | [include/flashvm/pbj_float.h:65](../include/flashvm/pbj_float.h#L65) |
| `fvm_pbj_number_plan_create_profile_poll` | function | [include/flashvm/pbj_number_plan.h:155](../include/flashvm/pbj_number_plan.h#L155) |
| `fvm_pbj_open_diagnostic_poll` | function | [include/flashvm/pbj.h:126](../include/flashvm/pbj.h#L126) |
| `FVM_PBJ_PREPARE_BACKWARD` | enum constant | [include/flashvm/pbj.h:100](../include/flashvm/pbj.h#L100) |
| `FVM_PBJ_PREPARE_CHECK` | enum constant | [include/flashvm/pbj.h:98](../include/flashvm/pbj.h#L98) |
| `FVM_PBJ_PREPARE_COMPILE` | enum constant | [include/flashvm/pbj.h:97](../include/flashvm/pbj.h#L97) |
| `FVM_PBJ_PREPARE_COUNT` | enum constant | [include/flashvm/pbj.h:95](../include/flashvm/pbj.h#L95) |
| `FVM_PBJ_PREPARE_FILL` | enum constant | [include/flashvm/pbj.h:96](../include/flashvm/pbj.h#L96) |
| `FVM_PBJ_PREPARE_FORWARD` | enum constant | [include/flashvm/pbj.h:99](../include/flashvm/pbj.h#L99) |
| `FVM_PbjFloatInfo` | struct | [include/flashvm/pbj_float.h:29](../include/flashvm/pbj_float.h#L29) |
| `FVM_PbjFloatPlan` | struct | [src/capi/pbj_float_private.h:116](../src/capi/pbj_float_private.h#L116) |
| `FVM_PbjOpenIssue` | enum | [include/flashvm/pbj.h:76](../include/flashvm/pbj.h#L76) |
| `FVM_PbjPreparePoll` | callback typedef | [include/flashvm/pbj.h:114](../include/flashvm/pbj.h#L114) |
| `FVM_PbjPrepareStage` | enum | [include/flashvm/pbj.h:94](../include/flashvm/pbj.h#L94) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
