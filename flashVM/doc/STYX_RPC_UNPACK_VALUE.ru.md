# vfs.unpackValue

[English](STYX_RPC_UNPACK_VALUE.md) · [Реализация](../src/styxrpc/module_ref_carrier.cpp)

```actionscript
vfs.unpackValue(bytes)
```

Читает один плотный Array длиной до 8192 байтов и разбирает скаляр или копию графа. Новый граф принадлежит вызывающему и сохраняет общие узлы сообщения. Ошибка формата, разреженный байтовый массив, дескриптор полномочия или слишком большой кадр вызывают исключение. Разбор копии не обращается к сети.

Вызывайте у владельца воспроизведения или смонтированной задачи, предоставившей этот объект vfs.

```actionscript
var table = vfs.unpackValue(result);
var count = table.next.count;
```

[vfs.newTable](STYX_RPC_NEW_TABLE.ru.md) · [vfs.packValue](STYX_RPC_PACK_VALUE.ru.md) · [Парный пример](../../lib/styxrpc/tests/flashvm/AGGREGATE.ru.md)
