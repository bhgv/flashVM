# styxrpc_named_srecord_read

[English](named_srecord_read.md) · [Header](../include/styxrpc/named_srecord.h) · `StyxRpc::rpc`

```c
int styxrpc_named_srecord_read(const void *frame, size_t size, FVM_SUnified *view);
```

Передайте одну полную запись `frame`, размер `size` в байтах и память для `view`. Проверка дополнительно контролирует границы и глубину объявленных последовательностей. Неизвестные ненулевые теги непрозрачны.

Успех возвращает единицу и выдаёт заимствованное представление. При отказе возвращается ноль, `view` сохраняется. Нет ввода-вывода и выделений.
