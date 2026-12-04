# XMLSocket и LocalConnection в AVM1

[English](AVM1_CONNECTIONS.md) · [Совместимость SWF 1–8](SWF8_ROADMAP.ru.md)

## XMLSocket

В SWF 5–8 доступны `new XMLSocket()`, `connect(host, port)`, `send(value)`
и `close()` в сборках с [`OS_PORTS`](../cmake/BuildDefinitions.cmake#L11). Передайте `null` вместо адреса,
чтобы подключиться к узлу, с которого загружен фильм. `send()` ставит
в очередь текст с завершающим NUL. Рабочий поток разрешает адрес, открывает TCP
и собирает сообщения по NUL, в том числе пустые и разбитые между чтениями.

В `onConnect(success)` приходит результат подключения. Назначьте
`onData(text)` для получения текста или `onXML(document)` для разбора XML.
Стандартный `onData` создаёт документ и передаёт его в `onXML`.
При отключении сервера `onClose` вызывается после доставки полных сообщений.
`close()` отменяет соединение вместе с ожидающими событиями. Повторный
`connect()` заменяет предыдущую попытку подключения.

```actionscript
var socket = new XMLSocket();
socket.onConnect = function(ok) {
    if (ok) {
        this.send("<hello />");
    }
};
socket.onXML = function(message) {
    trace(message.firstChild.nodeName);
};
socket.connect(null, 8001);
```

По умолчанию фильм, загруженный по HTTP(S), может подключиться к своему узлу.
Для доверенного локального файла или другого адреса хост задаёт разрешение
через [`fvm_avm1_set_xml_socket_policy`](../include/flashvm/avm1_connections.h#L33).
Установленный обработчик решает, разрешить ли соединение, до DNS и TCP и имеет
приоритет над политикой из скрипта. Порты ниже 1024 отклоняются до вызова
обработчика. Сокет использует обычный TCP. На платформах с синхронным DNS
удаление контекста может ждать окончания разрешения адреса.

### Автоматический поиск политики сокетов

При подключении к другому узлу из фильма SWF 7 или 8, загруженного по
HTTP(S), рабочий поток сначала запрашивает основную политику на порту 843
узла назначения. Основной документ может разрешить нужный порт или
запретить дополнительные политики элементом `site-control` со значением
`permitted-cross-domain-policies="none"` либо `"master-only"`. Если основная
политика отсутствует или разрешает дополнительные, поток проверяет
зарегистрированные адреса, затем сам порт назначения. Неизвестный или
незавершённый основной документ приводит к отказу. Соединение приложения
открывается отдельно по числовому адресу, который выдал разрешение.
Если основная политика разрешила дополнительную проверку, её выполняют
по тому же числовому адресу.

### Зарегистрировать явную политику сокетов

В фильме SWF 7 или 8, загруженном по HTTP(S), зарегистрируйте адрес политики
перед соединением с другим узлом. Сервер политики и сервер приложения
используют одно имя узла и могут слушать на разных портах.

```actionscript
System.security.loadPolicyFile("xmlsocket://messages.example.test:1800");
var socket = new XMLSocket();
socket.onConnect = function(ok) {
    trace(ok);
};
socket.connect("messages.example.test", 1801);
```

Для фильма с `app.example.test` сервер политики на порту 1800 может
вернуть следующий документ с завершающим байтом NUL. Он получает
`<policy-file-request />` с NUL по отдельному TCP-соединению.

```xml
<cross-domain-policy>
    <allow-access-from domain="app.example.test" to-ports="1801" />
</cross-domain-policy>
```

`loadPolicyFile()` регистрирует адрес и возвращает `undefined`. Рабочий поток
обращается к адресу, когда для соединения с другим узлом нужен допуск.
Регистрации относятся к контексту, имени узла и схеме загрузки фильма.
Сокет приложения открывается по числовому адресу узла, выдавшего подходящий
документ. Имя узла назначения должно совпадать с именем в регистрации.

Разбор проверяет весь документ с NUL в пределах 16 КиБ. В записи допускаются
точное имя узла, `*` и доменные суффиксы вроде `*.example.test`. Порты
задаются через запятую, диапазонами с включёнными концами или `*`.
`secure="true"` требует загрузки фильма по HTTPS. Допускаются комментарии
и простой внешний DOCTYPE. Рабочий поток не раскрывает сущности, не
загружает внешние DTD и отклоняет неизвестные правила. Основная политика, до четырёх зарегистрированных адресов и порт назначения
проверяются за общие три секунды. Результат поступает
в обычный обработчик `onConnect(ok)`.

Для данных HTTP действует отдельный основной файл. См. [Междоменные данные
HTTP](AVM1_XML_DATA.ru.md#междоменные-данные-http). Явная регистрация политик
и соединения приложения на портах ниже 1024 остаются недоступны. Рабочий
поток использует порт 843 только для автоматического поиска основной
политики. Полная локальная песочница Flash остаётся открытой.

[Справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/System/security.html) ·
[Рабочий поток](../src/standard/connection/xml_socket_policy_open.cpp) ·
[Проверка с loopback](../tests/avm1_xml_socket_os_ports.cpp)

## LocalConnection

В SWF 6–8 получатель регистрируется через `connect(name)`, а отправитель
ставит вызов в очередь через `send(name, method, ...args)`. Получатель может
занимать одно имя. Регистр букв в имени не учитывается. Обычное имя ищется
в домене отправителя, `domain:name` явно задаёт домен, а имя с начальным
`_` без домена доступно внутри всего runtime.

```actionscript
var receiver = new LocalConnection();
receiver.showMessage = function(message) {
    trace(message.text);
};
receiver.connect("preview");

var sender = new LocalConnection();
sender.onStatus = function(info) {
    trace(info.level);
};
sender.send("preview", "showMessage", {text: "Привет"});
```

Результат `send()` показывает, принят ли вызов в очередь. Через `onStatus`
отправитель получает `level = "status"`, когда получатель принял сообщение,
или `level = "error"`, если получателя нет либо доступ запрещён.
`domain()` возвращает домен фильма. `allowDomain(senderDomain)` может
разрешить другой домен или ограничить отправителей своего домена.
В SWF 7–8 получатель по HTTPS использует `allowInsecureDomain(senderDomain)`
для отправителя без HTTPS. SWF 6 использует супердомен для имён каналов
и `domain()`. Если хотя бы одна сторона использует SWF 7 или новее,
при проверке доступа учитываются точные имена узлов. `close()` освобождает имя.

Аргументы копируются в AMF0 при вызове `send()`. Лимит сообщения составляет
40 КиБ. Передаются обычные объекты, массивы, Date и XML, включая повторные
ссылки и циклы. Декодированные объекты принадлежат контексту получателя.
Контексты одного [`FVM_Runtime`](../src/core/runtime.hpp#L221) могут обмениваться сообщениями.

## LocalConnection между процессами Linux

Настольный плеер Linux с [`OS_PORTS`](../cmake/BuildDefinitions.cmake#L11) соединяет экземпляры FlashVM,
запущенные с одним эффективным UID. В обоих процессах используются
обычные вызовы `connect()` и `send()`. Имя канала занимает один
слушатель. Оно освобождается при закрытии слушателя или выходе процесса.

Перед обменом пакетами проверяется UID другой стороны. Получатель
применяет те же правила доменов SWF, что и внутри одного runtime.
Владелец отправляет копию аргументов AMF0 и получает подтверждение без
ожидания второго процесса. Отсутствие канала, отказ, истечение срока или
разрыв соединения вызывают `onStatus` с `level = "error"`. Срок ожидания
завершения обмена составляет три секунды.

При встраивании вызовите `fvm_avm1_enable_local_connection_ipc(context)`
у владельца контекста до регистрации или отправки. Результат [`FVM_OK`](../include/flashvm/flashvm.h#L44)
означает успех, [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) — недопустимый контекст, активный
канал или незавершённую отправку, [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48) — сборку или среду
без доступа к привязке сокетов Unix в Linux. Повторный вызов для включённого контекста успешен.
VM владеет дескрипторами и закрывает их при удалении контекста.
Опрашивайте обоих владельцев, в том числе в простое. В режиме с источником,
управляемым хостом, включение остаётся за хостом.

Граница доверия нативного транспорта проходит по эффективному UID Linux.
Другая программа с тем же UID может реализовать формат пакета и указать
свои данные происхождения. Связь с плеером Adobe и транспорт для других
ОС остаются открытыми. [Порт Linux](../ports/linux/local_ipc.c) ·
[Доставка у владельца](../src/standard/connection/local_ipc.cpp)

## Встраивание

[`fvm_advance`](../include/flashvm/flashvm.h#L97) доставляет события соединений, в том числе при вызове без
продвижения кадра. [`fvm_movieclip_advance`](../include/flashvm/movieclip.h#L166) доставляет их после каждого такта.
Свой цикл владельца может вызывать [`fvm_avm1_poll_connections`](../include/flashvm/avm1_connections.h#L51) напрямую.
Рабочий поток владеет TCP и байтовыми буферами. Обработчики ActionScript
выполняются в потоке-владельце контекста.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_advance` | function | [include/flashvm/flashvm.h:97](../include/flashvm/flashvm.h#L97) |
| `fvm_avm1_enable_local_connection_ipc` | function | [include/flashvm/avm1_connections.h:42](../include/flashvm/avm1_connections.h#L42) |
| `fvm_avm1_poll_connections` | function | [include/flashvm/avm1_connections.h:51](../include/flashvm/avm1_connections.h#L51) |
| `fvm_avm1_set_xml_socket_policy` | function | [include/flashvm/avm1_connections.h:33](../include/flashvm/avm1_connections.h#L33) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `fvm_movieclip_advance` | function | [include/flashvm/movieclip.h:166](../include/flashvm/movieclip.h#L166) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Runtime` | struct | [src/core/runtime.hpp:221](../src/core/runtime.hpp#L221) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
| `OS_PORTS` | DEFS switch | [cmake/BuildDefinitions.cmake:11](../cmake/BuildDefinitions.cmake#L11) |
<!-- source-links:end -->
