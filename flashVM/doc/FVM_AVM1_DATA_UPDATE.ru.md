# fvm_avm1_data_update

[English](FVM_AVM1_DATA_UPDATE.md) · [Загрузка данных](AVM1_XML_DATA.ru.md) · [Получатель запросов](FVM_AVM1_SET_DATA_REQUEST.ru.md)

Публикует прогресс, статус HTTP или окончательный ответ на запрос `XML`, `LoadVars`, `NetStream`, `Sound` или `NetConnection`.
Подключите `flashvm/avm1_data.h` и свяжите программу с FlashVM.

```c
FVM_Result fvm_avm1_data_update(FVM_Context *context, FVM_Object *target,
                               unsigned long serial, unsigned int phase,
                               const void *bytes, size_t size);
```

`context` владеет закреплённым объектом `target`. Передайте ненулевой
`serial`, полученный при запросе. Вызывайте из потока-владельца после
возврата обработчика запроса. Фаза определяет два последних аргумента.

| Фаза | bytes | size и действие |
| --- | --- | --- |
| [`FVM_AVM1_DATA_PROGRESS`](../include/flashvm/avm1_data.h#L13) | Ноль | Число принятых байтов. Обновляет `getBytesLoaded()`. |
| [`FVM_AVM1_DATA_COMPLETE`](../include/flashvm/avm1_data.h#L14) | Заимствованное тело, ноль для пустого тела | Длина тела в байтах. Задаёт итоговый размер и передаёт текст UTF-8/WTF-8 в `onData`. Тело свыше 1 МиБ и некорректный текст приводят к ошибке загрузки. |
| [`FVM_AVM1_DATA_FAILED`](../include/flashvm/avm1_data.h#L15) | Ноль | Число байтов, принятых до ошибки. Передаёт `undefined` в `onData`. |
| [`FVM_AVM1_DATA_HTTP_STATUS`](../include/flashvm/avm1_data.h#L16) | Ноль | Код HTTP 100–599 или ноль, если код неизвестен. В SWF 8 вызывает `onHTTPStatus` и сохраняет номер для результата. |
| [`FVM_AVM1_DATA_CHUNK`](../include/flashvm/avm1_data.h#L17) | Заимствованная очередная непустая часть байтов | Для NetStream с флагом [`FVM_AVM1_DATA_STREAM_BODY`](../include/flashvm/avm1_data.h#L22) копирует часть FLV и может вызвать `NetStream.Play.Start`. Для потокового Sound копирует часть MP3 и может запустить воспроизведение. Оба действия возможны до завершения ответа. |

Передайте [`FVM_AVM1_DATA_FINAL_URL`](../include/flashvm/avm1_data.h#L18) с итоговым адресом заданной длины
до завершения. NetStream и Sound сохраняют его для проверки доступа
к исходным данным. Для порционного видео с [`FVM_AVM1_DATA_MEDIA_POLICY`](../include/flashvm/avm1_data.h#L24)
вместо этой фазы передайте [`FVM_AVM1_DATA_MEDIA_POLICY_URL`](../include/flashvm/avm1_data.h#L19), только если
политика конечного сервера разрешила чтение домену запросившего SWF.
Укажите непустой URL HTTP(S) без встроенного NUL. ВМ копирует адрес и
отклоняет повторные уведомления об адресе порционного потока.
[Доступ к пикселям видео](AVM1_NET_STREAM.ru.md#чтение-пикселей-порционного-видео-в-as3)

Для NetStream фаза COMPLETE передаёт всё двоичное тело FLV, включая ранее
доставленные части. FAILED сообщает об ошибке через обработчик статуса потока.
[Контракт NetStream](AVM1_NET_STREAM.ru.md). Для Sound тело содержит MP3 и при COMPLETE включает все ранее переданные части. [Контракт Sound](AVM1_SOUND.ru.md). Для
NetConnection — конверт AMF0. Ошибка HTTP-запроса AMF0 вызывает
`NetConnection.onStatus()` без аргументов.
[Звук](AVM1_SOUND.ru.md) · [Вызовы AMF0](AVM1_NET_REMOTING.ru.md).

[`FVM_OK`](../include/flashvm/flashvm.h#L44) означает применение обновления. [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49) означает, что
пришёл новый запрос или доставка уже завершилась. [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47)
означает неверный контекст, назначение, фазу или представление байтов.
Также возможны ошибки выделения памяти и обработчиков. Завершающий вызов
снимает номер запроса до исполнения скрипта. После возврата можно
освободить буфер и снять закрепление объекта. Функция не выполняет I/O
транспорта. Доставка статуса или завершения может синхронно вызвать
ActionScript. Новый запрос из обработчика статуса заменяет прежний номер.

[Объявление](../include/flashvm/avm1_data.h) · [Реализация](../src/standard/data/data_transport.cpp) · [Тест применения](../tests/standard_xml_data.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_AVM1_DATA_CHUNK` | macro / define | [include/flashvm/avm1_data.h:17](../include/flashvm/avm1_data.h#L17) |
| `FVM_AVM1_DATA_COMPLETE` | macro / define | [include/flashvm/avm1_data.h:14](../include/flashvm/avm1_data.h#L14) |
| `FVM_AVM1_DATA_FAILED` | macro / define | [include/flashvm/avm1_data.h:15](../include/flashvm/avm1_data.h#L15) |
| `FVM_AVM1_DATA_FINAL_URL` | macro / define | [include/flashvm/avm1_data.h:18](../include/flashvm/avm1_data.h#L18) |
| `FVM_AVM1_DATA_HTTP_STATUS` | macro / define | [include/flashvm/avm1_data.h:16](../include/flashvm/avm1_data.h#L16) |
| `FVM_AVM1_DATA_MEDIA_POLICY` | macro / define | [include/flashvm/avm1_data.h:24](../include/flashvm/avm1_data.h#L24) |
| `FVM_AVM1_DATA_MEDIA_POLICY_URL` | macro / define | [include/flashvm/avm1_data.h:19](../include/flashvm/avm1_data.h#L19) |
| `FVM_AVM1_DATA_PROGRESS` | macro / define | [include/flashvm/avm1_data.h:13](../include/flashvm/avm1_data.h#L13) |
| `FVM_AVM1_DATA_STREAM_BODY` | macro / define | [include/flashvm/avm1_data.h:22](../include/flashvm/avm1_data.h#L22) |
| `fvm_avm1_data_update` | function | [include/flashvm/avm1_data.h:137](../include/flashvm/avm1_data.h#L137) |
| `FVM_Context` | struct | [src/core/runtime.hpp:371](../src/core/runtime.hpp#L371) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_Object` | struct | [src/core/runtime.hpp:229](../src/core/runtime.hpp#L229) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
