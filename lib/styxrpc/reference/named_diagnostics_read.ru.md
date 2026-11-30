# named_diagnostics_read

[English](named_diagnostics_read.md) · [StyxRPC](../DIAGNOSTICS.ru.md)

```c
#include <styxrpc/diagnostics.h>
int styxrpc_named_diagnostics_read(StyxRpcNamedRegistry *registry, StyxRpcNamedDiagnostics *out);
```

Копирует согласованный снимок живого реестра с включённой диагностикой
в принадлежащую вызывающему структуру `out`. Возвращает единицу при
успехе или ноль без изменения `out` при NULL или отключённой диагностике.
Замок имён берётся до замка операций. Реестр должен оставаться живым до
выхода из вызова. Не вызывайте из колбэков регистрации, видимости и
снятия имени. Снимок не сохраняет аренды и нативные указатели.
Длительности выражаются в наносекундах.

`StyxRpc::serve`

[named_diagnostics_enable](named_diagnostics_enable.ru.md) · [Header](../include/styxrpc/diagnostics.h#L77) · [Source](../src/named_diagnostics.inc#L60) · [Test](../tests/named_diagnostics.c)
