# fvm_fre_context_poll_status

[English](FVM_FRE_CONTEXT_POLL_STATUS.md) · [Адаптер FRE](FRE_ADAPTER.ru.md) · [Отправка события](FREDISPATCHSTATUSEVENTASYNC.ru.md)

[R55 · Асинхронные события FRE в AVM2](FVM_FRE_CONTEXT_DISPATCH_STATUS.ru.md)

Извлечь самое раннее непрочитанное событие одного контекста расширения
и скопировать его в память хоста. У каждого контекста своя очередь FIFO
на 64 события ([`FVM_FRE_STATUS_LIMIT`](../include/flashvm/fre.h#L165)).

```c
#include "flashvm/fre.h"

FVM_Result fvm_fre_context_poll_status(FVM_FREContext *context,
    FVM_FREStatus *out);
```

Линковка с `flashvm`. Вызывайте синхронно в потоке владельца вне обработчиков
расширения. В `context` передайте действующий дескриптор хоста, полученный
от [fvm_fre_context_create](FVM_FRE_CONTEXT_CREATE.ru.md). Для отправки
событий рабочий поток использует отдельный дескриптор `FREContext`.
Не преобразуйте эти дескрипторы друг в друга. В `out` передайте ненулевой
указатель на записываемую переменную типа [`FVM_FREStatus`](../include/flashvm/fre.h#L171).

При [`FVM_OK`](../include/flashvm/flashvm.h#L44) из очереди удаляется ровно одно событие. Копией владеет
вызывающий. Поля `code` и `level` представляют собой встроенные массивы
`char`. В каждом помещается до 4 096 байтов UTF-8 ([`FVM_FRE_STATUS_TEXT_LIMIT`](../include/flashvm/fre.h#L166))
и завершающий ноль. Отдельно выделять или освобождать память для полей
не нужно. Копия действительна и после
[освобождения контекста](FVM_FRE_CONTEXT_DISPOSE.ru.md).

Вызов не ждёт нового события. При пустой очереди возвращается [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49).
Нулевой аргумент, занятость владельца или отсоединение контекста при
уничтожении VM дают [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47). При ошибке `*out` не меняется.
Прочитайте нужные события до завершения работы. Не используйте освобождённый
дескриптор хоста.

## Пример

Вызывайте эту функцию при каждом обновлении хоста в потоке владельца.
Если в очереди только [событие из примера отправки](FREDISPATCHSTATUSEVENTASYNC.ru.md),
первый вызов напечатает `job.done info`. Следующий вернёт [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49),
если с тех пор не поступило новое событие.

```c
#include <stdio.h>

FVM_Result poll_once(FVM_FREContext *context)
{
    FVM_FREStatus event;
    FVM_Result status = fvm_fre_context_poll_status(context, &event);
    if (status == FVM_OK)
    {
        printf("%s %s\n", event.code, event.level);
    }
    return status;
}
```

При пустой очереди продолжайте основной цикл хоста. При [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47)
проверьте дескриптор и место вызова до следующего чтения. Функция использует
результат лишь при успехе и не печатает устаревшие данные.

[Объявление](../include/flashvm/fre.h) · [Реализация](../src/capi/fre_status.cpp) · [Тест](../tests/fre_status.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_fre_context_create` | function | [include/flashvm/fre.h:101](../include/flashvm/fre.h#L101) |
| `fvm_fre_context_poll_status` | function | [include/flashvm/fre.h:190](../include/flashvm/fre.h#L190) |
| `FVM_FRE_STATUS_LIMIT` | macro / define | [include/flashvm/fre.h:165](../include/flashvm/fre.h#L165) |
| `FVM_FRE_STATUS_TEXT_LIMIT` | macro / define | [include/flashvm/fre.h:166](../include/flashvm/fre.h#L166) |
| `FVM_FREContext` | struct | [src/capi/fre_context_private.hpp:53](../src/capi/fre_context_private.hpp#L53) |
| `FVM_FREStatus` | struct | [include/flashvm/fre.h:171](../include/flashvm/fre.h#L171) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
