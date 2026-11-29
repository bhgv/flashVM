# vfs.packValue

[English](STYX_RPC_PACK_VALUE.md) · [Реализация](../src/styxrpc/module_ref_carrier.cpp)

```actionscript
vfs.packValue(value)
```

Снимает копию одного поддерживаемого скаляра, Object, Array или гибридного Table. Возвращает плотный Array байтов с одним полным значением или графом Styx. В копии сохраняются общие узлы и циклы. При создании снимка живого члена может выполняться чтение у владельца. Явный корневой ref, неподдерживаемая форма или кадр длиннее 8192 байтов вызывают исключение. Результат можно передать в аргумент `array of byte`. Байтовый Array принадлежит вызывающему контексту.

Вызывайте у владельца воспроизведения или смонтированной задачи, предоставившей этот объект vfs.

```actionscript
var bytes = vfs.packValue(table);
var result = proxy.transform(bytes);
```

[vfs.newTable](STYX_RPC_NEW_TABLE.ru.md) · [vfs.unpackValue](STYX_RPC_UNPACK_VALUE.ru.md) · [Парный пример](../../lib/styxrpc/tests/flashvm/AGGREGATE.ru.md)
