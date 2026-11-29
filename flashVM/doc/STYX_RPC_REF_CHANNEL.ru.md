# vfs.refChannel

[English](STYX_RPC_REF_CHANNEL.md)

[Парные ссылки](../../disVM/runtime/STYX-MODULE-REFS.ru.md) · [Реализация](../src/styxrpc/module_ref_carrier.cpp)

```actionscript
var refs = vfs.refChannel(carrier);
```

Оборачивает открытый типизированный канал StyxRPC для точных ссылок на
опубликованные экспорты. `carrier` принимает `array of byte` в парной
сессии. Локальный канал создаётся через `vfs.localChannel("a[y]", slots)`.
Удалённый канал может быть результатом RPC-функции с типом
`chan of array of byte`.

Создание не выполняет сетевой ввод-вывод. Результат — Object с методами
[send](STYX_RPC_REF_CHANNEL_SEND.ru.md) и [recv](STYX_RPC_REF_CHANNEL_RECV.ru.md).
Обёртка удерживает объект канала. Выполняйте её операции в контексте-владельце
и закрывайте исходный канал его методом `close()`. Отсутствие области пары,
неверный тип элемента или число аргументов и закрытый канал вызывают отказ.
Если канал закрывается после создания, действуют его обычные ошибки.

В нативный вызов передавайте исходный `carrier`. В коде AS используйте
обёртку. Она записывает полный дескриптор с тегом 9 в каждый байтовый массив.
Публикатор удерживает экспорт до окончания обращений, в том числе пока
дескриптор находится в буфере. Для общих ячеек и смешанных графов используйте
именованный канал соответствующего сервиса.

```actionscript
var carrier = vfs.localChannel("a[y]", 1);
var refs = vfs.refChannel(carrier);
var accepted = refs.send(ref model.total, channel.NOWAIT);
var reply = proxy.relay(carrier); // Limbo объявляет типизированный канал массивов byte.
```

В [парном примере](../../lib/styxrpc/tests/flashvm/NAMED_FIELDS.ru.md)
`total` — живое поле `big` в DisVM. Функция Limbo меняет его и
возвращает тот же дескриптор через другой канал.
[Объявление функции Limbo](../../lib/styxrpc/tests/flashvm/ref-carrier_library.b)
