# styxrpc_named_srecord_pack_container

[English](named_srecord_pack_container.md) · [Заголовок](../include/styxrpc/named_srecord.h)

```c
int styxrpc_named_srecord_pack_container(const void *input, size_t size, unsigned char **output, size_t *used);
```

Передайте один кадр Vector или Structure прежнего API с его размером. Функция проверяет типизированные поля и обрамляет каждое. При успехе возвращает единицу, выдаёт в `output` буфер для `free`, а в `used` его размер. Ошибка входа, квоты или выделения возвращает ноль и сохраняет оба выхода. Линкуйте `StyxRpc::rpc`.
