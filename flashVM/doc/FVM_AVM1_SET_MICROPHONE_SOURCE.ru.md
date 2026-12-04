# fvm_avm1_set_microphone_source

[English](FVM_AVM1_SET_MICROPHONE_SOURCE.md) · [Microphone](AVM1_MICROPHONE.ru.md)

Подключите `flashvm/avm1_microphone.h` и свяжите программу с FlashVM.

```c
FVM_Result fvm_avm1_set_microphone_source(FVM_Context *context, const char *name);
```

Вызывайте у владельца `context` между запусками сценария после установки
стандартной библиотеки. Передайте строку UTF-8 с завершающим нулём длиной
от одного до [`FVM_AVM1_MICROPHONE_NAME_MAX_BYTES`](../include/flashvm/avm1_microphone.h#L13) байтов. FlashVM копирует
имя и закрепляет новый Microphone. `Microphone.get()` возвращает этот
объект, а `Microphone.names` содержит его имя. Null отзывает источник.

При замене или отзыве прежние привязки удаляются, ожидающие пакеты звука
отменяются, а закрепление снимается. Прежний микрофон может синхронно
вызвать `Microphone.Muted` и `onActivity(false)`. Выбор, открытие и закрытие
устройства остаются у хоста.

[`FVM_OK`](../include/flashvm/flashvm.h#L44) означает завершение регистрации или отзыва. Нулевой или занятый
контекст и неверное имя UTF-8 дают [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47). Регистрация
до установки стандартной библиотеки возвращает [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49). Ошибки
памяти и обработчиков передаются вызывающему. При сбое обработчика после
замены новый допуск сохраняется.

[Настольный адаптер](../src/multimedia/audio/sdl_microphone.c) регистрирует
имя перед запуском разрешённого корня. Он запускает захват по запросу
[`fvm_avm1_microphone_rate`](FVM_AVM1_MICROPHONE_RATE.ru.md) и передаёт
отсчёты через [`fvm_avm1_microphone_frame`](FVM_AVM1_MICROPHONE_FRAME.ru.md).
[Реализация](../src/standard/microphone_pcm.inc)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_microphone_frame` | function | [include/flashvm/avm1_microphone.h:45](../include/flashvm/avm1_microphone.h#L45) |
| `FVM_AVM1_MICROPHONE_NAME_MAX_BYTES` | macro / define | [include/flashvm/avm1_microphone.h:13](../include/flashvm/avm1_microphone.h#L13) |
| `fvm_avm1_microphone_rate` | function | [include/flashvm/avm1_microphone.h:32](../include/flashvm/avm1_microphone.h#L32) |
| `fvm_avm1_set_microphone_source` | function | [include/flashvm/avm1_microphone.h:25](../include/flashvm/avm1_microphone.h#L25) |
| `FVM_Context` | struct | [src/core/runtime.hpp:352](../src/core/runtime.hpp#L352) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
