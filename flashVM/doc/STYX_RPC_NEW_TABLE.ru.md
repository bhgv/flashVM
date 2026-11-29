# vfs.newTable

[English](STYX_RPC_NEW_TABLE.md) · [Реализация](../src/styxrpc/module_ref_carrier.cpp)

```actionscript
vfs.newTable()
```

Создаёт пустой гибридный Table у владельца воспроизведения. Вызов без аргументов возвращает новый Table. Числовые индексы и строковые поля имеют отдельные пространства ключей. Контекст FlashVM владеет объектом и освобождает его сборщиком. Вызов не обращается к Styx. Неверное число аргументов или ошибка выделения вызывают исключение.

Вызывайте у владельца воспроизведения или смонтированной задачи, предоставившей этот объект vfs.

```actionscript
var table = vfs.newTable();
table[2] = 7;
table["2"] = "name";
table.loop = table;
```

[vfs.packValue](STYX_RPC_PACK_VALUE.ru.md) · [vfs.unpackValue](STYX_RPC_UNPACK_VALUE.ru.md) · [Парный пример](../../lib/styxrpc/tests/flashvm/AGGREGATE.ru.md)
