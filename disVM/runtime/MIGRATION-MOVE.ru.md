# migration-move

[English](MIGRATION-MOVE.md) · [Справочник по переносу](MIGRATION.ru.md) · [Рабочие примеры](../examples/live-migration/README.ru.md)

```text
migration-freeze PID
migration-state PID
migration-move PID SEQUENCE NAME.dis
migration-progress 0
```

Это команды приватного отладчика. Источник уже должен работать с
`--native-spawn --migration-source` под `--styx-mount-fd` или другим
двусторонним маунтом. Получатель резервирует `NAME.dis` командой
`--persistent --receive-for-transfer` на выданном соединении.

`PID` — корень задачи Dis в текущей сессии отладчика. `migration-freeze`
запрашивает остановку каждого резидента. После ответа `ready=true` вызовите
`migration-state` для получения согласованного снимка. `SEQUENCE` — номер
остановки из этого ответа. `NAME.dis` — имя в каталоге программ маунта.

`migration-move` возвращается после постановки переноса в очередь.
Перенос удерживает существующий контекст Styx и открытые дескрипторы.
Он отправляет данные, ждёт подготовки, проверяет ту же остановленную группу,
завершает источник и отправляет команду запуска. Исходные выдачи
дескрипторов и переменных остаются доступны во время работы получателя.

`migration-progress 0` возвращает `uploading`, `preparing`, `retiring`,
`committing` или окончательный результат. Суффикс `refused` означает отказ
до завершения источника. `destination-failed` означает подтверждённую
ошибку получателя после завершения источника. `uncertain` требует проверки
получателя. `completed` означает подтверждённое завершение на получателе.
Итог кратковременно доступен после завершения получателя.

Скрипт [migrate.py](../examples/live-migration/migrate.py) выполняет эти
команды с параметром `--mounted`. [Реализация](migration/mounted.c)
использует существующий контекст клиента и `styxdisupload`.
