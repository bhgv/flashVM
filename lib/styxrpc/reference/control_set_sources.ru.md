# styxrpc_control_set_sources

[English](control_set_sources.md) · [API](../include/styxrpc/control.h) · [Реализация](../src/control.c)

```c
#include "styxrpc/control.h"

void styxrpc_control_set_sources(StyxRpcControl *control,
    int (*snapshot)(void *context, unsigned char **bytes, size_t *size));
```

Добавляет файл `.debug-sources` только для чтения в дерево управления или
слот модуля. Вызывайте в потоке владельца до обслуживания fid. Колбэк
получает заимствованный контекст из [styxrpc_control_create](control_create.ru.md).
Он записывает в `*bytes` снимок, выделенный через `malloc`, и длину в байтах
в `*size`. Возврат 1 передаёт снимок дескриптору чтения. При отказе оставьте
выходы пустыми и освободите временную память. По сети передаются байты снимка.

Первое успешное чтение фиксирует снимок для текущего fid. Последующие чтения
используют смещения в его байтах. Закрытие fid освобождает память. Передайте
NULL до запуска сервера, чтобы не публиковать файл. Формат задаёт приложение.
Колбэк должен быть допустим в [цикле ожидания отладчика](server_step_control.ru.md).

[Снимки ролика](control_set_movie.ru.md)
