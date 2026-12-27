# Наблюдение хода записи TCP в SWF 13

[English](README.md) · [Руководство OutputProgressEvent](../../../doc/AVM2_OUTPUT_PROGRESS.ru.md)

[OutputProgressMovie.as](OutputProgressMovie.as) проверяет явное событие,
копирует данные Number, затем открывает Socket на loopback. После `connect`
записывается трёхбайтовая строка UTF-8 и четырёхбайтовое целое big-endian.
До flush счётчик включает буфер VM; после flush рабочий поток владеет копией.
По завершении владелец получает `outputProgress`, закрывает соединение и
повторно соединяется один раз, чтобы продемонстрировать сброс счётчиков.

Независимый тест ASC подставляет свой временный порт loopback вместо 32123,
компилирует с оптимизацией и без неё и сверяет семь переданных байтов.
Проверяются оба движка и исторические границы профиля. Пример не предназначен
для соединения с внешними серверами.

Требуются OS_PORTS, настроенный независимый SDK ASC
(`FVM_RUFFLE_ASC_ROOT`), Python 3 и Java. В каталоге сборки FlashVM:

```sh
cmake --build . --target flashvm_tests_avm2_output_progress
ctest -V -R '^flashvm_tests_avm2_output_progress$'
```

Ожидаемая итоговая трасса: `sent 1 true 0` / `sent 2 true 0`, затем
`closed 0`. Частичные события могут объединяться. Сервер loopback проверяет
точные байты и EOF; запрет или отказ соединения не считается успехом.
Сгенерированные ABC и SWF не добавляются в Git.

API: [Socket/flush/close](../../../doc/AVM2_SOCKET.ru.md),
[OutputProgressEvent/bytesPending/bytesTotal](../../../doc/AVM2_OUTPUT_PROGRESS.ru.md),
[хост fvm_avm2_socket_pending](../../../doc/FVM_AVM2_SOCKET_PENDING.ru.md),
[выбор профиля](../../../doc/AVM2_API_PROFILE.ru.md). При close рабочий поток
отменяется и освобождается после завершения. Объектами гостя он не владеет.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm2_socket_pending` | function | [include/flashvm/avm2_socket.h:27](../../../include/flashvm/avm2_socket.h#L27) |
<!-- source-links:end -->
