# styxrpc_named_srecord_read_profile

[English](named_srecord_read_profile.md) · [Заголовок](../include/styxrpc/named_srecord.h)

```c
int styxrpc_named_srecord_read_profile(const void *frame, size_t size, int containers, FVM_SUnified *view);
```

Передайте один кадр `frame` с размером и место для `view`. Нулевой `containers` выбирает исходный профиль, ненулевой проверяет схемы вложенных контейнеров. Успех возвращает единицу и выдаёт заимствованное представление. Ошибка возвращает ноль и сохраняет `view`. Нет выделений и ввода-вывода. Линкуйте `StyxRpc::rpc`.
