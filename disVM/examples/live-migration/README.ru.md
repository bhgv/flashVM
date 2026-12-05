# Перенос работающей программы Dis

[English](README.md) · [Справочник по переносу](../../runtime/MIGRATION.ru.md) · [Загрузка в RAM через Styx](../ram-launch/README.ru.md)

Источник останавливается перед инструкцией Dis и передаёт исходный образ
`.dis` вместе с состоянием резидента. Получатель подготавливает продолжение
в памяти. Когда источник завершился, получатель продолжает с сохранённой
инструкции. Пример проверяет возврат из уже начатого вызова, состояние
вызывающего кадра и циклическую запись, на которую ссылаются оба кадра.

## Запустить пример

Из корня репозитория, с собранными DisVM и нативным компилятором Limbo:

```sh
python3 disVM/runtime/test_migration_resume.py /path/to/disvm /path/to/limbo-native disVM/upstream/module
```

Пример соединяет два процесса DisVM выданным TCP-потоком. Он переносит
работающий массив размером больше 8 МиБ, проверяет паузу на обоих концах
во время подготовки и один раз запускает продолжение. Получатель открывает
точный образ `.dis` через свою VFS и записывает результат в существующий
файл на стороне провайдера.

- [resume.b](resume.b) содержит переносимую программу.
- [activate.b](activate.b) выполняет подготовку и запуск через `Vfsnative.runargs`.
- [migrate.py](migrate.py) управляет уже работающим источником Linux через приватный сокет отладчика.

## Перенос по существующему маунту

Передайте каждому хосту соответствующий конец одного подключённого потока
как дескриптор 3. Сначала запустите слушатель получателя и зарезервируйте
имя слота.

```sh
disvm --styx-serve-fd 3 --persistent --receive-for-transfer moved.dis -- --native-spawn owner.dis
```

В рабочем каталоге источника запустите программу через обычный двусторонний
маунт с включённым захватом состояния. PID Dis виден в ответе `list 0`
приватного отладчика.

```sh
disvm --styx-mount-fd 3 -- --debug /path/to/source.sock --native-spawn --migration-source job.dis
python3 disVM/examples/live-migration/migrate.py --debug /path/to/source.sock --pid 1 --mounted moved.dis
```

[Команда переноса по маунту](../../runtime/MIGRATION-MOVE.ru.md) держит
соединение источника открытым до завершения получателя. Она удерживает
существующие выдачи Styx и подготавливает продолжение в RAM до завершения
исходной задачи.

```sh
python3 disVM/runtime/test_migration_resources.py /path/to/disvm /path/to/limbo-native disVM/upstream/module
```

Тест запускает две DisVM и сам подготавливает соединения и файлы. Он проверяет
общий буфер канала и сохранение PID потомка в [group.b](group.b), ту же позицию файла, TCP-соединение и
выданную переменную в [resources.b](resources.b), а также подходящую библиотеку
Styx в [librarymove.b](librarymove.b). Сценарий [capmove.b](capmove.b)
продолжает двустороннюю `Terminal.Session`, открывает ещё один дескриптор
по исходной выдаче VFS и меняет ту же целочисленную переменную, которая
доступна через `/.prog/.self/.var` и принятый маунт `/.vfs`. К штатному потоку Terminal подключён
тестовый TCP-клиент. Каждый сценарий выполняется на источнике с интерпретатором
и с включённым JIT.

## Перенос ожидающей программы

[Пример с каналами](channelwait.b) оставляет в очередях локальные SEND,
RECV и ALT. Две ожидающие отправки должны прийти в порядке постановки в одну
очередь. [nativewait.b](nativewait.b) проверяет сокет с уже начатым чтением
и запись, ограниченную приёмным буфером. Получатель продолжает работу с тем
же TCP-соединением.

```sh
python3 disVM/runtime/test_migration_waits.py /path/to/disvm /path/to/limbo-native disVM/upstream/module
```

