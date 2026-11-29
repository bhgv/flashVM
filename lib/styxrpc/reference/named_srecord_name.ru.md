# styxrpc_named_srecord_name

[English](named_srecord_name.md) · [Header](../include/styxrpc/named_srecord.h) · `StyxRpc::rpc`

```c
const char *styxrpc_named_srecord_name(unsigned long tag);
```

Передайте числовой `tag` именованного порта. Результат — заимствованная неизменяемая строка встроенной схемы либо NULL для неизвестного или служебного тега. Строка пригодна для использования в разных потоках. Нет ввода-вывода и выделений.
