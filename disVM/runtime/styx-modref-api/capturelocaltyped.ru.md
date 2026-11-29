# Styxmodref.capturelocaltyped

[English](capturelocaltyped.md)

[Руководство](../STYX-MODULE-REFS.ru.md) · [Объявление](../../module/styxmodref.m#L61) · [Реализация](../../limbo/styxmodref.b#L86)

```limbo
capturelocaltyped: fn(path: string, writable, kind: int): ref Cell;
```

Открыть и удержать точную скалярную публикацию местного владельца. Подключите
`sys.m` и `styxmodref.m`, загрузите и
[инициализируйте](init.ru.md) адаптер.

| Аргумент | Значение |
| --- | --- |
| `path` | Канонический `mounted/<образ>/.var/<имя>` относительно подключения владельца. |
| `writable` | `0` запрашивает чтение, `1` запрашивает чтение и запись. |
| `kind` | `Styxmodref->Int`, `Styxmodref->Big` или `Styxmodref->String`. |

Вызов может ждать владельца. Он проверяет размер файла, права и точный
Qid, затем возвращает Cell во владение. Отсутствующий путь, несоответствие
типа, отказ в открытии, отмена ожидания или недоступный сервис вызывают
исключение. После использования вызовите [Cell.close](close.ru.md).
Операции одного позиционного Cell выполняются последовательно.

```limbo
label := refs->capturelocaltyped("mounted/demo.dis/.var/label", 0, Styxmodref->String);
current := label.readstring();
label.close();
```

[Другой владелец](capturetyped.ru.md) · [Cell.readstring](readstring.ru.md) · [Порт C](../../../lib/styxrpc/reference/module_ref_port.ru.md)