Для двух Linux-машин соберите `channelwait.b` в `channelwait.dis` на
источнике и [styx-owner.b](../remote-scalar/styx-owner.b) в `owner.dis`
на получателе. Передайте Limbo каталоги включения `disVM/upstream/module`
и `disVM/module`. Передайте обеим VM подключённые дескрипторы по схеме
[переноса по маунту](#перенос-по-существующему-маунту). В рабочем каталоге
получателя создайте файлы, по которым возобновлённая программа узнает,
что пора доставить сообщения и записать результат.

```sh
touch deliver finish provider-result.txt
disvm --styx-serve-fd 3 --persistent --receive-for-transfer waits.dis -- --native-spawn owner.dis
```

Запустите программу в рабочем каталоге источника, где пока нет файлов
`second`, `deliver` и `finish`.

```sh
disvm --styx-mount-fd 3 -- --debug "$PWD/source.sock" --native-spawn --migration-source channelwait.dis
```

После `waiting job started` убедитесь через отладчик, что последний
созданный резидент ждёт на SEND. Создайте `second` в каталоге источника
и дождитесь, пока другой отправитель дойдёт до SEND. Запустите
[перенос по маунту](../../runtime/MIGRATION-MOVE.ru.md) с PID корневого
резидента и аргументом `--mounted waits.dis`. Получатель запишет
`exact local waits` в `provider-result.txt`. По завершении удалите файлы примера.

## Сохранение выдачи VFS FlashVM

[playerlink.b](playerlink.b) получает узел `.state` парного плеера через
`Vfsexport.capture`. Программа удерживает выдачу, пока источник переносит
продолжение по второму маунту Styx. Получатель открывает тот же узел по этой
выдаче и после чтения ответа FlashVM пишет `same player after transfer`
в файл в своём рабочем каталоге.

Запустите проверку с собранными DisVM и плеером FlashVM и нативным
компилятором Limbo. Тест запускает три процесса и подключает их по TCP
на loopback.

```sh
python3 disVM/runtime/test_migration_transport.py /path/to/disvm /path/to/flashvm_styx_player /path/to/limbo-native disVM/upstream/module
```

Для запуска на выданных соединениях зарезервируйте `moved.dis` на получателе,
как в примере выше. На источнике передайте дескриптор 3 для плеера и
дескриптор 4 для получателя. Для переноса выберите маунт получателя.

```sh
disvm --styx-mount-fd 3 --at /rpc --library-bidir-fd 4 --library-at /transfer \
    --migration-at /transfer -- --debug /path/to/source.sock --native-spawn --migration-source playerlink.dis
```

Соберите `playerlink.b` компилятором Limbo с каталогами включения
`disVM/upstream/module` и `disVM/module`. Создайте `proceed` и
`provider-result.txt` в каталоге получателя. После `mounted primary player ready`
запустите [перенос по маунту](../../runtime/MIGRATION-MOVE.ru.md) с PID источника
и аргументом `--mounted moved.dis`. По завершении удалите эти два файла.

## Сохранение открытого терминала FlashVM

[pairedmove.b](pairedmove.b) загружает SWF примера и подключает два локальных
канала. Первый ответ подтверждает, что фильм уже работает. Источник
отправляет ещё один кадр и ждёт файл, который есть в рабочем каталоге
получателя. После переноса программа принимает ожидавший ответ и обменивается
ещё одним кадром с тем же фильмом. В каталоге получателя появляется строка
`same terminal after transfer`.

Соберите `terminal.swf` по [инструкции к парному примеру](../../../ide/examples/paired-terminal/README.ru.md).
Передайте собранный SWF последним аргументом существующего теста. Скрипт
создаёт оба соединения и проверяет сценарий с JIT и интерпретатором.

```sh
python3 disVM/runtime/test_migration_transport.py /path/to/disvm /path/to/flashvm_styx_player /path/to/limbo-native disVM/upstream/module /path/to/terminal.swf
```

При запуске с выданными соединениями замените `playerlink.dis` на
`pairedmove.dis` в предыдущих командах с двумя маунтами. Положите собранный
SWF в рабочий каталог источника, а `proceed` и `provider-result.txt`
в рабочий каталог получателя. После строки `mounted paired player ready`
запустите `migrate.py --mounted moved.dis` с PID источника. Тестовый скрипт
после проверки освобождает временные файлы и закрывает все три процесса.

Тот же терминал можно перенести два раза подряд, используя первого
получателя как следующий источник. Контроллеры на предыдущих хостах
продолжают передавать трафик исходного терминала.

```sh
python3 disVM/runtime/test_migration_hops.py /path/to/disvm /path/to/flashvm_styx_player \
    /path/to/limbo-native disVM/upstream/module /path/to/terminal.swf
```

## Проверка состояния и восстановления после обрыва

Задайте `PACKAGE` как абсолютный путь к установленному каталогу `disvm-editor`.
Запустите проверки из корня репозитория. Каждая собирает свои примеры Dis,
использует временные рабочие каталоги и проверяет интерпретатор и JIT.

```sh
python3 disVM/runtime/test_migration_cases.py "$PACKAGE/disvm" "$PACKAGE/limbo-native" disVM/upstream/module
python3 disVM/runtime/test_migration_disconnect.py "$PACKAGE/disvm" "$PACKAGE/limbo-native" disVM/upstream/module
```

- [handler-move.b](handler-move.b) останавливается внутри обработчика исключения. Получатель выводит `local exception 42` из сохранённого состояния.
- [filetables.b](filetables.b) использует дескриптор 15 для разных файлов в двух процессах. Получатель читает следующий байт из обоих файлов, а родитель завершает потомка по сохранённому PID. Результат — `independent descriptor tables`.
- [proxy-move.b](proxy-move.b) сохраняет две ссылки на канал, возвращённый провайдером. Получатель принимает ожидавшее значение и обменивается новым с тем же провайдером. Результат — `same provider channel`.

Первая проверка обрывает соединение до получения разрешения на запуск.
Исходные процессы продолжают с сохранённых инструкций. Вторая проверка
теряет положительное подтверждение запуска. Источник остаётся на паузе
в `held` и отклоняет `continue`. См. [обрыв во время переноса](../../runtime/MIGRATION-MOVE.ru.md#обрыв-переноса).

## Выбор режима после обрыва

Чтобы задача завершилась через 30 секунд после того, как получатель
обнаружил закрытие соединения, добавьте параметр к переносу по маунту.

```sh
python3 disVM/examples/live-migration/migrate.py --debug /path/to/source.sock \
    --pid 1 --mounted moved.dis --stop-after-disconnect 30
```

Без этого параметра задача продолжает работать как местное приложение
на получателе. Значение `0` запрашивает завершение сразу после обрыва.
Временная загрузка освобождается после закрытия VFS сессии и снятия
ссылок подготовки.

```sh
python3 disVM/runtime/test_migration_lifecycle.py "$PACKAGE/disvm" "$PACKAGE/limbo-native" disVM/upstream/module
```

[disconnect.b](disconnect.b) создаёт потомка уже на получателе.
Проверка обрывает TCP после запуска и подтверждает, что потомок и локальный
исполняемый образ доступны при самостоятельной работе. Она также проверяет
немедленное завершение, задержку и штатный выход до истечения таймера.
Таймаут и время жизни файлов описаны в
[справочнике](../../runtime/MIGRATION-MOVE.ru.md#работа-получателя-после-обрыва).

## Перенос открытого DesktopIDE

Соберите пакет `disvm-editor` и сохраните соответствующий каталог сборки
`paired-flashvm`. Штатная команда сборки создаёт оба каталога.

```sh
./build-workspace.sh --backend cmake --projects disvm-editor
PACKAGE="$PWD/out/disvm-editor"
python3 ide/tests/check_desktop_migration.py "$PACKAGE" "$PACKAGE/disvm" "$PWD/build/workspace/paired-flashvm"
```

Проверка запускает штатный DesktopIDE и его плеер FlashVM. Она переносит
задачу DisVM, посылает клавиатурные события в исходное окно SDL, сохраняет
документ и закрывает IDE. Ожидается `after-move original` у получателя и
`original` в файле источника. Процессы соединяются по TCP на loopback.

Для рабочего стола, загруженного в RAM и запущенного на внешнем устройстве,
используйте тот же пакет и каталог сборки.

```sh
python3 ide/tests/check_uploaded_desktop_migration.py "$PACKAGE" "$PACKAGE/disvm" "$PWD/build/workspace/paired-flashvm"
```

Отправитель загружает `desktop-paired.dis` в RAM первой DisVM. Она запускает
IDE с `--flashvm /screens/editor`, выбирая отдельный экспорт
[устройства FlashVM](../../runtime/FLASHVM-DEVICE.ru.md). Проверка снимает
задачу, пока редактор ждёт ввода в именованном канале, и переносит её в
конечную DisVM. В исходное окно SDL поступают ввод и команда «Сохранить как».
На конечном получателе должен появиться `moved-note.b` с текстом `after-move `.
То же окно подтверждает закрытие. Пример использует отдельные процессы,
рабочие каталоги и соединения TCP loopback.

При запуске на двух хостах оставьте FlashVM на источнике. Запустите
получателя из его рабочего каталога по схеме
[переноса по маунту](#перенос-по-существующему-маунту). Исходному DisVM
передайте подключённый дескриптор 3 для местного плеера и дескриптор 4
для получателя. Запустите его из рабочего каталога источника.

```sh
"$PACKAGE/disvm" --styx-mount-fd 3 --at /rpc --assets "$PACKAGE" --document /move-note.b \
    --library-bidir-fd 4 --library-at /transfer --migration-at /transfer -- \
    --debug "$PWD/source.sock" --native-spawn --migration-source "$PACKAGE/desktop-paired.dis"
```

Откройте документ перед `migrate.py --mounted moved.dis` с PID корневого
процесса. Оставьте плеер и исходный контроллер запущенными. Измените и
сохраните документ в том же окне и проверьте файл в рабочем каталоге
получателя. Плеер и пакет описаны в [руководстве по парной IDE](../../../ide/DESKTOP-PAIRED.ru.md).

## Использовать выданное соединение

Запустите источник с приватным сокетом отладчика. Рабочий каталог и путь к
`.dis` принадлежат исходной VM.

```sh
disvm --debug /path/to/source.sock --native-spawn --migration-source /path/to/long-running.dis
```

На получателе передайте один конец выданного соединения дескриптором 3.
В роли `owner.dis` используется существующий загрузочный образ слушателя Styx.

```sh
disvm --styx-serve-fd 3 --persistent --receive-for-transfer continuation.dis -- --native-spawn owner.dis
```

На отправителе соберите `activate.dis`. Команды выполняются из корня
репозитория. Дескриптор 3 на отправителе содержит другой конец соединения.

```sh
limbo-native -I "$PWD/disVM/upstream/module" -I "$PWD/disVM/module" \
    -o "$PWD/activate.dis" "$PWD/disVM/examples/live-migration/activate.b"
python3 disVM/examples/live-migration/migrate.py --debug /path/to/source.sock \
    --pid 1 --carrier 3 --activate "$PWD/activate.dis"
```

Возьмите PID Dis из ответа `list 0` приватного отладчика. Скрипт ждёт
подтверждения подготовки, завершает источник и подтверждает завершение его
процесса ОС перед отправкой команды запуска. Снимок хранится в анонимном
файле RAM. Для примера создайте `provider-result.txt` в рабочем каталоге
получателя до запуска слушателя.

Отдельное выданное имя можно использовать для подготовки только кода.
[stage.b](stage.b) показывает этот вызов через `Vfsnative.run`.
