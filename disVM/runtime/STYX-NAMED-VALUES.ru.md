# Типизированные значения Limbo в именованном канале StyxRPC

[English](STYX-NAMED-VALUES.md) · [Объявления транспорта](../module/styxnamed.m) · [Объявления значений](../module/styxvalue.m) · [Протокол](../../lib/styxrpc/reference/named_channel.ru.md)

Типизированные каналы байтов используют [Styxnamed.pack](styx-named-api/pack.ru.md) / [Styxnamed.unpack](styx-named-api/unpack.ru.md).

[Доступ через table](STYX-NAMED-TABLE.ru.md) даёт члены общей ячейки через точку и квадратные скобки.

Используйте [Table.capture](styx-named-api/table_capture.ru.md) для передачи живого пути с типами ключей из Limbo. [Cell.at](styx-named-api/at.ru.md) добавляет ключи с приведением десятичной записи в индекс. Тот же канал переносит такие аренды из ActionScript.

Один канал в парном пространстве имён принимает сообщения разных типов.
В приложении подключите `sys.m` и `styxnamed.m`. Вторая декларация включает
типы значений и ссылки на переменные модулей. Загрузите `styxnamed.dis`, вызовите `init()` и откройте имя
через `open()`, например `/jobs`. Для буфера полных сообщений используйте
[`openbuffered(path, slots)`](styx-named-api/openbuffered.ru.md). Обе
стороны указывают одну ёмкость. Ссылка из очереди действует до принятия
даже после закрытия порта отправителя и исходного fid ячейки.
Типизированные методы используют
`styxvalue.dis` и модуль Math DisVM. Для прямой работы с кодеком загрузите
`Styxvalue` и вызовите его `init()`.

`Message.Data` передаёт `Value.Numeric` (binary64), `Textual` (байты
UTF-8/WTF-8 с длиной), `Logical`, `Nullval`, `Undefinedval` и `Graph`.
`Styxvalue.text(s)` оборачивает строку Limbo. `Textual` сохраняет нулевые
байты. `Message.Shared` несёт аренду живой ячейки. Типизированный приём
открывает аренду перед возвратом. `Message.Intrefdata` содержит прежний
дескриптор. Если владелец смонтирован, передайте его точку монтирования
и байты в [Styxintref.accept](../module/styxintref.m).

Для публикации ячейки используйте `shareval`, для её пересылки
вызовите `sendval(ref Message.Shared(cell))`. `cell.getval()` и
`cell.setval(value)` читают и меняют текущее значение любого
поддерживаемого типа. Закрывайте свою аренду через `cell.close()`.
Вызовы на одном файловом дескрипторе последовательны. Отправка ждёт
слот буфера или читателя. Доступны и кадровые `send`, `recv`, `get`, `set`.

`Message.Modref` несёт дескриптор [Styxmodref](STYX-MODULE-REFS.ru.md)
на точный экспорт Int32 любой VM. Отправьте `ref Message.Modref(cell)`.
При приёме выберите этот вариант и прочитайте его поле `reference`.
Адаптер загружает `styxmodref.dis` при обработке этого варианта.
Пересоберите программы Limbo, вызывающие `sendval` или `recvval`,
с обновлённым `styxnamed.m`, чтобы совпали сигнатуры типа `Message`.
Кадровые методы и теги протокола сохраняют прежний контракт.

[Styxfield](STYX-NATIVE-FIELDS.ru.md) публикует нативное поле Int32 Limbo для передачи через `Message.Modref`.

## Байтовые кадры

Байтовый кадр — это одно сообщение, закодированное в массив байтов.
В Limbo [`Port.send`](styx-named-api/port_send.ru.md) принимает
`array of byte`, а [`Port.recv`](styx-named-api/port_recv.ru.md)
возвращает его. Первый байт текстового кадра — тег `Styxnamed->Text` (4),
за ним идут байты текста. Например, кадр строки `"OK"` состоит из
байтов `[4, 79, 75]`. Длину сообщения Styx передаёт отдельно.

