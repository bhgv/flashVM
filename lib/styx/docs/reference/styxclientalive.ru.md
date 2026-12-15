# styxclientalive

Copyright (c) 2026 bhgv — reference annotations; original component licenses remain applicable.

[English](styxclientalive.md) · [Index](../index.ru.md)

## Синтаксис

```c
#include <styx/client/client.h>

int styxclientalive(StyxClient *client);
```

## Библиотека

Styx::client; hosted native build

## Параметры

| Параметр | Объявление | Назначение и ограничения |
| --- | --- | --- |
| `client` | `StyxClient *client` | Нативный контекст клиента/сессии; удерживать либо поглощать по контракту API. |

## Описание

Прочитать локальное состояние транспорта. Последовательный клиент читает
снимок независимо от текущего запроса. Мультиплексный клиент проверяет
соединение и состояние нативного мультиплексора. Снимок описывает последнее
известное состояние связи на момент вызова.

## Возвращаемое значение

`1` для активного транспорта, `0` для `NULL`, ошибки или закрытия.

## Ошибки и владение

Вызывающая сторона удерживает живую ссылку на клиент на время вызова.

## Доступность

Styx::client; hosted native build

## Пример

Фрагмент настоящего вызова; инициализация переменных и cleanup находятся в окружающем исходнике.

```c
int good = denied && !styxclientopen(denied, 1) && styxclientalive(client);
```

[Complete calling context](../../examples/memory_phy/main.c#L23)

## См. также

- [Реализация](../../client/readable_parts/session-c/part-001.inc#L366)
- [Public declaration](../../client/client.h)
- [API index](../index.ru.md)
- [Protocol and lifetime](../protocol.ru.md)
- [Main-project help](https://github.com/bhgv/flashVM/blob/master/disVM/native/client/README.md)
