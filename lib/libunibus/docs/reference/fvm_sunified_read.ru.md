# fvm_sunified_read

[English](fvm_sunified_read.md) · [Header](../../include/flashvm/sunified.h) · `Unibus::wire`

```c
FVM_SResult fvm_sunified_read(const void *input, size_t size, size_t limit,
    FVM_SUnified *view);
```

Передайте доступный для чтения `input` с размером, положительный лимит поля L и память для `view`. При успехе представление заимствует вход. Для следующей записи продвиньтесь на `view.size`. Буфер должен жить до конца использования представления.

`FVM_S_MORE` означает неполный кадр. Ошибка формата, превышение лимита и неверная CRC сохраняют выход. Читатель не выделяет память и не выполняет ввод-вывод.
