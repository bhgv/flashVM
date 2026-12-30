# fvm_styxrpc_pcm_close

[English](FVM_STYXRPC_PCM_CLOSE.md) · [API](STYX_RPC_PCM.ru.md)

Освободить собственный точный поток.

## Синтаксис

```c
#include "flashvm/styxrpc_pcm.h"

void fvm_styxrpc_pcm_close(FVM_StyxPcm *stream);
```

Библиотека: `flashvm` (`FVM_ENABLE_STYXRPC=ON`).

## Контракт

stream: handle во владении или NULL. Результата нет; clunk для живого fid, освобождение буфера/handle. Может ждать; сериализовать с передачами на I/O worker. Снять заимствованные callback вывода перед close; stop/state не освобождаются. Clunk не доказывает остановку физического устройства при разрыве.

[Пример и ограничения платформ](STYX_RPC_PCM.ru.md) · [Исполняемый тест](../../disVM/native/media/TUTORIAL.ru.md)
