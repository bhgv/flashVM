# Асинхронный вывод PCM через VFS DisVM

[English](STYX_RPC_PCM_ASYNC.md) · [Синхронный PCM](STYX_RPC_PCM.ru.md) ·
[Парный микрофон](STYX_RPC_PLAYER_MICROPHONE.ru.md) ·
[Урок устройства](../../disVM/native/media/TUTORIAL.ru.md)

Владелец, например плеер FlashVM или нативный фронтенд, не должен ждать
медленный запрос вывода StyxRPC при исполнении ActionScript или показе
кадра. Адаптер предоставляет существующую таблицу `FVM_MediaOutput` с
ограниченной очередью и отменяемым нативным потоком записи через тот же
выданный PCM-fid, что и синхронный адаптер. Локальное устройство ОС
не открывается.

Поток проверяет точные выбранные файлы управления и данных в пространстве
имён DisVM. Принимает PCM native-endian S16, 8000–192000 Гц, один или два
канала, до 1024 кадров семплов за запись. Блок копируется целиком или
отклоняется. В фиксированной очереди до восьми блоков, включая текущий
запрос. Владелец не ждёт места или операции протокола. При заполнении
входной блок не принят. Открытие асинхронное, перед выводом дождитесь READY.
Поток владеет точным fid и преобразует данные в little-endian PCM протокола.

## Урок: подать PCM в ограниченную нативную очередь

Пусть у хоста уже имеются выданная сессия StyxRPC и явные относительные
пути `data` и `ctl` согласно [уроку маунта устройства](../../disVM/native/media/TUTORIAL.ru.md).
Это не имена локальных устройств. Запросите точную частоту и число
каналов маунта.

```c
#include "flashvm/styxrpc_pcm_async.h"

FVM_StyxPcmAsync *queue = NULL;
FVM_MediaOutput output;
FVM_StyxPcmAsyncStatus state;

if (fvm_styxrpc_pcm_async_start(session, data, ctl, 48000, 2,
    &queue) == FVM_OK)
{
    fvm_styxrpc_pcm_async_output(queue, &output);
    /* В последовательных тактах владельца опрашиваем статус,
       готовим PCM только при наличии данных. Без блокирующего ожидания. */
    if (fvm_styxrpc_pcm_async_status(queue, &state) == FVM_OK &&
        state.state == FVM_STYX_PCM_ASYNC_READY)
    {
        /* frame: до 1024 кадров семплов, native S16 interleaved.
           FVM_NOT_FOUND: сохранить непринятый блок до другого такта.
           FVM_ERROR: прекратить этот поток, не повторять передачу. */
        FVM_Result submitted = output.write(output.userdata, &frame);
        /* Хост обрабатывает submitted, хранит только непринятые данные. */
    }
    /* При выключении или явной отмене: */
    output.stop(output.userdata);
    /* Снять callback. Ждать вне AS после finished или остановки сессии. */
    fvm_styxrpc_pcm_async_destroy(queue);
}
```

Пример показывает жизненный цикл, а не полный цикл владельца. Не опрашивать
в активном цикле, не вызывать destroy из живого callback ActionScript,
не повторять блок после FVM_OK. Stop неблокирующий, прекращает весь
транспортный поток, а не управляет паузой/возобновлением.
Новый поток требует явного запуска. Ошибка/отмена не переключает устройство.

## Что означает подтверждение

`pending_frames` — число принятых кадров, для полного запроса которых
ещё нет подтверждения StyxRPC. Подтверждение может означать постановку
в очередь удалённого драйвера, а не физическое проигрывание. Это **не**
реализация `FVM_AudioQueueBackend.queued`, позиция звука, измерение задержки,
физический drain или опорный сигнал эхоподавления. Для правильного
подключения полного SWF-микшера нужны физические pause/clear и удалённо
наблюдаемые часы отдельного потока. API ещё не привязан к автоматическому
микшеру парного плеера.

## Справочник

- [fvm_styxrpc_pcm_async_start](FVM_STYXRPC_PCM_ASYNC_START.ru.md)
- [fvm_styxrpc_pcm_async_output](FVM_STYXRPC_PCM_ASYNC_OUTPUT.ru.md)
- [fvm_styxrpc_pcm_async_status](FVM_STYXRPC_PCM_ASYNC_STATUS.ru.md)
- [fvm_styxrpc_pcm_async_destroy](FVM_STYXRPC_PCM_ASYNC_DESTROY.ru.md)

Доступность: в библиотеке `flashvm` с OS ports,
`FVM_ENABLE_STYXRPC=ON` и совместимым SDK. Поток, mutex, condition и отмена
используют существующие порты Linux/macOS/Windows/Android.
Текущая сборка и проверки на Linux используют
CMake 3.10; парный вывод Windows/macOS/Android и физический звук остаются
задачами приёмки. Тесты используют реальные копии S16 и отдельную
фикстуру StyxRPC, в том числе отказ формата, переполнение очереди,
точную отмену, терминальные ошибки устройства и соединения.
