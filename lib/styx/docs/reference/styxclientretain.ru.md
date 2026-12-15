# styxclientretain

Copyright (c) 2026 bhgv — reference annotations; original component licenses remain applicable.

[English](styxclientretain.md) · [Index](../index.ru.md)

## Синтаксис

```c
#include <styx/client/client.h>

int styxclientretain(StyxClient *client);
```

## Библиотека

Styx::client; hosted native build

## Параметры

| Параметр | Объявление | Назначение и ограничения |
| --- | --- | --- |
| `client` | `StyxClient *client` | Нативный контекст клиента/сессии; удерживать либо поглощать по контракту API. |

## Описание

Получить ссылку на заимствованный живой `client`. У счётчика ссылок свой
замок, поэтому вызов не ждёт завершения текущего последовательного запроса.

## Возвращаемое значение

`1` при успехе, `0` для `NULL` или при переполнении счётчика.

## Ошибки и владение

Вызывающая сторона удерживает ссылку во время вызова и освобождает новую
ссылку через [styxclientfree](styxclientfree.ru.md).

## Доступность

Styx::client; hosted native build

## Пример

Фрагмент настоящего вызова; инициализация переменных и cleanup находятся в окружающем исходнике.

```c
int styxclientretain(StyxClient *client);
```

[Открытое объявление](../../client/client.h#L132)

## См. также

- [Implementation: client/fd.c:54](../../client/fd.c#L54)
- [Public declaration](../../client/client.h)
- [API index](../index.ru.md)
- [Protocol and lifetime](../protocol.ru.md)
- [Main-project help](https://github.com/bhgv/flashVM/blob/master/disVM/native/client/README.md)
