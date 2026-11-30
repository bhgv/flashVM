# Копии значений и живые элементы именованного канала

[English](STYX_RPC_NAMED_VECTOR.md) · [send](STYX_RPC_NAMED_SEND.ru.md) · [recv](STYX_RPC_NAMED_RECV.ru.md)

Живая запись также может указывать на [вложенный член](STYX_RPC_NAMED_PATH_REFS.ru.md).

Передайте плотный Array с явными `ref` через `vfs.chan(path)` или
`os.chan(path)`. Обычный элемент копируется. Элемент с `ref` обращается
к собственной живой ячейке. ActionScript принимает Array с тем же порядком
элементов. При чтении ссылочного элемента получается текущее значение.
Запись в такой элемент меняет ячейку для всех её аренд.

```actionscript
var label = "initial";
var port = vfs.chan("/jobs");
var sent = port.send([17, ref 2, ref label]); // Получатель получит две живые ячейки.
```

Если получатель запишет в последний элемент, `label` увидит изменение.
Первый элемент остаётся самостоятельной копией. Присваивание нового Array
имени, которое хранит принятый Array, заменяет локальную привязку.
Аренды доступных элементов переживают закрытие канала.

В Limbo это `Styxnamed->Message.Mixed`. Массив `items` содержит
`Styxnamed->Field.Data` и `Styxnamed->Field.Shared`. Последний содержит
`Cell` с методами `getval()`, `setval()` и `close()`. В примере ниже
порт уже открыт, а отправитель передаёт три элемента из примера выше.

```limbo
values := load Styxvalue Styxvalue->PATH;
values->init();
pick record := port.recv() {
Typed =>
    pick m := record.message {
    Mixed =>
        pick field := m.items[2] {
        Shared =>
            field.cell.setval(values->text("edited"));
        }
    }
}
```

Допускаются от 1 до 64 элементов и до 65 536 байтов на сообщение.
В Array должны существовать все позиции. Поддерживаются обычные ячейки
сессии, скаляры и снимки графов. Дополнительные именованные свойства,
пользовательские аксессоры и прямые дескрипторы модулей вызывают отказ.
У каждой копируемой позиции собственный снимок. Вложенные графы используют
обычные правила снимков. Чтение целого Array из одной общей ячейки `ref`
также возвращает снимок.

[Программа AS](../../lib/styxrpc/tests/flashvm/named_ref_bindings.as)
передаёт копии и две ячейки. [Программа Limbo](../../lib/styxrpc/tests/flashvm/named_pair.b)
меняет строку, повторяет ссылку на числовую ячейку и возвращает ячейку,
созданную на стороне Dis. Проверяются общие записи и независимая копия
по Unix-сокету и TCP в интерпретаторе и JIT.

[Формат и аренды](../../lib/styxrpc/reference/named_channel.ru.md) ·
[Код AS](../src/styxrpc/session_named_vector.cpp) · [Объявления Limbo](../../disVM/module/styxnamed.m)
