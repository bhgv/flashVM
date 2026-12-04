# Ограниченные HTTP GET перенаправления (v0.690)

[English](HTTP_REDIRECTS.md) · [Socket-транспорт](SOCKET_TRANSPORT.ru.md) ·
[Наблюдение загрузок](LOAD_MONITOR.ru.md).

[fvm_desktop_http_policy_init](../frontend/common/http_policy.h#L34) инициализирует [FVM_DesktopHTTPPolicy](../frontend/common/http_policy.h#L23): без redirects,
connect 10с / total 30с, штатный trust. Явные native callbacks [fvm_desktop_socket_fetch_policy](../frontend/common/socket_http.h#L99)
и [fvm_desktop_socket_transfer_policy](../frontend/common/socket_http.h#L109) требуют policy в userdata; worker-вариант также
заимствует [FVM_NetControl](../ports/network/socket.h#L24). Старые socket options/controlled requests/callbacks сохранены.

max_redirects=0..[FVM_HTTP_REDIRECT_MAX](../frontend/common/http_policy.h#L7) (8), connect_ms>0 и <=total_ms,
total_ms<=[FVM_NET_MAX_MS](../ports/network/socket.h#L9) (120с), необязательный ca_file. Неверная policy не запускает I/O.
Общий монотонный бюджет включает все hops/headers/body и прошедшее время DNS;
переполнение ticks учтено. DNS/CA/user callbacks принудительно не прерываются.
Job deadlines и отмена хоста по-прежнему действуют на всю цепочку.

Обработчики загрузки ресурсов следуют за ответами GET с кодами 301/302/303/307/308. Единственный непустой Location разрешается относительно
текущего URL строгим ASCII HTTP(S) resolver. Работают относительные пути, query и authority.
Credentials, controls, пробелы, неверные escapes и посторонние схемы отклоняются до
следующего соединения. HTTPS→HTTP запрещён. Другой origin разрешён в заданных пределах:
это транспортная политика хоста, не реализация Flash sandbox/domain authorization.

Промежуточные тела не передаются sink и не ожидаются; соединение закрывается после
ограниченных headers. Missing/duplicate/overlong Location, прочие 3xx, self-reference
и исчерпание hop budget дают отказ. Циклы из нескольких URL ограничены тем же бюджетом;
постоянного redirect cache нет. При ошибке конечной передачи sink мог получить частичные
байты: их надо отбросить. Точный sink status сохраняется. Resolved не меняется до полного
успеха, затем содержит конечный canonical URL без fragment.

Native regression использует независимые raw HTTP ответы, binary NUL, все пять statuses,
relative/query/authority/other-host, ошибочные headers/URI, disabled/overflow limits,
loops, sink failure, timeout/cancel. Прежние URL/framing тесты проходят. Полная browser/
Flash сеть, foreign runtime/device acceptance не заявляются.

Нормативная ссылка: [RFC9110, Location и redirects](https://www.rfc-editor.org/rfc/rfc9110.html#section-10.2.2).

## Аналогичный libcurl-профиль и проверяемый TLS (v0.688)

[fvm_desktop_http_fetch_policy](../frontend/common/http.h#L68) и [fvm_desktop_http_transfer_policy](../frontend/common/http.h#L78) используют те же
policy/URI/chain loop, что socket-провайдер. Worker требует linked SDK с thread-safe
global APIs. libcurl сам redirects не выполняет: ограниченный header callback
останавливает передачу до промежуточного тела, следующий hop проверяется явно.
Этот профиль отключает environment proxies; authentication/cookies/decompression
не добавлены. Старые curl callbacks сохраняют прежнее поведение.

ca_file применяется к каждому TLS hop через verified trust API; null оставляет
штатные defaults провайдера. Проверка peer/hostname не отключается. Тест с локальным
временным CA проверяет HTTP→HTTPS, HTTPS→HTTPS, неверный сертификат на следующем
hop и запрет HTTPS→HTTP до обращения к plain-server. Оба провайдера проходят один
raw HTTP regression и TLS chain tests. Старые callbacks по-прежнему отвергают
redirects. DNS/CA/provider code могут задержать cleanup; hard preemption и полная
Flash/browser policy не заявляются.

## Player/IDE и консоль (v0.689)

[fvm_desktop_network_policy_init](../frontend/common/network_loader.h#L16) доступен в host SDK даже без провайдера.
[fvm_desktop_run_source_network](../frontend/common/network_loader.h#L27) и [fvm_desktop_run_network](../frontend/common/network_loader.h#L35) объединяют обязательные
HTTP policy и load monitor со штатным worker-провайдером. Layout старых options/
source/loader/monitor сохранён. Неверные policy/monitor отклоняются до I/O/callback/
window. Без провайдера local/memory работают, network input не поддержан.
Observer stop завершает весь playlist.

`--redirects N` принимает строгий integer 0..8, требует --async-loads либо
--background-loads. Missing/duplicate/negative/fractional/out-of-range дают отказ до
запуска; после -- это буквальное имя файла. CLI выбирает тот же C policy runner,
сохраняя --load-timeout/--load-progress. Без opt-in redirects по-прежнему запрещены.
Конечный URL становится source base фильма, включая потомков memory-root и root
replacement. max_loads считает логические ресурсы; у HTTP hops отдельный лимит.

[Пояснённый C/server пример](../examples/player/redirect_loading/README.ru.md)
проверяет четыре ресурса/восемь запросов, перенесённые root/child/forms. Реальный
плеер проверен interpreter/JIT, waiting/async, native HTTPS, C source/memory,
stop-before-I/O, неверная policy и прежний no-redirect negative control.
Это ограниченные GET загрузки, не полные Flash network APIs.

## Переадресация запросов ActionScript

Встроенные поставщики настольного плеера используют эту же политику для
POST из `LoadVars.sendAndLoad()` и `XML.sendAndLoad()`. При 301, 302 и 303
следующий запрос использует GET без пользовательских заголовков и тела.
Смена метода позволяет повторно обратиться к тому же URL. При 307 и 308
следующий запрос сохраняет исходные заголовки и тело при совпадении схемы,
имени узла и фактического порта. При смене источника ответ 307 или 308
завершает загрузку до отправки скопированного POST по новому адресу.

Получатель получает один итоговый код перед обработчиком данных.
Промежуточные коды и тела пропускаются. Если политика остановила
переадресацию, её код становится итоговым. Если следующий запрос начался
и получил только информационные ответы или вовсе остался без ответа,
итоговым становится ноль. [Запросы ActionScript](AVM1_XML_DATA.ru.md) · [Общая реализация](../frontend/common/http_redirect.c)

## Явный trust-файл из консоли (v0.690)

`--http-ca-file PATH` выбирает тот же network-policy runner и заимствует непустой
ограниченный путь PEM. Требует --async-loads либо --background-loads; duplicate/
missing/empty paths дают argument error. Redirects автоматически не включаются.
PEM применяется к каждому TLS соединению, peer/hostname проверки обязательны.
Missing/unreadable/untrusted файл завершает playback до импорта байтов. Local source
не открывает trust-файл, пока действительно не запрошен HTTPS.

```sh
./build-redirect/frontend/flashvm_player --async-loads --redirects 3 --http-ca-file /path/to/ca.pem --loads 4 --frames 700 --fps 1000 --mute https://example.test/start.swf
```

C/IDE задаёт policy.ca_file непосредственно. Только пример читает FLASHVM_CA_FILE
до runner entry; SDK не читает эту custom environment variable и не меняет global
trust state. Путь/provider SDK живут неизменными до joined return. Native и libcurl
тесты используют явный файл вместо зависимости от ambient system CA variables.
Проверены полные redirected HTTP/HTTPS, HTTPS без redirects, missing trust, C/memory
origin и CLI argument failures. Curl SDK без HTTPS явно пропускает TLS-only tests;
поддержка TLS для него не заявляется.

## Проверка серии

Выбранный native run содержит 99 проверок: 98 прошли сразу, loading example прошёл
после восстановления потерянного execute-бита у build artifact. Четыре redirect
HTTP/TLS/player теста повторно проходят на финальных исходниках. Shared native-TLS:
24 проверки; shared libcurl: 20 и повторные четыре redirect проверки. Также прошли три ABI/metadata/job проверки без провайдера. C-only UBSan
охватывает player/transfer, native HTTP framing, URI/redirect и часы на реальных
HTTP/TLS, interpreter/JIT и C/memory playback fixtures. VM, SDL, native socket/TLS
primitives и OpenSSL в этом probe не инструментированы; whole-process leak/
ThreadSanitizer не заявляется.

Player и новый C пример cross-link для Linux ARM64/RISC-V64 и Windows x86_64.
Windows DLL и C/C++98 ABI/source-policy consumers слинкованы. Чужие бинарники не
запускались. Комментарии/API tables примера, source links и сортировка каталога
проверены. Это ограниченный transport/player результат: полная Flash семантика
и все девять этапов, включая stage9 native platform/device acceptance, открыты.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_desktop_http_fetch_policy` | function | [frontend/common/http.h:68](../frontend/common/http.h#L68) |
| `fvm_desktop_http_policy_init` | function | [frontend/common/http_policy.h:34](../frontend/common/http_policy.h#L34) |
| `fvm_desktop_http_transfer_policy` | function | [frontend/common/http.h:78](../frontend/common/http.h#L78) |
| `fvm_desktop_network_policy_init` | function | [frontend/common/network_loader.h:16](../frontend/common/network_loader.h#L16) |
| `fvm_desktop_run_network` | function | [frontend/common/network_loader.h:35](../frontend/common/network_loader.h#L35) |
| `fvm_desktop_run_source_network` | function | [frontend/common/network_loader.h:27](../frontend/common/network_loader.h#L27) |
| `fvm_desktop_socket_fetch_policy` | function | [frontend/common/socket_http.h:99](../frontend/common/socket_http.h#L99) |
| `fvm_desktop_socket_transfer_policy` | function | [frontend/common/socket_http.h:109](../frontend/common/socket_http.h#L109) |
| `FVM_DesktopHTTPPolicy` | struct | [frontend/common/http_policy.h:23](../frontend/common/http_policy.h#L23) |
| `FVM_HTTP_REDIRECT_MAX` | macro / define | [frontend/common/http_policy.h:7](../frontend/common/http_policy.h#L7) |
| `FVM_NET_MAX_MS` | macro / define | [ports/network/socket.h:9](../ports/network/socket.h#L9) |
| `FVM_NetControl` | struct | [ports/network/socket.h:24](../ports/network/socket.h#L24) |
<!-- source-links:end -->
