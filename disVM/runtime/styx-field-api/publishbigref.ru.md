# Styxfield.publishbigref

[English](publishbigref.md)

[Нативные поля](../STYX-NATIVE-FIELDS.ru.md) · [Объявление](../../module/styxfield.m#L63) · [Реализация](../../limbo/styxfield_scalars.b#L79)

Опубликовать живое поле или элемент типа `big` (знаковое 64-битное число), захваченный
хостовым компилятором Limbo. Подключите `sys.m`, `styxnamed.m` и
`styxfield.m`, загрузите и [инициализируйте Styxfield](init.ru.md) в парном
пространстве имён.

## Syntax / Синтаксис

```limbo
publishbigref: fn[T](path: string, writable: int,
    captured: (T, ref fn(owner: T, operation: int, value: big): (int, big))): ref Field;
```

| Аргумент | Значение |
| --- | --- |
| `path` | Свободный абсолютный путь `/mounted/<образ>/.var/<имя>`. Создайте родительский каталог. |
| `writable` | `0` разрешает чтение, `1` разрешает чтение и запись. |
| `captured` | Точный владелец и аксессор из `ref object.field` или `ref items[index]` типа `big`. |

Компилятор вычисляет получателя и индекс один раз и удерживает их в
захвате. Публикация обслуживает обращения в выделенном процессе Limbo.
Участник получает весь знаковый диапазон. FlashVM представляет число десятичным String без округления.

Результат Field владеет регистрацией и арендой `reference`. Вызов ждёт
резервирования пути и захвата выданного Qid. Недоступный сервис, занятый
путь, неверный режим или недоступный захват вызывают исключение.
[Field.close](close.ru.md) выполняется последовательно с операциями
публикации. Изменения нескольких исходных полей синхронизирует приложение.

## Пример

```limbo
field := fields->publishbigref("/mounted/demo.dis/.var/total", 1, ref state.total);
port.send(ref RecordMessage.Typed(ref Message.Modref(field.reference))); # Передать точную ссылку.
done := port.recv(); # Дождаться подтверждения перед снятием публикации.
field.close();
```

`port` — общий канал Styxnamed. Второй участник принимает ссылку в
член контейнера, меняет значение на `9007199254740993` и подтверждает запись.
[Парный пример Limbo и AS](../../../lib/styxrpc/tests/flashvm/NAMED_FIELDS.ru.md) · [Чтение](../styx-modref-api/readbig.ru.md)
