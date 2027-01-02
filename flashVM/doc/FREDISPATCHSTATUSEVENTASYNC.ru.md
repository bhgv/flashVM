# FREDispatchStatusEventAsync

**0.3189 · Событийный хост.** [Сигнал](FVM_FRE_EXTENSION_STATUS_NOTIFY.ru.md) для всех экземпляров расширения и [число ожидающих событий](FVM_FRE_EXTENSION_STATUS_PENDING.ru.md) перед ожиданием.

**0.3107 · StatusEvent.** Каждый успешный вызов [fvm_advance](FVM_ADVANCE.ru.md) для активного корня AIR вне паузы, даже с нулевым временем, после обычной работы плеера доставляет не более одного уведомления в созданный из AS3 ExtensionContext. [Диспетчер](../src/capi/fre_dispatch.cpp) чередует расширения и экземпляры до входа в слушатель. У каждого экземпляра своя очередь FIFO. Во время вызова слушателя блокировка реестра снята. Слушатель вправе вызвать dispose, который удалит оставшиеся сообщения своего контекста. При исключении ошибка передаётся вызывающему, событие уже извлечено. Контексты, явно созданные хостом, по-прежнему используют [ручную доставку](FVM_FRE_CONTEXT_DISPATCH_STATUS.ru.md). Прямой шаг MovieClip не опрашивает очередь. [Тест](../tests/fre_air.cpp) проверяет паузу, повторный вход, исключения, самоотзыв и три одновременные очереди.

[English](FREDISPATCHSTATUSEVENTASYNC.md) · [Адаптер FRE](FRE_ADAPTER.ru.md) · [Чтение из хоста](FVM_FRE_CONTEXT_POLL_STATUS.ru.md)

[R55 · Асинхронные события FRE в AVM2](FVM_FRE_CONTEXT_DISPATCH_STATUS.ru.md)

Поставить событие в очередь одного контекста расширения FlashVM из
**любого потока**. Так рабочий поток может сообщить владельцу о завершении
задачи без вызова кода VM.

```c
#include "flashvm/fre.h"

FREResult FREDispatchStatusEventAsync(FREContext context,
    const uint8_t *code, const uint8_t *level);
```

Линковка с `flashvm`. Используйте дескриптор `FREContext`, полученный
[инициализатором контекста](FVM_FRE_CONTEXT_CREATE.ru.md). При передаче
дескриптора рабочему потоку обеспечьте синхронизацию. Очередь доступна
с момента входа в инициализатор до освобождения контекста или отсоединения
VM. Дескриптор не продлевает срок жизни контекста. Отправлять события можно
и вне обработчика.

Передайте ненулевые указатели на строки UTF-8 с завершающим нулём. В каждом
из полей `code` и `level` допустимо до 4 096 байтов до первого нуля
([`FVM_FRE_STATUS_TEXT_LIMIT`](../include/flashvm/fre.h#L166)). Согласуйте смысл полей с получателем.
Оба буфера должны оставаться доступными для чтения до возврата. При
`FRE_OK` адаптер уже скопировал обе строки в собственную очередь FIFO
контекста. Буферы можно использовать повторно. Успешная отправка не
гарантирует, что хост прочтёт событие.

Каждый контекст хранит не более 64 непрочитанных событий
([`FVM_FRE_STATUS_LIMIT`](../include/flashvm/fre.h#L165)). При заполнении очереди вызов возвращает
`FRE_INSUFFICIENT_MEMORY` без ожидания места и перезаписи старых событий.
Нулевой аргумент, недействительный дескриптор, некорректный UTF-8 или слишком
длинное поле дают `FRE_INVALID_ARGUMENT`. В финализаторе контекста, после
[освобождения контекста](FVM_FRE_CONTEXT_DISPOSE.ru.md) или уничтожения VM
также возвращается `FRE_INVALID_ARGUMENT`. При ошибке событие не добавляется.

Пока в этом потоке [захвачен ByteArray](FREACQUIREBYTEARRAY.ru.md),
функция возвращает `FRE_ILLEGAL_STATE`.

## Пример

По завершении задачи передайте сохранённый дескриптор этой функции.
Обе строки копируются до её возврата. Рабочий поток может освободить свои
данные до [следующего чтения из хоста](FVM_FRE_CONTEXT_POLL_STATUS.ru.md).

```c
FREResult post_done(FREContext token)
{
    const uint8_t code[] = "job.done";
    const uint8_t level[] = "info";
    return FREDispatchStatusEventAsync(token, code, level);
}
```

При `FRE_OK` отправка завершена. Если очередь полна, отложите повторную
попытку, чтобы хост успел прочитать события. Прекратите отправку по
недействительному дескриптору.

[Объявление](../include/flashvm/fre.h) · [Реализация](../src/capi/fre_status.cpp) · [Тест](../tests/fre_status.cpp) · [Справка AIR](https://docs.ruffle.rs/en_US/air/extensions/WSb464b1207c184b14-62b8e11f12937b86be4-7ff5.html)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_advance` | function | [include/flashvm/flashvm.h:97](../include/flashvm/flashvm.h#L97) |
| `FVM_FRE_STATUS_LIMIT` | macro / define | [include/flashvm/fre.h:165](../include/flashvm/fre.h#L165) |
| `FVM_FRE_STATUS_TEXT_LIMIT` | macro / define | [include/flashvm/fre.h:166](../include/flashvm/fre.h#L166) |
<!-- source-links:end -->
