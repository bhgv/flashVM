# fvm_styxrpc_pcm_open

[English](FVM_STYXRPC_PCM_OPEN.md) · [API](STYX_RPC_PCM.ru.md)

Открыть точный выданный путь PCM.

## Синтаксис

```c
#include "flashvm/styxrpc_pcm.h"

FVM_Result fvm_styxrpc_pcm_open(struct StyxClient *session, const char *data,
    const char *control, unsigned direction, unsigned rate, unsigned channels,
    FVM_StyxPcmStop stop, void *state, FVM_StyxPcm **out);
```

Библиотека: `flashvm` (`FVM_ENABLE_STYXRPC=ON`).

## Контракт

session: подключённый выбранный DisVM клиент, заимствован на open; data/control: разные непустые относительные пути, заимствованы на open; direction: [FVM_STYX_PCM_CAPTURE](../include/flashvm/styxrpc_pcm.h#L14) или [FVM_STYX_PCM_PLAYBACK](../include/flashvm/styxrpc_pcm.h#L15); rate: 8000–192000 Гц, channels: 1 или 2. stop/state: необязательные заимствованные callback/аргумент до close; out: ненулевой указатель, обнуляется при допуске. [FVM_OK](../include/flashvm/flashvm.h#L44) передаёт владение потоком; точный fid удерживает клиента. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) при неверном вводе, [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) при несовпадении control/формата, [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) или [FVM_ERROR](../include/flashvm/flashvm.h#L45) при отказе/сбое/отмене, [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) при нехватке памяти. Без умолчания/fallback. Может ждать, вызывать в I/O-потоке.

Условие stop проверяется до допуска и после open данных. Обычные open/clunk могут ждать таймаута RPC даже при запросе отмены. Передачи чтения/записи отменяемы; приобретённый data fid закрывается до возврата отмены.

[Пример и ограничения платформ](STYX_RPC_PCM.ru.md) · [Исполняемый тест](../../disVM/native/media/TUTORIAL.ru.md)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_STYX_PCM_CAPTURE` | macro / define | [include/flashvm/styxrpc_pcm.h:14](../include/flashvm/styxrpc_pcm.h#L14) |
| `FVM_STYX_PCM_PLAYBACK` | macro / define | [include/flashvm/styxrpc_pcm.h:15](../include/flashvm/styxrpc_pcm.h#L15) |
| `FVM_StyxPcm` | struct | [src/styxrpc/pcm.c:18](../src/styxrpc/pcm.c#L18) |
| `FVM_StyxPcmStop` | callback typedef | [include/flashvm/styxrpc_pcm.h:20](../include/flashvm/styxrpc_pcm.h#L20) |
| `fvm_styxrpc_pcm_open` | function | [include/flashvm/styxrpc_pcm.h:36](../include/flashvm/styxrpc_pcm.h#L36) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
