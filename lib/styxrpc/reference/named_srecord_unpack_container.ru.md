# styxrpc_named_srecord_unpack_container

[English](named_srecord_unpack_container.md) · [Заголовок](../include/styxrpc/named_srecord.h)

```c
int styxrpc_named_srecord_unpack_container(const void *input, size_t size, unsigned char **output, size_t *used);
```

Передайте одну полную S-запись Vector или Structure и её размер. Функция проверяет CRC, порядок детей и синтаксис дескрипторов, затем восстанавливает кадр адаптера. Успех возвращает единицу, буфер `output` для `free` и его длину `used`. Отказ возвращает ноль и сохраняет выходы. Буфер содержит дескрипторы, аренды принадлежат принимающему порту. Линкуйте `StyxRpc::rpc`.
