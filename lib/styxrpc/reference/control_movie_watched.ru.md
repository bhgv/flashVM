# styxrpc_control_movie_watched

[English](control_movie_watched.md) · [API](../include/styxrpc/control.h) · [Реализация](../src/control_events.inc)

```c
#include "styxrpc/control.h"
int styxrpc_control_movie_watched(const StyxRpcControl *control);
```

Возвращает ненулевое значение, если в живом дереве control открыт хотя бы
один fid событий просмотра, иначе ноль, в том числе для NULL. Счётчик
атомарный; результат — подсказка, а не резервирование. Производитель может
не делать дополнительные снимки, если нет зрителей. Это не гарантия
жизни конкретного fid или доставки байта.
[Публикация](control_movie_notice.ru.md).
