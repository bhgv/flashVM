# Типизированные значения Limbo в именованном канале StyxRPC

С версии 0.2015 `Styxnamed.open` принимает жетон частного канала и открывает тот же FIFO, что `new Channel(token)` в ActionScript. [Обмен AS ↔ Limbo](../../lib/styxrpc/tests/flashvm/PRIVATE_CHANNEL.ru.md).

[English](STYX-NAMED-VALUES.md) · [Объявления транспорта](../module/styxnamed.m) · [Объявления значений](../module/styxvalue.m) · [Протокол](../../lib/styxrpc/reference/named_channel.ru.md)

Типизированные каналы байтов используют [Styxnamed.pack](styx-named-api/pack.ru.md) / [Styxnamed.unpack](styx-named-api/unpack.ru.md).

[Доступ через table](STYX-NAMED-TABLE.ru.md) даёт члены общей ячейки через точку и квадратные скобки.

Используйте [Table.capture](styx-named-api/table_capture.ru.md) для передачи живого пути с типами ключей из Limbo. [Cell.at](styx-named-api/at.ru.md) добавляет ключи с приведением десятичной записи в индекс. Тот же канал переносит такие аренды из ActionScript.

Один канал в парном пространстве имён принимает сообщения разных
типов. Подключите `sys.m` и `styxnamed.m`, загрузите `styxnamed.dis`
и вызовите `init()`. Для встречи используйте [`open(path)`](styx-named-api/open.ru.md).
Для FIFO вызовите [`openrecord(path, slots, Styxnamed->MixedRecords)`](styx-named-api/openrecord.ru.md)
с числом слотов 1–8. Обе стороны указывают
одно имя и одну ёмкость. Ссылка из очереди действует до принятия
после закрытия порта отправителя и исходного fid ячейки.

