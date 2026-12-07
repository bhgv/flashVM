# Table

[English](STYX_RPC_NEW_TABLE.md) · [Реализация](../src/standard/limbo_values.cpp)

```actionscript
new Table()
```

Создаёт пустой гибридный Table у владельца воспроизведения. Вызов без аргументов возвращает новый Table. Числовые индексы и строковые поля имеют отдельные пространства ключей. Контекст FlashVM владеет объектом и освобождает его сборщиком. Вызов не обращается к Styx. Неверное число аргументов или ошибка выделения вызывают исключение.

Таблицу можно создать в любом контексте со стандартной библиотекой FlashVM.

```actionscript
var table = new Table();
table[2] = 7;
table["2"] = "name";
table.loop = table;
```

[vfs.pack](STYX_RPC_PACK_VAL.ru.md) · [vfs.unpack](STYX_RPC_UNPACK_VAL.ru.md) · [Парный пример](../../lib/styxrpc/tests/flashvm/AGGREGATE.ru.md)
