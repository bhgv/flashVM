# PCM через выданный VFS-маунт DisVM

[English](STYX_RPC_PCM.md) · [Служба устройства](../../disVM/native/media/README.ru.md) ·
[Указатель C API](API_INDEX.ru.md) · [Роадмап R54](AIR_COMPATIBILITY_ROADMAP.ru.md)

Существующая выбранная хостом сессия StyxRPC теперь может передавать PCM
к/от [дерева аудиоустройства](../../disVM/native/media/README.ru.md#файловый-контракт).
Хост передаёт два относительных пути по политике маунтов DisVM. Не
открываются локальное устройство, файл ОС, иной транспорт или путь по
умолчанию. До открытия fid данных подтверждаются канонические метаданные
точного S16LE. Это проверка формата, не второй механизм прав. Клиент владеет
точным fid, использует обычный позиционный VFS и его отмену. Выполняется
преобразование между S16LE на проводе и нативным типом `short` FlashVM.

Адаптер собирается в существующую библиотеку FlashVM с
`FVM_ENABLE_STYXRPC=ON`. Захват и вывод — независимые однонаправленные
fid. Открытие, передача и закрытие синхронные, могут ждать; хост обязан
вызывать их в сериализованном I/O-потоке. Не вызывать у владельца
рендерера/UI, внутри обработчика ActionScript. Необязательное условие
отмены проверяется до допуска ctl/data и после open данных; чтение ctl/data
и запись данных отменяемы. Stop/state заимствованы до close. Обычные
open/clunk по таймауту RPC в I/O-потоке; приобретённый data fid закрывается
даже при гонке с отменой. Отдельного отложенного clunk на клиенте нет. Короткая, отменённая или неудачная операция данных прекращает
fid с ошибкой; автоматических повторов нет. При разрыве закрыть свой
поток. Clunk при разрыве — попытка, не гарантия удалённого эффекта.

## Пример

В этом фрагменте `session`, `inputfile` и `ctlfile` уже выданы
DisVM на маунте. Это **не** имена файлов ОС хоста. Используйте частоту
и каналы, указанные маунтом. Вызывать в нативном I/O-потоке.
Пример захватывает блок и проверяет результат; не включает автоматически
разрешение на микрофон или физическое устройство.

```c
#include "flashvm/styxrpc_pcm.h"

FVM_StyxPcm *capture = 0;
short samples[512];
FVM_MediaFrame frame;
FVM_Result status = fvm_styxrpc_pcm_open(session, inputfile, ctlfile,
    FVM_STYX_PCM_CAPTURE, 48000, 1, stop, state, &capture);
if (status == FVM_OK)
{
    status = fvm_styxrpc_pcm_recv(capture, 512, samples, 512, &frame);
    if (status == FVM_OK)
    {
        /* Передать/скопировать кадр до повторного использования буфера.
         * Подать в существующий путь микрофона у владельца FlashVM. */
    }
    fvm_styxrpc_pcm_close(capture);
}
```

Публикация у владельца: [fvm_avm1_microphone_frame](FVM_AVM1_MICROPHONE_FRAME.ru.md).
[Микрофон парного плеера](STYX_RPC_PLAYER_MICROPHONE.ru.md) теперь
владеет очередью, жизненным циклом захвата и поколения, преобразованием
формата и передачей у владельца. Этот низкоуровневый API автоматически
не запускает поток захвата. Для вывода
[`fvm_styxrpc_pcm_output`](../include/flashvm/styxrpc_pcm.h#L68) выдаёт существующие синхронные callback
[`FVM_MediaOutput`](../include/flashvm/multimedia.h#L80) для хоста с I/O-потоком. Stop выполняет clunk точного
fid и запрещает последующую запись; он не переоткрывает потенциально
отозванное право. Не подключать к синхронному владельцу VM так, чтобы
блокировать выполнение.

Для неблокирующего владельца используйте [асинхронный адаптер вывода PCM](STYX_RPC_PCM_ASYNC.ru.md). Он копирует ограниченную очередь и сообщает подтверждение транспорта, а не физическое проигрывание.

## Справочник

- [fvm_styxrpc_pcm_open](FVM_STYXRPC_PCM_OPEN.ru.md)
- [fvm_styxrpc_pcm_recv](FVM_STYXRPC_PCM_RECV.ru.md)
- [fvm_styxrpc_pcm_send](FVM_STYXRPC_PCM_SEND.ru.md)
- [fvm_styxrpc_pcm_output](FVM_STYXRPC_PCM_OUTPUT.ru.md)
- [fvm_styxrpc_pcm_close](FVM_STYXRPC_PCM_CLOSE.ru.md)

Код проверен по реальному обычному StyxRPC в отдельном процессе с
искусственным устройством: несовпадающий формат, отсутствующий путь,
точные нативные кадры, существующие callback вывода, stop, отмена,
отсутствие повторов. См. [сборку и тесты](../../disVM/native/media/TUTORIAL.ru.md).
Это проверка точного исходника адаптера; также его объект собирается в
штатной CMake 3.10 конфигурации FlashVM (C89, без необязательных кодеков
и графики). Отдельно интеграцию SWF проверяют [парный микрофон](STYX_RPC_PLAYER_MICROPHONE.ru.md)
и [микшер парного плеера](STYX_RPC_PLAYER_AUDIO.ru.md). Захват AVM2 по URL, исключение обхода через все
автономные фронтенды, камера, клавиатура/мышь/touch и физическая приёмка
остаются открыты.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_microphone_frame` | function | [include/flashvm/avm1_microphone.h:64](../include/flashvm/avm1_microphone.h#L64) |
| `FVM_MediaFrame` | struct | [include/flashvm/multimedia.h:40](../include/flashvm/multimedia.h#L40) |
| `FVM_MediaOutput` | struct | [include/flashvm/multimedia.h:80](../include/flashvm/multimedia.h#L80) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_STYX_PCM_CAPTURE` | macro / define | [include/flashvm/styxrpc_pcm.h:14](../include/flashvm/styxrpc_pcm.h#L14) |
| `FVM_StyxPcm` | struct | [src/styxrpc/pcm.c:18](../src/styxrpc/pcm.c#L18) |
| `fvm_styxrpc_pcm_close` | function | [include/flashvm/styxrpc_pcm.h:77](../include/flashvm/styxrpc_pcm.h#L77) |
| `fvm_styxrpc_pcm_open` | function | [include/flashvm/styxrpc_pcm.h:36](../include/flashvm/styxrpc_pcm.h#L36) |
| `fvm_styxrpc_pcm_output` | function | [include/flashvm/styxrpc_pcm.h:68](../include/flashvm/styxrpc_pcm.h#L68) |
| `fvm_styxrpc_pcm_recv` | function | [include/flashvm/styxrpc_pcm.h:49](../include/flashvm/styxrpc_pcm.h#L49) |
| `fvm_styxrpc_pcm_send` | function | [include/flashvm/styxrpc_pcm.h:59](../include/flashvm/styxrpc_pcm.h#L59) |
<!-- source-links:end -->
