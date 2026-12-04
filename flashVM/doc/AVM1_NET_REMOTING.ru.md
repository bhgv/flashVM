# Вызовы сервиса AMF0 из AVM1

[English](AVM1_NET_REMOTING.md) · [NetStream](AVM1_NET_STREAM.ru.md) · [Транспорт данных](AVM1_XML_DATA.ru.md)

`NetConnection` из SWF 6–8 отправляет сообщения AMF0 на абсолютный адрес
HTTP или HTTPS. В настольной сборке с сетевым провайдером режим `--async-loads`
позволяет шкале времени и обработчикам продолжать работать в ожидании ответа.
Хост применяет правила безопасности и переадресации по источнику вызывающего
SWF. Встраивающее приложение принимает двоичный POST через
[`fvm_avm1_set_data_request_ex`](../include/flashvm/avm1_data.h#L78).

```actionscript
var connection = new NetConnection();
connection.connect("https://example.test/gateway");
var response = {};
response.onResult = function(value) {
    trace(value);
};
response.onStatus = function(error) {
    trace(error);
};
connection.onStatus = function(event) {
    if (event == undefined) {
        trace("The HTTP request failed");
    }
};
connection.addHeader("Application", false, "example");
connection.call("Example.echo", response, "hello");
```

`connect(url)` регистрирует URI шлюза и возвращает `true` для поддерживаемой
схемы. Удалённые вызовы HTTP используют отдельные запросы. Свойства
`isConnected` и `connected` остаются ложными, а событие успешного подключения
не приходит. Локальный `connect(null)` открывает путь для `NetStream` и
передаёт обычный статус.

`addHeader(name, mustUnderstand, value)` задаёт заголовок конверта AMF.
Имена сопоставляются без учёта регистра. При замене заголовок перемещается
в конец списка. По умолчанию `mustUnderstand` равен true, а `value` равен
null. VM копирует значение при назначении и отправляет актуальный список
заголовков при формировании пакета.

`call(command, responder, ...arguments)` копирует аргументы и ставит вызов
в очередь. При null обработчики результата не вызываются. Вызовы одного
шлюза и источника, поставленные в очередь вместе, могут войти в один POST
`application/x-amf`. Тело каждого вызова содержит строгий массив со своей
таблицей ссылок. Ответы шлюза `/N/onResult` и `/N/onStatus` передают
декодированное значение объекту responder в потоке-владельце. При ошибке
транспорта, включая HTTP 404, вызывается `NetConnection.onStatus()` без
аргументов. Некорректный пакет не вызывает обработчиков. При закрытии или
переподключении ожидающие и запоздалые ответы старого шлюза отбрасываются.

В одном конверте допускается до 64 вызовов, 32 заголовков и 1 МиБ данных.
На один контекст приходится до 32 неотправленных пакетов. Этот режим
охватывает AMF0 по HTTP. AMF3, RTMP и расширения серверного протокола
Flash Remoting остаются открытыми.

[Привязки класса](../src/standard/connection/net_connection.cpp) ·
[Доставка пакетов](../src/standard/connection/net_remoting.cpp) ·
[Кодек пакетов](../src/standard/connection/amf_packet.cpp) ·
[Проверки плеера на loopback](../frontend/tests/netconnection_http.py)

## Вызовы через постоянный RTMP

Дождитесь `NetConnection.Connect.Success` для разрешённого приложения RTMP
или RTMPS. `connection.call("method", responder, value)` отправляет
аргументы AMF0 через соединение приложения. Ответы `_result` и `_error`
передают первое значение в `responder.onResult` и `responder.onStatus`
соответственно. Для одностороннего вызова передайте null вместо responder.
В одном приложении одновременно удерживаются до 32 получателей ответов.
Закрытие соединения освобождает их. Команды протокола, такие как
`createStream` и `publish`, выполняют методы NetStream. Конверт AMF0 и
заголовки HTTP относятся к отдельному способу вызова.

Серверу с поддержкой `FCSubscribe` можно отправить
`connection.call("FCSubscribe", null, "demo")`. Объект статуса поступит в
`connection.onFCSubscribe`. `FCUnsubscribe` и `onFCUnsubscribe` отвечают за
отписку и её уведомление. Для приёма медиа используйте `NetStream.play`
с именем потока, доступным на сервере.
[Настройка RTMP](AVM1_NET_STREAM.ru.md#приём-из-локального-приложения-rtmp) ·
[Доставка ответа владельцу](../src/standard/connection/rtmp_rpc.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_set_data_request_ex` | function | [include/flashvm/avm1_data.h:78](../include/flashvm/avm1_data.h#L78) |
<!-- source-links:end -->
