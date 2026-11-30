# Styxfield.publishintref

[English](publishintref.md) · [Руководство](../STYX-NATIVE-FIELDS.ru.md) · [Объявление](../../module/styxfield.m#L58) · [Реализация](../../limbo/styxfield.b#L158)

```limbo
publishintref: fn[T](path: string, writable: int,
    captured: (T, ref fn(owner: T, operation, value: int): (int, int))): ref Field;
```

Публикует поле, выбранное выражением `ref object.field` в хостовом Limbo.
Сначала [загрузите Styxfield](init.ru.md) в парной сессии.

| Аргумент | Назначение |
| --- | --- |
| `path` | Свободный канонический абсолютный путь вида `/prefix/.var/name`. Родительский каталог должен существовать. |
| `writable` | `0` для чтения, `1` для чтения и записи. |
| `captured` | Типизированный получатель и функция доступа, созданные выражением `ref object.field`. Получатель имеет тип `ref ADT`, выбранный член — поле `int`. |

Выражение получателя вычисляется один раз. Захват удерживает точный
экземпляр. Его можно сохранить в локальной переменной, вернуть из
функции или передать сразу при публикации. Компилятор поддерживает
обычные поля и выбранные внутри ветви `pick`. Перед доступом к полю
варианта сгенерированная функция проверяет тег. Кортеж хранит управляемые
значения в Limbo, а по сети передаётся опубликованная ссылка Int32.

Результат владеет публикацией и арендой Styxmodref в поле `reference`.
Вызывающий снимает публикацию через [Field.close](close.ru.md).
Вызов ждёт резервирования файла и захвата ссылки. При nil-получателе,
неверном аргументе, недоступной службе или неудачном захвате возникает
исключение. Обращения исполняет выделенный процесс Limbo по контракту
[publishint](publishint.ru.md).

```limbo
field := fields->publishintref("/mounted/counter.dis/.var/count", 1, ref counter.count);
port.send(ref RecordMessage.Typed(ref Message.Modref(field.reference))); # Передаём ту же живую ссылку Int32.
field.close(); # Снимаем публикацию после работы участников.
```

[Понижение в компиляторе](../../../tools/limbo-bootstrap/host/styx_field_check.inc) ·
[Рабочий пример](../../../lib/styxrpc/tests/flashvm/NAMED_FIELDS.ru.md)

Выражение `ref items[index]` захватывает элемент `array of int`. Индекс проверяется при обращении.
