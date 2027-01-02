# styxrpc_control_movie_notice

[English](control_movie_notice.md) · [API](../include/styxrpc/control.h) · [Реализация](../src/control_events.inc)

```c
#include "styxrpc/control.h"
void styxrpc_control_movie_notice(StyxRpcControl *control);
```

Публикует объединяемую ревизию сцены дерева control. Вызывать у владельца
плеера после готового снимка или изменения сцены, после включения событий
и до остановки производителя. Нулевой или неактивный control игнорируется.
Функция ничего не возвращает, не читает гостя, не создаёт снимок и не
изменяет обычный курсор отладчика. При отсутствии открытых fid просмотра
сигнал не посылается. Подписчик получает байт 1 и читает снимок через другой fid.

[Подписчики](control_movie_watched.ru.md) · [Обычные события](control_notice.ru.md).
