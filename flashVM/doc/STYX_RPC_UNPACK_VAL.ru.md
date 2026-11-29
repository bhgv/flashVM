# vfs.unpackVal

[English](STYX_RPC_UNPACK_VAL.md) · [Реализация](../src/styxrpc/module_ref_carrier.cpp#L125)

```actionscript
vfs.unpackVal(bytes)
```

Читает один плотный Array длиной до 8192 байтов и разбирает скаляр или копию графа. Новый граф принадлежит вызывающему и сохраняет общие узлы сообщения. Ошибка формата, разреженный байтовый массив, дескриптор полномочия или слишком большой кадр вызывают исключение. Разбор копии не обращается к сети.

Вызывайте у владельца воспроизведения или смонтированной задачи, предоставившей этот объект vfs.

```actionscript
var table = vfs.unpackVal(result);
var count = table.next.count;
```

[vfs.newTable](STYX_RPC_NEW_TABLE.ru.md) · [vfs.packVal](STYX_RPC_PACK_VAL.ru.md) · [Парный пример](../../lib/styxrpc/tests/flashvm/AGGREGATE.ru.md)
