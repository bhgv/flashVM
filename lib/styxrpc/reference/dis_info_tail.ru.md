# styxrpc_dis_info_tail

[English](dis_info_tail.md) · [Обзор](../DIS_INTERFACE.ru.md) · [Объявление](../include/styxrpc/dis_interface.h#L70) · [Реализация](../protocol/dis_metadata.c#L122)

```c
#include <styxrpc/dis_interface.h>

int styxrpc_dis_info_tail(const void *tail, size_t size, size_t *extent);
```

Подключение `StyxRpc::rpc`.

## Параметры

`tail` указывает на весь образ или как минимум на его последние 12 байт. `size` — длина переданного буфера. При успехе `extent` получает сохранённый размер сжатой секции перед завершающим блоком.

## Результат и время жизни

Возвращает 1 для распознанного блока с длиной в пределах формата, 0 для отсутствующего, короткого или неизвестного буфера и −1 для ошибочной распознанной длины или отсутствующего `extent`. Используйте выход при результате 1. Если переданы только последние байты, перед вычитанием смещения сверьте размер с полной длиной файла.

Доступ к памяти выполняется без ввода-вывода и выделения. Не изменяйте буфер одновременно с вызовом.

## Пример

```c
size_t extent;
if (styxrpc_dis_info_tail(last_bytes, 12, &extent) == 1)
{
    /* Check extent against the exact file length. */
}
```

[См. также](dis_info_image.ru.md) · [Запускаемый пример](../examples/disvm/embedded-interface/README.ru.md)
