# FP10.3 · Расширенный захват микрофона

[English](AVM2_MICROPHONE_ENHANCED.md) · [Захват](AVM1_MICROPHONE.ru.md) · [Урок AS3](../examples/actionscript/swf12_enhanced_microphone/README.ru.md) · [Указатель API](API_INDEX.ru.md)

Обычный захват использует один активный источник хоста с усилением,
определением активности, публикацией и прослушиванием. Enhanced capture
добавляет отдельную возможность: хост подключает к источнику
**инициализированный** адаптер обработки эха или голоса. Гостевой API не
открывает микрофон. Наличие старого подавителя коррелированного звука не
считается наличием AEC.

Исторический интерфейс доступен в SWF 12 / FP10.3, недоступен в SWF 9–11
и более низких явно заданных профилях. Интерпретатор и JIT вызывают единый C API.

## Интерфейс ActionScript

| Имя | Контракт |
| --- | --- |
| `Microphone.getEnhancedMicrophone(index:int=-1):Microphone` | Тот же активный Microphone, что у getMicrophone при индексе -1/0, только при наличии enhanced-адаптера. Другие индексы и отсутствие адаптера дают null. |
| `Microphone.enhancedOptions:MicrophoneEnhancedOptions` | Новый независимый снимок подтверждённых параметров или null без адаптера. Присваивание проверяет и копирует запрос, но не применяет настройки устройства мгновенно. |
| `new MicrophoneEnhancedOptions()` | Исходный режим fullDuplex, echoPath 128 мс, nonLinearProcessing true, isVoiceDetected -1. |
| `echoPath:int` | Длина эхотракта в миллисекундах (128 или 256). |
| `mode:String` | Одна из констант MicrophoneEnhancedMode, поддерживаемая реальным адаптером. |
| `nonLinearProcessing:Boolean` | Запрос нелинейной обработки. |
| `isVoiceDetected:int` | -1 недоступно/отключено, 0 нет голоса, 1 есть голос. Хост может отдельно сообщить измеренное VAD. |

Константы: OFF = "off", FULL_DUPLEX = "fullDuplex", HALF_DUPLEX =
"halfDuplex", HEADSET = "headset", SPEAKER_MUTE = "speakerMute".
Созданная запись параметров не является устройством; исходные параметры
устройства задаёт адаптер владельца. Присваивание без enhanced-адаптера
не устанавливает его. Некорректные или неподдерживаемые отправленные
параметры отклоняются. Полученные записи не разделяют нативное состояние.

## Граница владельца

Подключить `flashvm/avm1_microphone.h`, линковать FlashVM. Структуры — копируемые
значения C89, ссылки на гостевые объекты в запросе адаптера не сохраняются.

1. Зарегистрировать реальный источник через [fvm_avm1_set_microphone_source](FVM_AVM1_SET_MICROPHONE_SOURCE.ru.md).
2. Инициализировать фактический DSP/устройство на хосте. Передать поддерживаемые
   режимы и применённые параметры через [fvm_avm1_microphone_enhanced_adapter](FVM_AVM1_MICROPHONE_ENHANCED_ADAPTER.ru.md).
3. При исполнении гостя [fvm_avm1_microphone_enhanced_read](FVM_AVM1_MICROPHONE_ENHANCED_READ.ru.md)
   читает подтверждённое состояние, а
   [fvm_avm1_microphone_enhanced_request](FVM_AVM1_MICROPHONE_ENHANCED_REQUEST.ru.md)
   копирует самое новое предлагаемое изменение.
4. Между вызовами гостя [fvm_avm1_microphone_enhanced_take](FVM_AVM1_MICROPHONE_ENHANCED_TAKE.ru.md)
   получает последний запрос и ticket. Применить настройки реального адаптера,
   затем подтвердить через
   [fvm_avm1_microphone_enhanced_complete](FVM_AVM1_MICROPHONE_ENHANCED_COMPLETE.ru.md).
   При неудаче передать null. Обработать и подтвердить взятый запрос до
   следующего вызова гостя либо отменять устаревшие асинхронные операции
   до изменения физического процессора; VM отклоняет старые ответы, но
   не может отменить внешнее изменение устройства.
5. [fvm_avm1_microphone_enhanced_report_voice](FVM_AVM1_MICROPHONE_ENHANCED_REPORT_VOICE.ru.md)
   обновляет измеренное VAD в безопасной точке владельца. Передавать реально
   обработанный PCM через [fvm_avm1_microphone_frame](FVM_AVM1_MICROPHONE_FRAME.ru.md).
   Старый корреляционный подавитель обходится при подтверждённом режиме не OFF,
   без повторного ослабления.
6. Замена/отзыв источника сбрасывает возможность и аннулирует ticket.
   Остановить прежнее физическое устройство перед подачей данных нового.

API применим и в альтернативных хостах приложений, включая будущий адаптер
DisVM. Пример проверяет обмен параметрами, а не эффективность AEC.
Конкретное аппаратное/системное AEC этим интерфейсом не объявляется готовым.

Исторический справочник: [AIR SDK AS3 MicrophoneEnhancedOptions](https://airsdk.dev/reference/actionscript/3.0/flash/media/MicrophoneEnhancedOptions.html).

Ограничение выдачи по URL фильма — [fvm_avm2_set_camera_source_for_movie](AVM2_CAPTURE_GRANTS.ru.md) · [fvm_avm2_set_microphone_source_for_movie](AVM2_CAPTURE_GRANTS.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_microphone_enhanced_adapter` | function | [include/flashvm/avm1_microphone.h:140](../include/flashvm/avm1_microphone.h#L140) |
| `fvm_avm1_microphone_enhanced_complete` | function | [include/flashvm/avm1_microphone.h:180](../include/flashvm/avm1_microphone.h#L180) |
| `fvm_avm1_microphone_enhanced_read` | function | [include/flashvm/avm1_microphone.h:150](../include/flashvm/avm1_microphone.h#L150) |
| `fvm_avm1_microphone_enhanced_report_voice` | function | [include/flashvm/avm1_microphone.h:187](../include/flashvm/avm1_microphone.h#L187) |
| `fvm_avm1_microphone_enhanced_request` | function | [include/flashvm/avm1_microphone.h:160](../include/flashvm/avm1_microphone.h#L160) |
| `fvm_avm1_microphone_enhanced_take` | function | [include/flashvm/avm1_microphone.h:170](../include/flashvm/avm1_microphone.h#L170) |
| `fvm_avm1_microphone_frame` | function | [include/flashvm/avm1_microphone.h:64](../include/flashvm/avm1_microphone.h#L64) |
| `fvm_avm1_set_microphone_source` | function | [include/flashvm/avm1_microphone.h:27](../include/flashvm/avm1_microphone.h#L27) |
| `fvm_avm2_set_camera_source_for_movie` | function | [include/flashvm/avm1_camera.h:50](../include/flashvm/avm1_camera.h#L50) |
| `fvm_avm2_set_microphone_source_for_movie` | function | [include/flashvm/avm1_microphone.h:43](../include/flashvm/avm1_microphone.h#L43) |
<!-- source-links:end -->
