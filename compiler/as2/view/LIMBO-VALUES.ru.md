# Значения Limbo в ActionScript 2 View

[English](LIMBO-VALUES.md) · [Компилятор View](README.ru.md) · [Грамматика](view.atg) · [Понижение](emit_lim_types.inc)

Эти конструкции работают с компилятором AS2 View и стандартной библиотекой FlashVM. View создаёт обычные значения AS. Их можно читать по именам свойств и индексам, хранить в других объектах и передавать через существующий типизированный RPC. Общий фронтенд AS2 распознаёт синтаксис, а SWF для него выдаёт View.

| Выражение | Значение |
| --- | --- |
| `nil` | `null` ActionScript. Подходит для допускающих nil позиций, например строки или списка Limbo. |
| `1::"word"::2` | Новый Array из трёх элементов. Операнды вычисляются слева направо, операция `::` группируется справа. Nil завершает список, Array в хвосте разворачивается, другой хвост становится последним элементом. |
| `(8, "other word", nil)` | Array в порядке элементов кортежа. Одиночное выражение в скобках остаётся группировкой. В View кортеж поддерживает до восьми позиций. |
| `[]`, `[8, "other word", nil]` | Пустой или плотный Array. View вычисляет до восьми явных элементов слева направо. |
| `Packet: adt { sequence: int; text: string; missing: string; };` | Объявление записи перед инициализатором или обработчиком View. Объявление действует в пределах исходника. |
| `Packet(8, "other word", nil)` | Новый Object с объявленными собственными полями. Конструктор проверяет число аргументов. Типизированный RPC проверяет скаляры и коллекции при передаче. |
| [`limbo(Packet)`](LIMBO-TYPE.ru.md) | Копируемая структурная форма ADT, пригодная для элемента канала. `limbo(ref Packet)` задаёт форму ссылки для подходящих сигнатур методов. |
| [`Packet.channel(slots)`](LIMBO-CHANNEL.ru.md) | Локальная типизированная очередь с именами непосредственных полей. |
| [`Packet.toTuple(record)`](LIMBO-TO-TUPLE.ru.md), [`Packet.fromTuple(items)`](LIMBO-FROM-TUPLE.ru.md) | Преобразовать поля в позиционный Array или собрать новый именованный Object. Подходит для позиционных провайдеров и явного преобразования в коде. |
| `limbo(list of (string, big))` | Строка с формой для RPC. Также доступны `array of`, `chan of`, `int`, `big`, `real`, `byte` и `string`. |

[Литералы и правила доступа Table](TABLE-LITERAL.ru.md)

## Передать ADT по каналу

```actionscript
Packet: adt {
    sequence: int;
    text: string;
    missing: string;
};

function sendPackets(proxy) {
    var port = Packet.channel(2);                     // Экспорт Limbo ожидает chan of Packet.
    var first = port.send((8, "other word", nil), Channel.NOWAIT);   // Кортеж той же раскладки тоже подходит.
    var packet = Packet(17, "native", nil);             // Поля доступны по именам.
    var second = port.send(packet, Channel.NOWAIT);                 // Копируем три объявленных поля.
    var result = proxy.carry(port);                    // Читаем результат по имени поля.
    var closed = port.close();                        // Вызов вернул заимствованную очередь.
    return result.text;
}
```

Два сообщения помещаются в очередь из двух слотов. DisVM принимает два независимых ADT и возвращает копию первого с увеличенным номером. FlashVM использует проверенные имена удерживаемого модуля для аргументов, результатов и элементов каналов результата. Запускаемый пример также отправляет `[reply, owned]` функции Limbo с аргументом `array of Packet`, а затем читает записи из арендованного нативного канала. [Packet и carry в Limbo](../../../lib/styxrpc/tests/flashvm/live-stage_library.b#L28) · [Объявления массива и канала результата](../../../lib/styxrpc/tests/flashvm/packet_values.b#L8) · [Запускаемый обработчик AS2](../../../lib/styxrpc/tests/flashvm/limbo-types_calls.as)

Для аргумента `ref Box` используйте Object, созданный как `Box(value)`. Обратная запись использует имена из публикации. Типизированный канал копирует ADT и кортежи. Аренда общих ячеек описана в [справке именованных каналов](../../../flashVM/doc/STYX_RPC_NAMED_CHANNEL.ru.md).

Объявление ADT вводит структурную форму и именованные конструкторы. Имена разрешаются в пределах исходника. Для вложенного поля укажите уже объявленный ADT, для ссылочной формы используйте явный `ref`. Здесь поддерживаются поля данных и ограниченные нерекурсивные раскладки.

[Именованные ref ADT](../../../flashVM/doc/STYX_RPC_NAMED_ADT.ru.md) · [Пример типизированного канала](../../../lib/styxrpc/examples/disvm/LIVE_STAGE.ru.md#вызовы-с-именованными-adt)

## Варианты pick

```actionscript
Caption: adt {
    id: int;
    pick {
        Text => text: string;
        Count => count: big;
    }
};

var caption = Caption.Text(3, "ready");
var packet = Caption.toTuple(caption); // (3, "ready")
var result = Caption.Text.fromTuple(packet);
var kind = result.tag; // "Text"
var shape = limbo(Caption.Count); // "(ib)"
```

Общие поля стоят первыми, поля варианта идут за ними. Результат
конструктора — Object с собственным `tag` и именами полей.
`Caption.toTuple(value)` выбирает раскладку по `value.tag`. Так же
можно преобразовать Table, полученный из Limbo. Если вариант уже
известен, подходит `Caption.Text.toTuple(value)`.
`fromTuple` создаёт Object с заданным тегом. Тег не входит в
кортеж фиксированной формы. Для нативного вызова экспортируйте функцию
Limbo с такой формой аргумента или результата. Объявление поддерживает
до восьми полей выбранного варианта вместе с общими. Имя `tag`
зарезервировано. Лимит в 32 декларации включает общие типы и варианты.
Хостовый View поддерживает известные ациклические типы, отдельную форму
каждого варианта и обычные ADT. Передача рекурсивного ADT, нативного объединения pick,
методы Limbo в объявлении AS и `con`/`iota` остаются открытыми.

[Вызов из AS](../../../lib/styxrpc/tests/flashvm/named-field_pair.as) ·
[ADT и функция Limbo](../../../lib/styxrpc/tests/flashvm/ref-carrier_library.b) ·
[Живая проекция варианта](../../../lib/styxrpc/tests/flashvm/PICK-RECORD.ru.md)