`RecordMessage` — это pick ADT со скалярными вариантами Limbo.
Вариант `Reference` несёт живое представление Table. Для обычной
ячейки вызовите `shareval` и `cell.view()`, для экспорта
[Styxmodref](STYX-MODULE-REFS.ru.md) используйте `project`.
Вариант `Typed` несёт [граф или коллекцию](#смешанный-граф-с-живыми-слотами),
`Framed` — полную S-запись, `Bytes` — её тело. Выполняйте операции
одного порта или ячейки последовательно. Отправка ждёт слот FIFO или
читателя, приём ждёт кадр. Нативное чтение спит до готовности или отмены.
Другие гостевые процессы продолжают работу на собственных fid.

## Байтовые кадры

Метод `send` упаковывает значение или тело и передаёт одно сообщение.
Готовая запись проходит целиком. В смешанном режиме `recv()` возвращает
распакованное значение. Аргумент `Styxnamed->RawRecords` выдаёт полную
запись, а `Styxnamed->ByteRecords` — только тело с метаданными.

```limbo
# named инициализирован, RecordMessage импортирован из named.
port := named->openrecord("/demo", 1, Styxnamed->MixedRecords);
port.send(ref RecordMessage.Textval("OK"));
wire := port.recv(Styxnamed->RawRecords);
port.send(wire);
decoded := port.recv();
port.close();
```

`wire` имеет вариант `Framed` с исходными CRC и тегом.
`decoded` содержит `Textval("OK")`. См. [RecordPort.send](styx-named-api/record_send.ru.md)
и [RecordPort.recv](styx-named-api/record_recv.ru.md).

Передавайте графы и векторы через `RecordMessage.Typed`. Для просмотра запросите
полную запись с флагом `RawRecords` или её тело с флагом `ByteRecords`.
[Styxnamed.stats](styx-named-api/stats.ru.md) снимает показатели работающего реестра.

[Исполняемый пример с байтами и FIFO](../../lib/styxrpc/tests/flashvm/NAMED_BUFFER.ru.md)

## Нативные байтовые каналы

Загрузите Styxnamed и импортируйте `RecordMessage` из загруженного
модуля. У `chan of array of byte` доступны те же `send(value [, mode])`
и `recv([mode])`, что у именованного порта. Компилятор подставляет
вариант по типу значения и сохраняет исходную идентичность канала.
`recv()` возвращает типизированный pick. Режимы `RawRecords` и
`ByteRecords` возвращают полную запись и тело соответственно.
Операторы `<-=` и `<-` обращаются к массиву байтов на уровне Limbo.

```limbo
RecordMessage: import named;
channel := chan[1] of array of byte;
channel.send(big 9007199254740993);
value := channel.recv();
```

## Содержимое графа

`Value.Graph` содержит проверенную оболочку FVMG. Перешлите её целиком,
чтобы сохранить исходные метаданные FlashVM. `inspect` читает переносимые
собственные данные FVMG версий 8 и 9. Поддержаны нативные таблицы, стандартные
Object и разреженные Array с целой логической длиной. `Value.Link(index)`
указывает на узел. Несколько связей могут вести к одному узлу, в том числе
к самому себе. Числовые и строковые ключи нативной таблицы независимы.
Для другого профиля графа `inspect` возвращает nil.

`build` записывает достижимые данные в FVMG v8. Передайте поля и слоты с неповторяющимися ключами. Array сохраняет длину, пропуски
и индексированные значения. При сборке переносятся собственные данные.
Прототипы, методы, наблюдатели, пользовательские аксессоры, атрибуты
и нативные ресурсы выходят за пределы этой структуры данных.
В собранный Array включается штатный аксессор длины.

## Исполняемый сценарий

[Приложение Limbo](../../lib/styxrpc/tests/flashvm/typed_pair.b) и
[код ActionScript](../../lib/styxrpc/tests/flashvm/typed_pair.as) запускаются
в обычной паре. Для сборки и запуска используйте
[команду парной проверки](STYX-CHANNEL.ru.md) с `--typed`.
Ожидаемый вывод — `PASS native typed RPC paired VMs`.
`--tcp` включает локальный TCP, а `--jit` включает JIT.

## Правки с проверкой ревизии

Используйте [Cell.sample](styx-named-api/sample.ru.md) для чтения кадра и его ревизии. [Cell.commit](styx-named-api/commit.ru.md) записывает отредактированный кадр, пока ревизия совпадает. Ноль означает конфликт. Возьмите свежий снимок перед следующей попыткой. Так Limbo может менять элементы [общего Array или Object](../../flashVM/doc/STYX_RPC_NAMED_MEMBERS.ru.md) вместе с FlashVM.

## Справочник

- Транспорт и аренды — [open](styx-named-api/open.ru.md), [send](styx-named-api/record_send.ru.md), [recv](styx-named-api/record_recv.ru.md), [shareval](styx-named-api/shareval.ru.md), [getval](styx-named-api/getval.ru.md), [setval](styx-named-api/setval.ru.md).
- Кодек — [init](styx-named-api/value_init.ru.md), [text](styx-named-api/text.ru.md), [encode](styx-named-api/encode.ru.md), [decode](styx-named-api/decode.ru.md), [inspect](styx-named-api/inspect.ru.md), [build](styx-named-api/build.ru.md).

## Смешанный граф с живыми слотами

`RecordPort.recv()` возвращает вариант `Typed` с
`Message.Structure(snapshot, attachments)` для смешанного сообщения. `snapshot` содержит переносимый граф со
связями и заполнителями `Undefinedval`. Каждый `Attachment.Shared`
или `Attachment.Modref` содержит массив ключей и отдельную живую ссылку.
`NumericKey` выбирает индекс, `TextKey` выбирает именованный ключ.
Читайте и пишите через приложенный `Cell`. Передайте то же сообщение
через `RecordPort.send(ref RecordMessage.Typed(message))`, чтобы сохранить граф и ссылки при пересылке.
Закрывайте каждую принятую аренду после последнего использования.
[Точное сопоставление путей](../../lib/styxrpc/tests/flashvm/named-field_compound.b) ·
[Формат](../../lib/styxrpc/reference/named_channel.ru.md#граф-с-живыми-слотами)

[Просмотр структурированного сообщения как Table](styx-named-api/project.ru.md)

Для редактирования графа до публикации создайте локальный [Styxnamed.newtable](styx-named-api/newtable.ru.md). В структурированной проекции алиас и цикл ведут к тому же живому слоту.

[pack](styx-named-api/pack.ru.md) · [unpack](styx-named-api/unpack.ru.md) · [dropcarrier](styx-named-api/dropcarrier.ru.md)

Тип выбранного слота возвращает функция модуля [typeof](styx-named-api/typeof.ru.md).
