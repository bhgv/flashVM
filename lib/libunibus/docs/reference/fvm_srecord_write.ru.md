# fvm_srecord_write

Copyright (c) 2026 bhgv — reference annotations; original component licenses remain applicable.

[English](fvm_srecord_write.md) · [Index](../index.ru.md)

## Синтаксис

```c
#include <flashvm/srecord.h>

FVM_SResult fvm_srecord_write(
    unsigned long tag, const void *payload, size_t size, unsigned char *out, size_t capacity, size_t *used);
```

## Библиотека

Unibus::wire; C89, no OS/allocator/threads

## Параметры

| Параметр | Объявление | Назначение и ограничения |
| --- | --- | --- |
| `tag` | `unsigned long tag` | Беззнаковый тег направления 0..0xffffffff; transport tag 0 принадлежит обслуживанию. |
| `payload` | `const void *payload` | Заимствованные непрозрачные байты, возможно вложенные записи; отдельно от output/state. |
| `size` | `size_t size` | Байты payload; tag+payload должны помещаться в предел body-профиля. |
| `out` | `unsigned char *out` | Выходной буфер вызывающего для целой проверяемой записи. |
| `capacity` | `size_t capacity` | Доступные выходные байты; нехватка места даёт LIMIT. |
| `used` | `size_t *used` | Полная кодированная длина при OK; при отказе не меняется. |

## Описание

fvm_srecord_write: канонические целые, framing S-записей и проверка checksum.

### Сохранённый контракт implementation/header

На проводе идут CRC5 с шириной длины, длина `L`, CRC записи,
тег и тело. `L` включает CRC записи, тег и тело. CRC записи покрывает
кодированный тег и тело. Предел C API в 16 МиБ считает тег и тело.
Буферы должны быть раздельны. При ошибке буфер и `used` сохраняются.

## Возвращаемое значение

`FVM_SResult`; прямые константы результата тела: see Description and the implementation. Пересылаемый результат сохраняет статус вызываемого API.

## Ошибки и владение

Соблюдать точный контракт выше: overlap input/output, capacity, отмену и правила освобождения. Протокольное подтверждение, результат native queue и завершённый удалённый эффект — разные результаты. Уведомление не даёт прав, неопределённая запись не повторяется автоматически.

## Доступность

Unibus::wire; C89, no OS/allocator/threads

## Пример

Фрагмент настоящего вызова; инициализация переменных и cleanup находятся в окружающем исходнике.

```c
result = fvm_srecord_write(0, metadata, metadata_size, wire, sizeof(wire), &wire_size);
```

[Complete calling context](../../examples/nested.c#L78)

## См. также

- [Implementation: protocol/sunified.c:186](../../protocol/sunified.c#L186)
- [Public declaration](../../include/flashvm/srecord.h)
- [API index](../index.ru.md)
- [Protocol and lifetime](../protocol.ru.md)
- [Main-project help](https://github.com/bhgv/flashVM/blob/master/flashVM/examples/embedding/srecords/README.md)
