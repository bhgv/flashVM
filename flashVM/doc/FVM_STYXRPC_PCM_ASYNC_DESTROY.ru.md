# fvm_styxrpc_pcm_async_destroy

[English](FVM_STYXRPC_PCM_ASYNC_DESTROY.md) · [API](STYX_RPC_PCM_ASYNC.ru.md)

## Синтаксис

```c
#include "flashvm/styxrpc_pcm_async.h"

void fvm_styxrpc_pcm_async_destroy(FVM_StyxPcmAsync *queue);
```

Библиотека: `flashvm` (включены OS ports, `FVM_ENABLE_STYXRPC=ON` и совместимый SDK).

## Контракт

Отменить, дождаться и освободить собственный поток. NULL допустим. Возвращаемого значения нет.

- `queue`: собственная очередь, параллельных вызовов/callback больше нет. Заимствованная сессия должна оставаться живой до возврата.

Отменяет ожидающий запрос, отбрасывает блоки, выполняет join и освобождает копии путей, очередь и синхронизацию. Может ждать; не вызывать из ActionScript или у синхронного владельца пока поток активен. Вызвать после finished или после остановки сессии. Физические эффекты у отключённого peer не подтверждаются; без повторов и обхода. После возврата прежняя таблица и очередь недействительны.

Пример: stop таблицы, снять callback, опрашивать finished вне скрипта и вызвать `fvm_styxrpc_pcm_async_destroy(queue)`; далее освободить сессию.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_StyxPcmAsync` | struct | [src/styxrpc/pcm_async.c:28](../src/styxrpc/pcm_async.c#L28) |
| `fvm_styxrpc_pcm_async_destroy` | function | [include/flashvm/styxrpc_pcm_async.h:75](../include/flashvm/styxrpc_pcm_async.h#L75) |
<!-- source-links:end -->
