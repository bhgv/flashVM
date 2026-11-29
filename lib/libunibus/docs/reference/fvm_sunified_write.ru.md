# fvm_sunified_write

[English](fvm_sunified_write.md) · [Header](../../include/flashvm/sunified.h) · `Unibus::wire`

```c
FVM_SResult fvm_sunified_write(unsigned long tag, const void *body, size_t size,
    void *out, size_t capacity, size_t *used);
```

Передайте тег UInt32 и тело из `size` байтов. NULL допустим для пустого тела. Укажите буфер `out` и его ёмкость либо NULL и ноль для измерения. Тело и выход не пересекаются.

При `FVM_S_OK` в `used` записывается полный размер кадра. Неверный аргумент и малая ёмкость оставляют выходы прежними. Выделений памяти и общего состояния нет.
