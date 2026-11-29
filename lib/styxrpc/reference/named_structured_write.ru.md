# styxrpc_named_structured_write

[English](named_structured_write.md)

[Формат](named_channel.ru.md#граф-с-живыми-слотами) · [Объявление](../include/styxrpc/named_cell.h#L54) · [Реализация](../src/named_structured_wire.c#L154)

Цель линковки `StyxRpc::rpc`.

```c
#include <styxrpc/named_cell.h>

int styxrpc_named_structured_write(const StyxRpcNamedField *snapshot, const StyxRpcNamedAttachment *attachments,
    size_t count, void *frame, size_t capacity, size_t *size);
```


Записать отделённый `snapshot` и `count` живых `attachments` с
типизированными ключами. Снимок — полное именованное значение FVMG.
Каждый слот задаёт путь с нулевым жетоном и точную ссылку. Входные
данные заимствуются на время вызова. Допустимо от 1 до 64 вложений, кадр
занимает до 65 536 байт. Для измерения передайте NULL в `frame` и ноль
в `capacity`. Для записи дайте буфер измеренного размера, отдельный от
входных диапазонов. При успехе функция возвращает 1 и записывает
размер в байтах в `size`. Неверные данные или недостаток ёмкости дают
0 с сохранением выходов. Вызов не выполняет ввод-вывод и не удерживает
ячейки.

```c
size_t needed;
if (styxrpc_named_structured_write(&snapshot, items, count, NULL, 0, &needed) &&
    needed <= capacity) {
    int valid = styxrpc_named_structured_write(&snapshot, items, count,
        buffer, capacity, &needed);
    /* Отправить buffer при valid == 1. */
}
```

Удерживайте публикации до встречи участников. [Тест реестра](../tests/named_cell.c).
