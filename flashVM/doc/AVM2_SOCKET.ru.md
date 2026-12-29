# Socket в Player 9

[English](AVM2_SOCKET.md) · [Покрытие Player 9](SWF9_COMPLETION.ru.md)

`flash.net.Socket` обменивается двоичными данными через разрешённое
политикой TCP-соединение в профиле с портами ОС. Транспорт обслуживают
нативные задачи. Поток владельца ВМ доставляет `connect`, `socketData`,
`close`, `ioError` и `securityError`. Перед вызовом методов ввода-вывода
дождитесь `connect`.

В профиле системных портов `Security.loadPolicyFile(url)` в AS3 принимает
явные адреса политики `xmlsocket://host:port` для XMLSocket. Регистрация
действует для имени хоста и схемы исходного SWF. Установленная политика
хоста имеет приоритет. Нулевой URL вызывает `TypeError #2007`.
[Подключение AS3](../src/avm2/library_connections.cpp) ·
[Выбор адреса политики](../src/standard/connection/xml_socket_security.cpp)

| API | Поведение |
| --- | --- |
| `connected`, `bytesAvailable` | Состояние соединения и число непрочитанных байтов. Пакет может поступить в нескольких событиях. |
| `endian`, `objectEncoding` | Порядок байтов в числах и длинах, версия AMF для чтения и записи объектов. По умолчанию используются big endian и AMF3. |
| Чтение через `IDataInput` | Декодирует непрочитанный префикс. Чтение значения фиксированного размера при нехватке данных вызывает `EOFError #2030` и сохраняет префикс. `readUTFBytes` поглощает указанное число байтов и обрывает возвращаемую строку на нулевом байте. |
| Запись через `IDataOutput`, `flush()` | Запись кодирует данные в буфер. `flush()` передаёт накопленные байты нативной задаче для отправки. |
| `close()` | Закрывает соединение и очищает его буферы. Тот же Socket можно подключить снова. Закрытие со стороны сервера вызывает `close`. Чтение, запись, отправка и закрытие отключённого Socket из скрипта вызывают `IOError #2002`. |

Проверка с локальным сервером запускает оба движка и обе сборки Flex.
Сервер сверяет байты запроса, отправляет один байт и ждёт подтверждения
короткого чтения, после чего досылает остаток. Фильм проверяет локальное
закрытие, повторное подключение и закрытие сервером. Отдельный прогон
проверяет запрет политики хоста.
[Проверка и команда запуска](../tests/fixtures/avm2/README.md#player-9-proxy-socket-and-weak-listeners) ·
[Двоичные методы](../src/avm2/socket.cpp) ·
[Транспорт и политика](../src/standard/connection/xml_socket.cpp)

SWF 13 / FP11.0: [ход записи Socket](AVM2_OUTPUT_PROGRESS.ru.md).

Политика локального AVM2 — [fvm_context_set_avm2_local_sandbox](FVM_CONTEXT_SET_AVM2_LOCAL_SANDBOX.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_context_set_avm2_local_sandbox` | function | [include/flashvm/avm2_api_profile.h:65](../include/flashvm/avm2_api_profile.h#L65) |
<!-- source-links:end -->
