# SWF38 и Flash Player 27 (R39)

[English](SWF38_SUBSET.md) · [Роадмап](SWF13_3D_ROADMAP.ru.md) ·
[SWF37](SWF37_SUBSET.ru.md) · [Профили API](AVM2_API_PROFILE.ru.md)

<a id="targets"></a>
## v0.2852 — SWF38 и выбор аудиовыхода с разрешения хоста

Общий каталог AS3 и AVM2 допускает AudioDeviceManager, AudioOutputChangeReason и AudioOutputChangeEvent начиная с SWF38 при профиле FP27 или выше. У каждого вызывающего фильма свой предел. Свойство networkDownVerificationUrl из SDK FP27 остаётся отложенным.

### Встраивание

В свободном потоке владельца подключите `flashvm/audio_output.h`. Показывайте только разрешённые фильму устройства. Храните собственное соответствие индексов реальным идентификаторам, поскольку имена могут повторяться.

```c
const char *labels[] = {"Speakers", "USB"};
FVM_Result status = fvm_audio_output_configure(context, 2, labels, 0, select_device, userdata);
```

Функция копирует до 256 непустых имён UTF-8 по 1024 байта в заданном порядке. Индексы от нуля. Для пустого списка передайте count 0, names NULL и selected -1. Неверный ввод или повторный вход дают [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47), нехватка памяти при подготовке даёт [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46). Старый список при этом сохраняется. Храните userdata до замены или закрытия VM. Нулевой обработчик отключает выбор. Обработчик `FVM_Result select_device(void *userdata, unsigned int index)` проверяет согласие, переключает устройство и возвращает [FVM_OK](../include/flashvm/flashvm.h#L44) только при успехе. Повторный вход в VM запрещён.

### ActionScript

```as3
var output:AudioDeviceManager = AudioDeviceManager.audioDeviceManager;
output.addEventListener(AudioOutputChangeEvent.AUDIO_OUTPUT_CHANGE, changed);
function changed(e:AudioOutputChangeEvent):void {
    trace(e.reason, output.selectedDeviceIndex, output.deviceNames);
}
```

Импортируйте классы из flash.media и flash.events. Перед включением выбора проверьте AudioDeviceManager.isSupported. На контекст приходится один диспетчер. Каждое чтение deviceNames возвращает отдельный Array. Задайте selectedDeviceIndex в обработчике доверенного нативного ввода. Без разрешения либо при отказе хоста возникает IllegalOperationError 2176. Неверный индекс даёт RangeError 2006. Повторный выбор пропускает вызов хоста. Успешная смена даёт userSelection. Обновление списка или индекса хостом даёт deviceChange. Одинаковые снимки не создают событий. Обработчики видят опубликованное состояние, оно сохраняется даже при ошибке слушателя. Вложенные изменения запрещены. В `tests/avm2_audio_output.cpp` проверяются смешанные фильмы, сборка мусора, отказ и клонирование событий.

[AudioDeviceManager](https://airsdk.dev/reference/actionscript/3.0/flash/media/AudioDeviceManager.html) · [AudioOutputChangeEvent](https://airsdk.dev/reference/actionscript/3.0/flash/events/AudioOutputChangeEvent.html) · [FP27 SDK](PLAYERGLOBAL_FP20_30.csv).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_audio_output_configure` | function | [include/flashvm/audio_output.h:29](../include/flashvm/audio_output.h#L29) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
