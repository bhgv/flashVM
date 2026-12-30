# fvm_avm1_microphone_frame

[English](FVM_AVM1_MICROPHONE_FRAME.md) · [Microphone](AVM1_MICROPHONE.ru.md)

Подключите `flashvm/avm1_microphone.h` и свяжите программу с FlashVM.

```c
FVM_Result fvm_avm1_microphone_frame(FVM_Context *context, const FVM_MediaFrame *frame);
```

Хост с опорой недавно проигранного аудио может вместо этого использовать [fvm_avm1_microphone_frame_with_reference](FVM_AVM1_MICROPHONE_FRAME_WITH_REFERENCE.ru.md).

Вызывайте у владельца между запусками сценария. Передайте заимствованный
[`FVM_MediaFrame`](../include/flashvm/multimedia.h#L40) типа [`FVM_MEDIA_AUDIO`](../include/flashvm/multimedia.h#L20) с одним каналом, знаковыми
16-битными отсчётами в порядке байтов машины и частотой из
[`fvm_avm1_microphone_rate`](FVM_AVM1_MICROPHONE_RATE.ru.md). Задайте
`samples` от 1 до [`FVM_AVM1_MICROPHONE_MAX_SAMPLES`](../include/flashvm/avm1_microphone.h#L14). `size` содержит
ровно два байта на отсчёт. При `has_timestamp` значение `seconds` является
неотрицательной меткой первого отсчёта по монотонным часам хоста. Без
метки VM оценивает начало блока по моменту получения и числу отсчётов.
Храните буфер до возврата из функции.

Передайте Null после остановки захвата, чтобы отметить источник как
muted. Изменения состояния могут синхронно вызвать `onStatus` и
`onActivity`. Публикация получает PCM от текущего присоединённого
источника. Транспорт сохраняет собственную копию поставленного в очередь
пакета FLV.

[`FVM_OK`](../include/flashvm/flashvm.h#L44) означает обработку события или поступление действительного блока
без активного получателя. [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49) означает, что микрофон не
зарегистрирован. Неверный контекст, частота, буфер PCM или метка дают
[`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47). Ошибки памяти и сценария передаются вызывающему.
Хост управляет захватом и вызывает эту функцию только в потоке владельца.

[Адаптер SDL](../src/multimedia/audio/sdl_microphone.c) копирует отсчёты
из обработчика устройства в кольцевую очередь и передаёт их у владельца.
[Реализация Microphone](../src/standard/microphone_pcm.inc) ·
[Пакет звука RTMP](../src/standard/connection/rtmp_publish_audio.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_microphone_frame` | function | [include/flashvm/avm1_microphone.h:64](../include/flashvm/avm1_microphone.h#L64) |
| `fvm_avm1_microphone_frame_with_reference` | function | [include/flashvm/avm1_microphone.h:89](../include/flashvm/avm1_microphone.h#L89) |
| `FVM_AVM1_MICROPHONE_MAX_SAMPLES` | macro / define | [include/flashvm/avm1_microphone.h:14](../include/flashvm/avm1_microphone.h#L14) |
| `fvm_avm1_microphone_rate` | function | [include/flashvm/avm1_microphone.h:51](../include/flashvm/avm1_microphone.h#L51) |
| `FVM_Context` | struct | [src/core/runtime.hpp:382](../src/core/runtime.hpp#L382) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_MEDIA_AUDIO` | macro / define | [include/flashvm/multimedia.h:20](../include/flashvm/multimedia.h#L20) |
| `FVM_MediaFrame` | struct | [include/flashvm/multimedia.h:40](../include/flashvm/multimedia.h#L40) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
