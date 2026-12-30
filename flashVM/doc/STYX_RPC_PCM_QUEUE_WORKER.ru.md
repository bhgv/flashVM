# Асинхронная управляемая PCM-очередь

[English](STYX_RPC_PCM_QUEUE_WORKER.md) · [Индекс API](API_INDEX.ru.md) · [Синхронный клиент DQP1](STYX_RPC_PCM_QUEUE.ru.md) · [Протокол провайдера](../../disVM/native/media/PLAYBACK_QUEUE.ru.md)

Владелец парного плеера не должен ждать удалённое звуковое устройство.
Worker владеет точным выданным fid DQP1 и использует один ограниченный
mailbox, не второй транспорт или неявное локальное устройство. Все
сетевые вызовы выполняются существующим переносимым портом нативного
потока; объекты VM/GC через границу не передаются. Один send копирует
не более 4096 байт native S16.

Подтверждение start означает только запуск потока, не открытие устройства.
Опрашивайте до IDLE (пусто, на паузе), примите одну операцию, затем опросите
или получите её завершение на последующем проходе владельца. Даже если
worker закончил, следующая команда отклоняется до получения результата.
Заполненная FIFO даёт подтверждённый результат операции [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) с
новым валидным статусом, не терминальный отказ. Ошибка I/O либо отсутствие
подтверждения прекращает устройство, автоматического повтора нет. При
завершении worker сам заканчивает обычную ограниченную RPC-попытку
открытия/clunk без отдельной отложенной очистки. На исправном транспорте
это упорядочивает эксклюзивные открытия; владелец VM этот вызов не ждёт.

```text
владелец                    нативный worker            DisVM VFS провайдер
start  ------------------>  open/check paused  ----->  audioqueue RDWR
poll IDLE <---------------  проверенный снимок <-----  status
request SEND (копия) ----->  stage + commit      ---->  native FIFO
poll PENDING                 ожидание вне владельца
take COMPLETE <-----------  проверенный статус <-----  status
request RESUME ---------->  resume + проверка   ---->  то же устройство
take COMPLETE <-----------  подтверждённый пуск
stop -------------------->  cancel/clunk        ---->  закрыть точный fid
```

Статус — последний подтверждённый снимок программной FIFO, не
экстраполированные часы; в PENDING он может устареть. Не считайте приём
mailbox проигрыванием или подтверждением clear/pause. Существующий
синхронный SWF-бэкенд требует подтверждённых эффектов; автоматическая
привязка микшера/stream SWF — следующий отдельный шаг.

## API и исполняемый пример

- [start](FVM_STYXRPC_PCM_QUEUE_WORKER_START.ru.md)
- [request](FVM_STYXRPC_PCM_QUEUE_WORKER_REQUEST.ru.md)
- [poll](FVM_STYXRPC_PCM_QUEUE_WORKER_POLL.ru.md)
- [take](FVM_STYXRPC_PCM_QUEUE_WORKER_TAKE.ru.md)
- [stop](FVM_STYXRPC_PCM_QUEUE_WORKER_STOP.ru.md)
- [destroy](FVM_STYXRPC_PCM_QUEUE_WORKER_DESTROY.ru.md)

Сборка FlashVM с OS ports и соответствующим hosted SDK StyxRpc.
Выполните [исполняемый C wire-тест](../../disVM/native/media/tests/queue_worker.c)
в [hosted-сборке PCM](../../disVM/native/media/README.ru.md):

```sh
ctest -R 'disvm-pcm-queue-worker' --output-on-failure
```

Пример запускается на паузе, проверяет копирование семплов, отказ второй
команды до получения результата, отказ заполненной очереди, затем пуск,
паузу, очистку, обновление статуса и остановку. Другие режимы проверяют
терминальную ошибку драйвера и обрыв соединения. Session живёт до destroy.
Без обещаний real-time или физического времени ЦАП.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
<!-- source-links:end -->
