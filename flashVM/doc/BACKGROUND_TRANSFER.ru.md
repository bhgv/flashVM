# Управляемые и фоновые загрузки

[English](BACKGROUND_TRANSFER.md) · [Транспорт](SOCKET_TRANSPORT.ru.md) · [Источники](PLAYER_SOURCES.ru.md).

## Отмена с v0.680

ABI прежних options/loader сохраняется. [FVM_NetControl](../ports/network/socket.h#L24) в
[socket.h](../ports/network/socket.h) содержит cancelled и заимствованный userdata.
Null callback отключает отмену, ненулевой результат запрашивает её. Сохраняйте
callback/состояние до возврата. Callback выполняется на потоке загрузки: он должен
быть коротким, thread-safe, без исключений, VM/SDL UI и удаления провайдера.

[FVM_SocketHTTPRequest](../frontend/common/socket_http.h#L61) в [socket_http.h](../frontend/common/socket_http.h)
содержит неизменённые socket options и control.
[fvm_desktop_socket_request_init](../frontend/common/socket_http.h#L69) инициализирует все поля без startup: 1 — успех,
0 — null. [fvm_desktop_socket_fetch_controlled](../frontend/common/socket_http.h#L75) имеет обычную сигнатуру fetch;
userdata — null для defaults либо указатель request.
[fvm_desktop_http_fetch_controlled](../frontend/common/http.h#L41) из [http.h](../frontend/common/http.h)
принимает null либо [FVM_NetControl](../ports/network/socket.h#L24). Прежний libcurl callback по-прежнему
отклоняет ненулевой userdata.

Отмена даёт [FVM_ERROR](../include/flashvm/flashvm.h#L45) без публикации resolved. Ошибки sink возвращаются точно;
частичные данные при ошибке отбрасываются. Native waits проверяют отмену каждые
50ms ожидания под общим deadline; проверки есть и при разборе буферов HTTP/TLS.
Libcurl использует свою, потенциально более медленную progress/sink cadence.
DNS, чтение CA, crypto и пользовательский код принудительно не прерываются.
Отмена в DNS замечается после возврата resolver; жёсткой realtime-гарантии нет.
Потоки не убиваются, библиотеки не выгружаются во время работы. Собственные
ссылки socket/Winsock/TLS освобождаются обычным путём.

Loopback-тесты отменяют запрос до connect, молчащий ответ, byte-drip HTTP/TLS.
Отдельный libcurl probe проверяет его progress callback. Это не полный Flash API
и не native foreign OS/device acceptance.
## Фоновые задания C89 с v0.681

[transfer.h](../frontend/common/transfer.h) предоставляет opaque
[FVM_DesktopTransfer](../frontend/common/transfer.c#L14) и структуры [FVM_DesktopTransferOptions](../frontend/common/transfer.h#L39)/View.
[fvm_desktop_transfer_options_init](../frontend/common/transfer.h#L63) задаёт max_bytes=64MiB без провайдера: 1 — успех,
0 — null. Нужен worker-safe [FVM_DesktopTransferFetch](../frontend/common/transfer.h#L27) и необязательный immutable
userdata; callback расширяет обычный fetch явным cancellation control. VM-объекты,
managed strings и UI-объекты не передаются потоку. Импорт байтов выполняет owner.

[fvm_desktop_transfer_begin](../frontend/common/transfer.h#L69)(reference,base,options,out) копирует ограниченные строки
и options, резервирует один из 64 живых handles этого SDK и запускает SDL worker.
Userdata и вложенные строки/CA заимствованы до release. max_bytes: 1..64MiB.
Ошибки: INVALID_ARGUMENT, ERROR при квоте, OUT_OF_MEMORY при allocation/thread.
*out при ошибке не меняется. Video/audio не инициализируются; provider/network
не выполняются на вызывающем потоке.

[fvm_desktop_transfer_poll](../frontend/common/transfer.h#L88) копирует view под mutex: OK либо INVALID_ARGUMENT для
null. PENDING: result=NOT_FOUND, изменяемые байты/адрес не выдаются. DONE:
immutable counted bytes (допустимо пустое тело) и непустой provenance, заимствованы
до release. FAILED: точная первая ошибка sink/provider без payload. CANCELLED:
ERROR без payload. received сохраняет накопленный progress после удаления
ошибочного/отменённого буфера. Игнорирование ошибки sink провайдером не превращается
в успех. Пустой/неограниченный NUL provenance — ошибка.

`fvm_desktop_transfer_copy(job, offset, buffer, capacity)` копирует байты
тела ожидающего или завершённого задания под блокировкой. Возвращает число
записанных байтов в пределах capacity. Вызывающая сторона владеет buffer
и удерживает задание до возврата. Ноль означает неверные аргументы, отсутствие
байтов по offset, ошибку, отмену или истечение срока.

[fvm_desktop_transfer_cancel](../frontend/common/transfer.h#L107) возвращает 1 для pending, 0 для terminal/null;
не блокирует, не освобождает storage и не отзывает готовый view. Отмена до
terminal publication побеждает поздний успех provider.
[fvm_desktop_transfer_release](../frontend/common/transfer.h#L113) отменяет, join и освобождает на создавшем потоке:
OK, null также OK, другой поток INVALID_ARGUMENT. Некоперативный provider/DNS
может задержать join. Нет detach/forced kill. Нельзя одновременно release и
poll/cancel или выгружать библиотеку с активным worker. Все borrowed данные
сохраняются до возврата release.

[fvm_desktop_transfer_active](../frontend/common/transfer.h#L117) считает живые handles, включая готовые до release.
[fvm_desktop_shutdown](../frontend/common/player.h#L65) отказывает, пока хотя бы один жив, даже без video/audio.
Задания освобождаются до завершения соответствующего SDK; глобального setter
провайдера нет. [fvm_desktop_socket_transfer_fetch](../frontend/common/socket_http.h#L86) принимает native options либо
null. [fvm_desktop_http_transfer_fetch](../frontend/common/http.h#L52) требует null userdata и libcurl с флагом
CURL_VERSION_THREADSAFE; старые global init/cleanup возвращают UNSUPPORTED.
Синхронный API сохраняет прежние SDK и правила координации.

Детерминированные тесты: копии строк, разные owner/worker, binary NUL, пустое тело,
pending view, поздняя отмена, ошибки sink/provider, игнорируемый sink failure,
неверный provenance, wrong-thread release, квота 64 и shutdown до/после join.
Сетевые тесты отмены отдельны. Это не TSan/leak/foreign OS acceptance.
## Интеграция плеера с v0.682

Явный режим: `--background-loads` либо новые C API из
[background.h](../frontend/common/background.h). Прежние синхронные API и layout
options/source/loader сохраняются. Старые callbacks не переносятся в другой поток
неявно. CLI переводит флаг в [fvm_desktop_run_background](../frontend/common/background.h#L39); прежний scalar-options
parser не имеет поля для него. IDE вызывает background runner либо job API.

```sh
./build-socket/frontend/flashvm_player --background-loads --loads 8 --frames 3 --mute http://127.0.0.1:8000/start.swf
```

[fvm_desktop_background_loader_init](../frontend/common/background.h#L22) задаёт [FVM_DesktopBackgroundLoader](../frontend/common/background.h#L14):
transfer defaults без провайдера, одну загрузку, 1 — успех, 0 — null, без startup.
[fvm_desktop_run_source_background](../frontend/common/background.h#L31) принимает обычные options/source, обязательный
background loader и необязательный static error out. Нужны worker-safe fetch,
max_bytes=1..64MiB, max_loads=1..1024. Loader, URL/options/memory input и вложенный
immutable userdata заимствованы до синхронного возврата. Коды: 0 — успех/закрытие,
1 — playback/provider failure, 2 — неверные аргументы. Неверная policy отклоняется
до worker/VM/window. Частичные ошибочные данные не импортируются. Import/setters/GC
остаются на основном потоке.

[fvm_desktop_run_background](../frontend/common/background.h#L39) обслуживает playlist с выбранным native/thread-safe
libcurl provider. Без провайдера local playback использует обычный runner, URL
остаётся unsupported. Дубликат CLI-флага отклоняется; после `--` он становится
буквальным именем файла. Help/version не запускают network/file/VM/display.
Режим включается явно и не меняет default network mode.

Во время child/form network wait owner обрабатывает ограниченные native events,
перерисовывает сохранённый кадр при expose/resize, сохраняет input snapshots и
согласует foreground/background audio. Script/timers и import ждут worker.
Timeline приостановлен на безопасной границе: это отзывчивый native UI с фоновым
провайдером, а не полная async Flash resource/timeline semantics. Сохраняются
лимиты input FIFO и обработка переполнения. Progressive SWF decoding не добавлен.

Закрытие активного view отменяет/join загрузку, отбрасывает частичный ресурс,
освобождает GC pins всей очереди и завершает playlist со статусом 0. Native/provider
ошибки по-прежнему дают playback failure. Worker не получает VM/window pointers.
Во время startup и полной root-замены активного player view нет: fetch фоновый,
но встроенного progress window/startup close control нет. Filesystem читается на
owner. DNS/некооперативный код может задержать join, и runner не возвращается до
завершения workers. Для собственного startup UI используйте begin/poll/cancel/
release в event loop хоста, сохраняя borrowed данные до возврата release.

[Подробный C89-пример](../examples/player/background_loading/README.ru.md) явно
выбирает callback. Тест вводит настоящий SDL close из другого потока после первых
байтов child: отмена до завершения сервера, нет второго queued fetch, cleanup
успешен и живых jobs нет. Отдельно проверены normal/background HTTP/HTTPS
startup/child/form в interpreter/JIT и C executable. Это не foreign OS native window.

Итог серии: 86 выбранных native tests, 11 shared native-TLS, 9 shared libcurl,
3 no-provider metadata/job checks. Transfer implementation прошла UBSan со связанным
настоящим SDK/shutdown fixture; SDL/VM/crypto этим не инструментированы. Linux
ARM64/RISC-V64 и Windows x86_64 player/example слинкованы; Windows DLL C/C++98
consumers/transfer fixtures слинкованы, без запуска. Полная async loading,
прерывание DNS, foreign runtime/device и итоговая приёмка этапа 9 остаются открыты.


## Асинхронная доставка дочерних SWF и форм (v0.683)

`--async-loads --loads 8`, [fvm_desktop_run_source_async](../frontend/common/background.h#L46) и
[fvm_desktop_run_async](../frontend/common/background.h#L53) продолжают кадры, таймеры, ввод и GC во время сетевой
загрузки дочернего SWF или ответа loadVariables. Тот же
[`FVM_DesktopBackgroundLoader`](../frontend/common/background.h#L14) задаёт безопасный для worker провайдер и бюджеты.
Прежние структуры options/source/loader и синхронные API сохранены.
Одновременно выполняется один сетевой запрос; остальные сохраняют FIFO и
собственные базы адресов. Цель ожидающего запроса удерживается явным GC pin.

Worker публикует неизменяемые байты только после полного успешного fetch.
На безопасной точке основного потока плеер импортирует клип либо присваивает
переменные формы/вызывает onData, затем освобождает job и pin. Worker не обращается
к VM, окну или аудио. Интервал опроса завершения ограничен 5мс даже при низком FPS;
это не гарантия реального времени. Закрытие, предел кадров или ошибка отменяют
и join-ят работу до освобождения pins/контекста; частичные байты не импортируются.

`--background-loads` сохраняет ожидание на безопасной точке из v0.682. Флаги
взаимоисключающие; после `--` это имена файлов. Старт и замена всего root сохраняют
прежний фоновый жизненный цикл без активного окна; локальные файлы читаются
синхронно основным потоком. Progressive decoding и полный протокол событий
MovieClipLoader пока отсутствуют; сетевые ошибки/ошибки импорта завершают playback.
DNS и несотрудничающий провайдер могут задержать итоговый join.

[fvm_desktop_background_supported](../frontend/common/background.h#L58)() и `background_provider=yes/no` в `--version`
проверяют штатный worker-провайдер без запуска VM/окна/сети. Пользовательский
callback имеет отдельный контракт. Небезопасная старая глобальная инициализация
libcurl запрещена для worker; при отсутствии поддержки тесты явно пропускаются
с кодом77. [Самостоятельный пример C/AS](../examples/player/async_loading/README.ru.md)
и [кроссплатформенная сборка](SOCKET_TRANSPORT.ru.md). Генератор примера использует
только стандартную библиотеку Python, без незавершённых backend компиляторов.

В v0.683 прошли 91 выбранный нативный тест: HTTP/HTTPS interpreter/JIT,
закрытие/отмена, короткий предел кадров, работа таймеров/кадров и доставка onData
до дедлайна в ролике1FPS. Отрицательные проверки с ожиданием и неверными данными
обязаны завершаться ошибкой. Слинкованы player/example для Linux ARM64/RISC-V64
и Windows x86_64, а также потребители Windows DLL; чужие бинарники не запускались.
Это ограниченная проверка: этап9 и все девять этапов роудмапа остаются открытыми.

Дополнительно прошли 12 проверок shared-libcurl и 16 shared native-TLS.
C-код player/transfer прошёл UBSan на настоящем async HTTP сценарии; SDL, ядро VM
и криптобиблиотеки в этой проверке не инструментировались.

## Общий кооперативный дедлайн задания (v0.684)

[fvm_desktop_transfer_begin_timed](../frontend/common/transfer.h#L80) добавляет общий бюджет в миллисекундах без
изменения существующих options/view и прежнего begin без дедлайна. Ноль отключает
бюджет; максимум — [FVM_DESKTOP_TRANSFER_MAX_TIMEOUT_MS](../frontend/common/transfer.h#L14). Неверный бюджет сохраняет
*out и не запускает worker. Беззнаковое вычитание SDL ticks учитывает переполнение.
Бюджет включает работу провайдера со старта, а не только отдельные socket операции.

Истечение запрашивает кооперативную отмену: проверяется poll, sink, cancellation
callback и итоговая публикация. Поздний успешный ответ не публикует байты.
[FVM_DESKTOP_TRANSFER_TIMED_OUT](../frontend/common/transfer.h#L13) содержит [FVM_ERROR](../include/flashvm/flashvm.h#L45), без данных/адреса, с сохранением
received. Побеждает первая зафиксированная причина cancel/deadline; готовый view
не меняется. Pending может сохраняться после дедлайна, пока DNS или пользовательский
код не вернулся. Release всегда делает join: это не принудительное прерывание
и не разрешение освобождать borrowed userdata раньше времени.

Нативные тесты проверяют частичные байты, поздний игнорируемый успех, приоритет
ранней явной отмены, неверный timeout и прежние случаи заданий. Штатное поведение
плеера и отдельные I/O дедлайны провайдера не меняются.

[Наблюдение хоста и отмена старта](LOAD_MONITOR.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_desktop_background_loader_init` | function | [frontend/common/background.h:22](../frontend/common/background.h#L22) |
| `fvm_desktop_background_supported` | function | [frontend/common/background.h:58](../frontend/common/background.h#L58) |
| `fvm_desktop_http_fetch_controlled` | function | [frontend/common/http.h:41](../frontend/common/http.h#L41) |
| `fvm_desktop_http_transfer_fetch` | function | [frontend/common/http.h:52](../frontend/common/http.h#L52) |
| `fvm_desktop_run_async` | function | [frontend/common/background.h:53](../frontend/common/background.h#L53) |
| `fvm_desktop_run_background` | function | [frontend/common/background.h:39](../frontend/common/background.h#L39) |
| `fvm_desktop_run_source_async` | function | [frontend/common/background.h:46](../frontend/common/background.h#L46) |
| `fvm_desktop_run_source_background` | function | [frontend/common/background.h:31](../frontend/common/background.h#L31) |
| `fvm_desktop_shutdown` | function | [frontend/common/player.h:65](../frontend/common/player.h#L65) |
| `fvm_desktop_socket_fetch_controlled` | function | [frontend/common/socket_http.h:75](../frontend/common/socket_http.h#L75) |
| `fvm_desktop_socket_request_init` | function | [frontend/common/socket_http.h:69](../frontend/common/socket_http.h#L69) |
| `fvm_desktop_socket_transfer_fetch` | function | [frontend/common/socket_http.h:86](../frontend/common/socket_http.h#L86) |
| `fvm_desktop_transfer_active` | function | [frontend/common/transfer.h:117](../frontend/common/transfer.h#L117) |
| `fvm_desktop_transfer_begin` | function | [frontend/common/transfer.h:69](../frontend/common/transfer.h#L69) |
| `fvm_desktop_transfer_begin_timed` | function | [frontend/common/transfer.h:80](../frontend/common/transfer.h#L80) |
| `fvm_desktop_transfer_cancel` | function | [frontend/common/transfer.h:107](../frontend/common/transfer.h#L107) |
| `fvm_desktop_transfer_copy` | function | [frontend/common/transfer.h:95](../frontend/common/transfer.h#L95) |
| `FVM_DESKTOP_TRANSFER_MAX_TIMEOUT_MS` | macro / define | [frontend/common/transfer.h:14](../frontend/common/transfer.h#L14) |
| `fvm_desktop_transfer_options_init` | function | [frontend/common/transfer.h:63](../frontend/common/transfer.h#L63) |
| `fvm_desktop_transfer_poll` | function | [frontend/common/transfer.h:88](../frontend/common/transfer.h#L88) |
| `fvm_desktop_transfer_release` | function | [frontend/common/transfer.h:113](../frontend/common/transfer.h#L113) |
| `FVM_DESKTOP_TRANSFER_TIMED_OUT` | macro / define | [frontend/common/transfer.h:13](../frontend/common/transfer.h#L13) |
| `FVM_DesktopBackgroundLoader` | struct | [frontend/common/background.h:14](../frontend/common/background.h#L14) |
| `FVM_DesktopTransfer` | struct | [frontend/common/transfer.c:14](../frontend/common/transfer.c#L14) |
| `FVM_DesktopTransferFetch` | callback typedef | [frontend/common/transfer.h:27](../frontend/common/transfer.h#L27) |
| `FVM_DesktopTransferOptions` | struct | [frontend/common/transfer.h:39](../frontend/common/transfer.h#L39) |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `FVM_NetControl` | struct | [ports/network/socket.h:24](../ports/network/socket.h#L24) |
| `FVM_SocketHTTPRequest` | struct | [frontend/common/socket_http.h:61](../frontend/common/socket_http.h#L61) |
<!-- source-links:end -->
