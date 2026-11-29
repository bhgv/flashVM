# Общий доступ к полю нативного ADT Limbo

[English](STYX-NATIVE-FIELDS.md) · [Объявление модуля](../module/styxfield.m) · [Транспорт](STYX-MODULE-REFS.ru.md)

Модуль `Styxfield` позволяет другому участнику читать или менять поле
`int` уже существующего ADT Limbo. Программа передаёт типизированную
функцию доступа. Styxfield удерживает исходный экземпляр в выделенном
процессе Limbo и обслуживает обращения в нём. Другой код Limbo продолжает
читать и присваивать исходное поле напрямую. Если переменной Limbo
присвоить другой экземпляр, ссылка по-прежнему указывает на опубликованный.

Адаптер публикует четырёхбайтовый файл через
[Styxnodes.publishat](styx-nodes-publishat.ru.md) и захватывает его точный
Qid через [Styxmodref.capturelocal](styx-modref-api/capturelocal.ru.md).
[Message.Modref](../module/styxnamed.m#L23) передаёт ссылку Int32 в той же
сессии StyxRPC. Клиент на C может открыть этот же дескриптор через
[порт ссылок на экспорт](../../lib/styxrpc/reference/module_ref_port.ru.md).
Обращения к полю и пересылка используют действующий профиль ссылок на экспорт.

## Публикация из Limbo

Подключите `sys.m`, `styxnamed.m` и `styxfield.m`. Загрузите и
[инициализируйте Styxfield](styx-field-api/init.ru.md). Родительский
каталог экспорта должен существовать. В примере путь
`/mounted/counter.dis/.var/count`.

```limbo
Counter: adt {
    count: int; # Исходное поле в куче Limbo.
};

# Типизированный обработчик исполняется в выделенном процессе поля.
count(owner: ref Counter, operation, value: int): (int, int)
{
    if (operation == Styxfield->Set) {
        owner.count = value; # Обычное присваивание исходному полю.
    }
    return (1, owner.count); # Подтверждение и текущее знаковое Int32.
}
```

```limbo
# Field импортирован из загруженного fields, Message из загруженного named.
counter := ref Counter(41);
field := fields->publishint("/mounted/counter.dis/.var/count", 1, counter, count);
port.sendvalue(ref Message.Modref(field.reference)); # Передать записываемую ссылку.
proof := port.recv(); # Дождаться завершения записи из AS.
current := counter.count; # 99 после примера ActionScript.
field.close(); # Снять публикацию и закрыть аренду владельца.
```

Для другого экземпляра или поля выберите отдельный свободный путь.
Режим `0` выдаёт ссылку только для чтения. Функция доступа может
отклонить операцию, вернув `(0, 0)` до изменения ADT. Одна операция
читает или пишет одно знаковое Int32. Для согласованных изменений
нескольких полей используйте синхронизацию приложения.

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
пути получает другой Qid. Регистрационный fid освобождается через нативный
поток закрытия. Перед повторным использованием пути дождитесь исчезновения
старого узла.

[Рабочий пример](../../lib/styxrpc/tests/flashvm/NAMED_FIELDS.ru.md) ·
[Styxfield.publishint](styx-field-api/publishint.ru.md) · [Styxfield.init](styx-field-api/init.ru.md)
