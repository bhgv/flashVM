# styxrpc_control_notice

[English](control_notice.md) · [API](../include/styxrpc/control.h) · [Реализация](../src/control_events.inc)

```c
#include "styxrpc/control.h"

void styxrpc_control_notice(StyxRpcControl *control);
```

Публикует атомарную ревизию и будит владельца отложенных чтений fid.
Вызовы допустимы из нативных потоков после успешного
[включения](control_enable_events.ru.md) и до остановки потоков публикации.
Функция не исследует гостя и не создаёт снимок. Null или неактивный
control игнорируется. Несколько изменений могут объединиться в один
байт для читателя; актуальное состояние читается отдельным fid.
Не публикуйте событие лишь по течению времени или запросу чтения.
