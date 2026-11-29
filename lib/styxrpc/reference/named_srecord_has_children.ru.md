# styxrpc_named_srecord_has_children

[English](named_srecord_has_children.md) · [Заголовок](../include/styxrpc/named_srecord.h)

```c
int styxrpc_named_srecord_has_children(unsigned long tag);
```

Передайте тег вложенного профиля. Возвращает единицу для последовательности, вектора или структуры. Тела этих схем состоят из соседних полных S-записей. Нет ввода-вывода и выделений. Линкуйте `StyxRpc::rpc`.
