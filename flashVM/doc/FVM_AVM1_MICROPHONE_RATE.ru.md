# fvm_avm1_microphone_rate

[English](FVM_AVM1_MICROPHONE_RATE.md) · [Microphone](AVM1_MICROPHONE.ru.md)

Подключите `flashvm/avm1_microphone.h` и свяжите программу с FlashVM.

```c
FVM_Result fvm_avm1_microphone_rate(FVM_Context *context, unsigned int *rate);
```

Проверяйте запрос захвата между запусками сценария в потоке владельца.
`context` и выход `rate` заимствуются. При [`FVM_OK`](../include/flashvm/flashvm.h#L44) в `rate` записывается
ноль при выключенном захвате или частота PCM моно в Гц. Возможные частоты
5512, 11025, 22050 и 44100. При нуле хост может остановить устройство.
Ненулевая частота означает, что источник нужен подтверждённой публикации RTMP
или локальному прослушиванию AS3 с потоковым звуковым выходом.

Нулевой аргумент, исполнение сценария, сборка мусора и уничтожение
контекста дают [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47). При ошибке `rate` сохраняет значение.
Функция не обращается к устройству и не запускает сценарий.

Вызывайте после доставки событий соединения и после перенастройки
устройства. [Адаптер SDL](../src/multimedia/audio/sdl_microphone.c)
открывает захват с указанной частотой, читает блоки и передаёт их через
[`fvm_avm1_microphone_frame`](FVM_AVM1_MICROPHONE_FRAME.ru.md).
[Реализация](../src/standard/microphone_pcm.inc)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_microphone_frame` | function | [include/flashvm/avm1_microphone.h:45](../include/flashvm/avm1_microphone.h#L45) |
| `fvm_avm1_microphone_rate` | function | [include/flashvm/avm1_microphone.h:32](../include/flashvm/avm1_microphone.h#L32) |
| `FVM_Context` | struct | [src/core/runtime.hpp:371](../src/core/runtime.hpp#L371) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
