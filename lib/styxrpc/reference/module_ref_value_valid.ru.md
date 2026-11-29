# styxrpc_module_ref_value_valid

[English](module_ref_value_valid.md)

[Ссылки на экспорт](module_refs.ru.md) · [Объявление](../include/styxrpc/module_ref.h#L52) · [Реализация](../protocol/module_ref.c#L71)

Цель линковки `StyxRpc::rpc`.

```c
#include <styxrpc/module_ref.h>

int styxrpc_module_ref_value_valid(unsigned kind, const void *bytes, size_t size);
```


Проверить, что `size` байт в `bytes` кодируют один скаляр вида `kind`.
Вернуть 1 при успехе и 0 для отсутствующего буфера, неизвестного вида,
неверной ширины, несогласованной длины, неизвестного тега текста или
некорректного UTF-8. Буфер заимствуется на время вызова. Проверка не
выполняет ввод-вывод. Ширину чисел и формат строки задаёт
[протокол](module_refs.ru.md).

```c
const unsigned char word[] = {4, 0, 2, 'o', 'k'};
int valid = styxrpc_module_ref_value_valid(STYXRPC_MODULE_REF_STRING, word, sizeof(word));
/* valid == 1. Тег и длина задают два байта текста UTF-8. */
```

[Ёмкость](module_ref_value_size.ru.md) · [Запись](module_ref_write_bytes_until.ru.md)
