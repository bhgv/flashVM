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
через [`fvm_avm1_set_xml_socket_policy`](../include/flashvm/avm1_connections.h#L30). Порты ниже 1024 отклоняются до вызова
обработчика. Сам сокет использует обычный TCP. Поиск файлов политики Flash и
полная локальная песочница Flash пока открыты. На платформах с синхронным DNS
удаление контекста может ждать окончания разрешения адреса.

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
Контексты одного [`FVM_Runtime`](../src/core/runtime.hpp#L220) могут обмениваться сообщениями. Связь между
процессами и обмен с плеером Adobe пока открыты.

## Встраивание

[`fvm_advance`](../include/flashvm/flashvm.h#L97) доставляет события соединений, в том числе при вызове без
продвижения кадра. [`fvm_movieclip_advance`](../include/flashvm/movieclip.h#L166) доставляет их после каждого такта.
Свой цикл владельца может вызывать [`fvm_avm1_poll_connections`](../include/flashvm/avm1_connections.h#L39) напрямую.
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
| `fvm_avm1_poll_connections` | function | [include/flashvm/avm1_connections.h:39](../include/flashvm/avm1_connections.h#L39) |
| `fvm_avm1_set_xml_socket_policy` | function | [include/flashvm/avm1_connections.h:30](../include/flashvm/avm1_connections.h#L30) |
| `fvm_movieclip_advance` | function | [include/flashvm/movieclip.h:166](../include/flashvm/movieclip.h#L166) |
| `FVM_Runtime` | struct | [src/core/runtime.hpp:220](../src/core/runtime.hpp#L220) |
| `OS_PORTS` | DEFS switch | [cmake/BuildDefinitions.cmake:11](../cmake/BuildDefinitions.cmake#L11) |
<!-- source-links:end -->
