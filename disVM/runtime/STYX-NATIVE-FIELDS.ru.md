# Общий доступ к полю нативного ADT Limbo

[English](STYX-NATIVE-FIELDS.md) · [Объявление модуля](../module/styxfield.m) · [Транспорт](STYX-MODULE-REFS.ru.md) · [Нативные группы](STYX-NATIVE-GROUPS.ru.md)

Модуль `Styxfield` позволяет другому участнику читать и менять поля
`int`, `big` и `string` существующего ADT Limbo. Так же можно захватить
один элемент нативного массива. Компилятор удерживает исходный экземпляр
или массив и единожды вычисленный индекс. Публикатор обслуживает
запросы в отдельном процессе Limbo. Прямые операции Limbo и удалённая
ссылка обращаются к одному месту хранения.

Адаптер регистрирует файл соответствующего типа и захватывает его
точный Qid. `Message.Modref` несёт ровно одну ссылку. В `Message.Structure`
можно сопоставить несколько ссылок именам и индексам одного скопированного
графа. Получатель может читать и писать эти слоты обычными операциями
AS. Точные форматы одинаковы у DisVM и C SDK.
[Формат и сроки жизни](../../lib/styxrpc/reference/module_refs.ru.md) · [Смешанное сообщение](../../lib/styxrpc/reference/named_channel.ru.md#граф-с-живыми-слотами)

## Публикация из Limbo

Подключите `sys.m`, `styxnamed.m` и `styxfield.m`. Загрузите и
[инициализируйте Styxfield](styx-field-api/init.ru.md). Родительский
каталог экспорта должен существовать. В примере путь
`/mounted/counter.dis/.var/count`.

```limbo
Counter: adt {
    count: int; # Живое поле нативного экземпляра Limbo.
};

# Field импортирован из загруженного fields, Message из загруженного named.
counter := ref Counter(41);
entry := ref counter.count; # Сохраняем выбранный экземпляр и его поле.
field := fields->publishintref("/mounted/counter.dis/.var/count", 1, entry);
port.send(ref RecordMessage.Typed(ref Message.Modref(field.reference))); # Передаём записываемую ссылку.
proof := port.recv(); # Дожидаемся завершения записи из AS.
current := counter.count; # 99 после примера ActionScript.
field.close(); # Снимаем публикацию и закрываем её ссылку.
```

Выражение `ref counter.count` можно передать сразу в
[publishintref](styx-field-api/publishintref.ru.md). Компилятор вычисляет
выражение получателя один раз, в том числе в форме
`ref pickcounter().count`. После присваивания другого ADT переменной
`counter` сохранённая ссылка указывает на исходный экземпляр.
Захват выполняется локально. Для поля, выбранного внутри ветви `pick`,
сгенерированная функция сохраняет проверку варианта. Если передать ей
экземпляр с другим тегом, она отклонит обращение до доступа к полю.

Режим `0` публикует поле только для чтения. Когда при обращении нужна
валидация или другая логика приложения, передайте собственную функцию
в [publishint](styx-field-api/publishint.ru.md). Обе функции публикуют
Int32. Для согласованных изменений нескольких полей используйте
синхронизацию приложения.

## Участник ActionScript

```actionscript
var port = vfs.chan("/jobs"); // Подключаемся к той же сессии, что и владелец.
var fields = []; // Принимаем ссылку в новый член контейнера.
fields.count = port.recv(); // Подключаемся к опубликованному полю Int32.
var before = fields.count; // 41 из исходного экземпляра Limbo.
fields.count = 99; // Записываем в то же поле.
var written = port.send(true); // Limbo теперь может проверить исходный ADT и закрыть поле.
var closed = port.delete(); // Закрываем участие в канале.
```

`port.send(ref fields.count)` пересылает ссылку. `port.send(fields.count)`
отправляет текущее значение. Присваивание локальному имени AS, принявшему
ссылку, заменяет его привязку. Присваивание члену `fields.count` пишет
в исходное поле. [AS recv](../../flashVM/doc/STYX_RPC_NAMED_RECV.ru.md) ·
[AS send](../../flashVM/doc/STYX_RPC_NAMED_SEND.ru.md)

## Время жизни и проверка

После закрытия канала ссылки действуют, пока поле опубликовано.
Владелец вызывает [Field.close](styx-field-api/close.ru.md), чтобы снять
публикацию. Её Qid становится недоступным. Новая публикация по тому же
пути получает другой Qid. Явный close отзывает публикацию до возвращения. Сборка мусора может позже освободить вспомогательный fid.

[Рабочий пример](../../lib/styxrpc/tests/flashvm/NAMED_FIELDS.ru.md) ·
[Styxfield.publishintref](styx-field-api/publishintref.ru.md) · [Styxfield.init](styx-field-api/init.ru.md)

## Другие типы

| Limbo | Операции Limbo | Значение в AS |
| --- | --- | --- |
| `int` | `Cell.read()`, `Cell.write(value)` | Точный знаковый Int32 в Number. |
| `big` | `Cell.readbig()`, `Cell.writebig(value)` | Десятичный String. Запись `"9007199254740993"` сохраняет значение целиком. |
| `string` | `Cell.readstring()`, `Cell.writestring(value)` | String до 1024 байт UTF-8 или null для nil. |

```limbo
entry := ref state.values[index]; # Здесь state.values имеет тип array of big.
value := fields->publishbigref("/mounted/counter.dis/.var/value", 1, entry);
port.send(ref RecordMessage.Typed(ref Message.Modref(value.reference)));
```

Нативный массив сохраняет длину. Захват удерживает исходный массив,
даже если полю `state.values` присвоен новый. Вложенное поле
`ref state.child.count` удерживает выбранный дочерний ADT. Чтобы представить
их в AS как `q.items[2]` и `q.child.count`, сопоставьте пути и ссылки
в `Message.Structure`. Пример делает это для четырёх разных слотов.
[Парный пример](../../lib/styxrpc/tests/flashvm/NAMED_FIELDS.ru.md) ·
[publishbigref](styx-field-api/publishbigref.ru.md) ·
[publishstringref](styx-field-api/publishstringref.ru.md)

Захват `ref rows[index].amount` также работает для поля встроенного ADT в массиве. Компилятор один раз вычисляет массив и индекс. Обращение к скаляру следует за текущим содержимым позиции даже после замены всей записи. [Парный пример](../../lib/styxrpc/tests/flashvm/INLINE-RECORD.ru.md)
