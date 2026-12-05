# Запуск загруженного терминала на выбранном устройстве FlashVM

[English](UPLOAD.md) · [Устройство VFS](../../../disVM/runtime/FLASHVM-DEVICE.ru.md) · [Справочник команды](../../../disVM/runtime/STYX-FLASHVM-SERVE-FD.ru.md)

## Проверка на одном компьютере

Соберите [байткод парного терминала](README.ru.md#сборка). Нужны `disvm`
с нативным SDK, нативный компилятор Limbo и `flashvm_styx_player` с SDL2.
Сценарий Python 3 использует отдельные процессы, рабочие каталоги и
TCP-соединения loopback. `SDL_VIDEODRIVER=dummy` позволяет выполнить пример
без физического экрана.

```sh
SDL_VIDEODRIVER=dummy python3 launch-upload.py /путь/к/disvm \
  /путь/к/flashvm_styx_player /путь/к/limbo-native \
  --directory /output/terminal --screen peer --capture peer.ppm
```

Выберите `--screen sender` для плеера отправителя, `--screen receiver` для
плеера получателя или `--screen peer` для третьей стороны. Флаг `--jit`
включает JIT в DisVM и FlashVM. По умолчанию работают интерпретаторы.
`--window` показывает окно выбранного плеера при доступном видеовыводе SDL.

Сценарий запускает три плеера. Экспорты получателя и третьей стороны
монтируются в `/screens/receiver` и `/screens/peer`. В варианте `sender`
отправитель монтирует свой экспорт в `/offered-screen` и привязывает его к
своему `/.vfs`, доступному задаче через сессию запуска. Сценарий один раз
загружает `terminal.dis` под именем `job.dis`. [`uploaded-caller.b`](uploaded-caller.b) сначала
проверяет отказ запуска, если устройства нет. Затем он дважды вызывает
`Vfsnative.run("/peer/programs/job.dis")` и проверяет код завершения. В каждой
задаче [`terminal.b`](terminal.b) загружает SWF в `/rpc/.upload`, подключает
обычные каналы ввода и вывода, затем пишет `start` в `/rpc/.state`. Он
проверяет два ответа Unicode от [`terminal.as`](terminal.as).

Сценарий проверяет итоговый кадр выбранного плеера и отсутствие воспроизведения
на остальных. Сообщение об успехе начинается с `PASS` и содержит выбранную
роль. `--capture` сохраняет проверенный PPM. После прогона сценарий завершает
дочерние процессы и удаляет временные рабочие каталоги.

## Подключение отдельных машин

У плеера запустите `flashvm_styx_player --fd PLAYER_END --window` либо
используйте работающий демон FlashVM. В примере подключённый дескриптор
экспорта имеет номер `3`, а конец потока к плееру для DisVM имеет номер `4`.
Подключённые потоки передаёт оператор.

```sh
disvm --styx-flashvm-serve-fd 3 --player-fd 4
```

У получателя поместите `terminal.swf` в рабочий каталог. Дескриптор `3` здесь
принимает соединение запуска отправителя, а дескриптор `4` подключён к
экспорту плеера. `owner.dis` задаёт основной образ получателя. Загруженная
задача занимает отдельный слот `job.dis`.

```sh
disvm --styx-serve-fd 3 --persistent \
  --receive-as job.dis --flashvm /screens/lab \
  --library-fd 4 --library-at /screens/lab \
  -- --native-spawn owner.dis
```

У отправителя передайте `--upload terminal.dis job.dis` в [обычной команде
маунта](../../../disVM/examples/ram-launch/README.ru.md). Вызовите в Limbo
`Vfsnative.run("/peer/programs/job.dis")` или запустите смонтированный образ
из Inferno sh. Для другого слота передайте в `--flashvm` путь другого
устройства. По окончании закройте сессию загрузки, чтобы освободить её
файлы RAM и маунты получателя.
