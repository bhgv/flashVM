# named_diagnostics_enable

[English](named_diagnostics_enable.md) · [StyxRPC](../DIAGNOSTICS.ru.md)

```c
#include <styxrpc/diagnostics.h>
int styxrpc_named_diagnostics_enable(StyxRpcNamedRegistry *registry);
```

Включает накопление счётчиков реестра именованных каналов. Передайте
живой реестр до создания или использования участников. Вызывайте без
параллельной работы реестра, владея его запуском. Возвращает единицу при
успехе, включая повторный вызов при запуске, и ноль для NULL. Не
сбрасывает счётчики, не выполняет ввод-вывод и не передаёт владение.
Учёт продолжается до закрытия реестра. Замеры могут быть недоступны на
хосте без монотонных часов.

`StyxRpc::serve`

[named_diagnostics_read](named_diagnostics_read.ru.md) · [Header](../include/styxrpc/diagnostics.h#L68) · [Source](../src/named_diagnostics.inc#L48) · [Test](../tests/named_diagnostics.c)
