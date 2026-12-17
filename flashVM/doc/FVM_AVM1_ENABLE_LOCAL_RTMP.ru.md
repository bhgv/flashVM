# fvm_avm1_enable_local_rtmp

[English](FVM_AVM1_ENABLE_LOCAL_RTMP.md) · [NetStream](AVM1_NET_STREAM.ru.md)

Включает прямой приём медиа RTMP для одного живого контекста. Подключите
`flashvm/avm1_data.h` и свяжите программу с FlashVM.

```c
FVM_Result fvm_avm1_enable_local_rtmp(FVM_Context *context, FVM_Object *root);
```

Вызывайте в потоке владельца. `context` заимствован. Передайте локальный
корневой MovieClip как `root` после установки
[постоянного транспорта](FVM_AVM1_SET_RTMP_TRANSPORT.ru.md) или расширенного
обработчика через [`fvm_avm1_set_data_request_ex`](../include/flashvm/avm1_data.h#L81).
FlashVM закрепляет объект до замены, отключения или завершения контекста.
Нулевой `root` запрещает допуск новых запросов. Замена обработчика данных
также сбрасывает разрешение. При отзыве или замене разрешения постоянные
сессии закрываются. Уже принятые запросы прежнего транспорта сохраняют
номера и владельцев до доставки результата или закрытия потока из ActionScript.

При успехе функция возвращает [`FVM_OK`](../include/flashvm/flashvm.h#L44) без поиска имени, открытия
соединения или вызова сценария. Нулевой контекст, неверная стадия
жизненного цикла, чужой или неверный MovieClip и выбор корня до регистрации
транспорта дают [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47). Ошибка выделения
памяти для закрепления сохраняет прежний выбранный корень.

VM принимает запрос этого типа от локального корня с явным UseNetwork
для числового адреса IPv4 loopback и непривилегированного порта TCP.
Постоянный транспорт получает команды с номером сессии. Прежний обработчик
получает в поле флагов GET [`FVM_AVM1_DATA_RTMP_MEDIA`](../include/flashvm/avm1_data.h#L23) и
[`FVM_AVM1_DATA_STREAM_BODY`](../include/flashvm/avm1_data.h#L22). Хост проверяет происхождение документа и
может отклонить запрос. Принятый рабочий поток передаёт FLV через
[`fvm_avm1_data_update`](../include/flashvm/avm1_data.h#L137) по правилам потока владельца, общим с FLV по HTTP.
Хост закрепляет ожидающего получателя от сборки мусора и снимает
закрепление после доставки результата или отмены.

[Объявление](../include/flashvm/avm1_data.h) ·
[Реализация](../src/standard/data/data_transport.cpp) ·
[Пример в настольном плеере](AVM1_NET_STREAM.ru.md#приём-из-локального-приложения-rtmp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_AVM1_DATA_RTMP_MEDIA` | macro / define | [include/flashvm/avm1_data.h:23](../include/flashvm/avm1_data.h#L23) |
| `FVM_AVM1_DATA_STREAM_BODY` | macro / define | [include/flashvm/avm1_data.h:22](../include/flashvm/avm1_data.h#L22) |
| `fvm_avm1_data_update` | function | [include/flashvm/avm1_data.h:137](../include/flashvm/avm1_data.h#L137) |
| `fvm_avm1_enable_local_rtmp` | function | [include/flashvm/avm1_data.h:90](../include/flashvm/avm1_data.h#L90) |
| `fvm_avm1_set_data_request_ex` | function | [include/flashvm/avm1_data.h:81](../include/flashvm/avm1_data.h#L81) |
| `FVM_Context` | struct | [src/core/runtime.hpp:371](../src/core/runtime.hpp#L371) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_Object` | struct | [src/core/runtime.hpp:229](../src/core/runtime.hpp#L229) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