В прикладном коде Limbo обычно удобнее `sendval` и `recvval`.
`sendval` сам кодирует и отправляет `Message`. `recvval` разбирает
полученные байты и открывает аренды живых ссылок до возврата.

```limbo
# named и codec — инициализированные Styxnamed и Styxvalue.
# Message импортирован из named. Один слот позволяет проверить обмен на одном порту.
port := named->openbuffered("/demo", 1);
port.sendval(ref Message.Data(codec->text("OK")));
wire := port.recv();         # array of byte из байтов 4, 79, 75.
port.send(wire);             # Вернуть те же байты в FIFO.
decoded := port.recvval();   # Message.Data с типизированным текстом в поле val.
port.close();
```

В обычном ActionScript [`vfs.chan(...).send/recv`](../../flashVM/doc/STYX_RPC_NAMED_CHANNEL.ru.md)
уже работают со значениями. Байты видны при явном вызове
[`vfs.packVal`](../../flashVM/doc/STYX_RPC_PACK_VAL.ru.md) и
[`vfs.unpackVal`](../../flashVM/doc/STYX_RPC_UNPACK_VAL.ru.md) или
когда RPC-метод прямо принимает или возвращает `array of byte`.
Обычный файловый ввод-вывод тоже работает с байтами и передаёт их
без тега сообщения Styxnamed.

[Исполняемый пример с байтами и FIFO](../../lib/styxrpc/tests/flashvm/NAMED_BUFFER.ru.md)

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

- Транспорт и аренды — [openbuffered](styx-named-api/openbuffered.ru.md), [send](styx-named-api/port_send.ru.md), [recv](styx-named-api/port_recv.ru.md), [sendval](styx-named-api/sendval.ru.md), [recvval](styx-named-api/recvval.ru.md), [shareval](styx-named-api/shareval.ru.md), [getval](styx-named-api/getval.ru.md), [setval](styx-named-api/setval.ru.md).
- Кодек — [init](styx-named-api/value_init.ru.md), [text](styx-named-api/text.ru.md), [encode](styx-named-api/encode.ru.md), [decode](styx-named-api/decode.ru.md), [inspect](styx-named-api/inspect.ru.md), [build](styx-named-api/build.ru.md).

## Смешанный граф с живыми слотами

`Port.recvval()` возвращает `Message.Structure(snapshot, attachments)`
для нового смешанного сообщения. `snapshot` содержит переносимый граф со
связями и заполнителями `Undefinedval`. Каждый `Attachment.Shared`
или `Attachment.Modref` содержит массив ключей и отдельную живую ссылку.
`NumericKey` выбирает индекс, `TextKey` выбирает именованный ключ.
Читайте и пишите через приложенный `Cell`. Передайте то же сообщение
через `Port.sendval()`, чтобы сохранить граф и ссылки при пересылке.
Закрывайте каждую принятую аренду после последнего использования.
[Точное сопоставление путей](../../lib/styxrpc/tests/flashvm/named-field_compound.b) ·
[Формат](../../lib/styxrpc/reference/named_channel.ru.md#граф-с-живыми-слотами)

[Просмотр структурированного сообщения как Table](styx-named-api/project.ru.md)

Для редактирования графа до публикации создайте локальный [Styxnamed.newtable](styx-named-api/newtable.ru.md). В структурированной проекции алиас и цикл ведут к тому же живому слоту.

[packrecord](styx-named-api/packrecord.ru.md) · [unpackrecord](styx-named-api/unpackrecord.ru.md) · [dropcarrier](styx-named-api/dropcarrier.ru.md) · [packlegacy](styx-named-api/packlegacy.ru.md) · [unpacklegacy](styx-named-api/unpacklegacy.ru.md)

Тип выбранного слота возвращает функция модуля [typeof](styx-named-api/typeof.ru.md).
