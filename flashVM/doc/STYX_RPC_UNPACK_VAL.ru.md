# vfs.unpack

[English](STYX_RPC_UNPACK_VAL.md) · [Реализация](../src/styxrpc/module_ref_carrier.cpp)

```actionscript
vfs.unpack(value)
```

Передайте полный `SRecord`, `SRecordData` из `pack` или `recv` либо
байты полной записи. Результат совпадает с обычным `recv`. Для
представления тела используется исходный тег. Жетон носителя
погашается в текущей паре. Повреждённая запись или отозванный жетон
вызывают ошибку.

```actionscript
var value = vfs.unpack(port.recv(Channel.SRECORD_DATA));
```

[vfs.pack](STYX_RPC_PACK_VAL.ru.md)
