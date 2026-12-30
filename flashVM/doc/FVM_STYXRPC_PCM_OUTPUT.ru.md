# fvm_styxrpc_pcm_output

[English](FVM_STYXRPC_PCM_OUTPUT.md) · [API](STYX_RPC_PCM.ru.md)

Выдать существующие callback вывода мультимедиа.

## Синтаксис

```c
#include "flashvm/styxrpc_pcm.h"

FVM_Result fvm_styxrpc_pcm_output(FVM_StyxPcm *stream, FVM_MediaOutput *out);
```

Библиотека: `flashvm` (`FVM_ENABLE_STYXRPC=ON`).

## Контракт

stream: живой поток вывода, заимствован на время жизни таблицы; out: обязательный результат, обнуляется при ошибке. [FVM_OK](../include/flashvm/flashvm.h#L44) устанавливает write (как send) и stop (идемпотентный close fid, не доказательство эффекта при разрыве); [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) при неверном потоке/результате, [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) после прекращения. Публикация без I/O. Callback только в I/O-потоке, сериализованно; снять перед закрытием потока. Stop разрушительный, без переоткрытия.

[Пример и ограничения платформ](STYX_RPC_PCM.ru.md) · [Исполняемый тест](../../disVM/native/media/TUTORIAL.ru.md)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_MediaOutput` | struct | [include/flashvm/multimedia.h:80](../include/flashvm/multimedia.h#L80) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_StyxPcm` | struct | [src/styxrpc/pcm.c:18](../src/styxrpc/pcm.c#L18) |
| `fvm_styxrpc_pcm_output` | function | [include/flashvm/styxrpc_pcm.h:68](../include/flashvm/styxrpc_pcm.h#L68) |
<!-- source-links:end -->
