# vfs.call

[English](STYX_RPC_CALL.md) · [Привязка сессии](STYX_RPC_SESSION.ru.md) · [Реализация](../src/styxrpc/session_calls.c#L91)

`vfs.call` вызывает одну опубликованную функцию по пути модуля и имени.
Аргументы передаются массивом в порядке объявления функции.

```actionscript
vfs.call(module:String, name:String[, args:Array]):*
```

| Параметр | Назначение |
| --- | --- |
| `module` | Путь к модулю в текущей сессии. Путь с начальным слешем начинается от её корня, относительный — от [`vfs.pwd()`](STYX_VFS_PWD.ru.md). Если владелец DisVM разрешает загрузку доступного файла `.dis`, вызов может открыть его на время работы. |
| `name` | Точное имя одной функции, которую опубликовал владелец модуля. |
| `args` | Плотный массив аргументов. Для функции без аргументов передайте `[]`. Если функция принимает массив, передайте его одним элементом. Число и типы элементов задаёт опубликованная сигнатура. |

FlashVM открывает опубликованный интерфейс модуля и подбирает адаптер для
скаляров, структур, графов или каналов. Перед отправкой она проверяет форму
аргументов. Действуют права публикации. Контекстному вызову нужны
полномочия вызывающего, а ссылки и каналы передаются по маршрутам их владельцев.

Тип результата определяется сигнатурой. Например, для Int32 и `real`
результат имеет тип `Number`, для строки — `String`, а для функции без
результата — `undefined`. Поддерживаемые ссылки тоже могут быть результатом.
Возвращённый живой канал сохраняет нужную ему аренду модуля после закрытия
временной привязки вызова.

Недоступный экспорт, ошибка аргументов, выполнения или соединения вызывают
исключение. Если соединение оборвалось после отправки, функция уже могла
выполниться. Вызов синхронный. Для вызова с ожиданием используйте задачу
`asinc`, а для серии вызовов одного модуля удобно заранее связать его
через [`loadModule`](STYX_RPC_LOAD_MODULE.ru.md).

```actionscript
// Владелец опубликовал magnitude(int) и realMagnitude(real, string).
var integer = vfs.call("/mounted/peer.dis", "magnitude", [-8]);
var real = vfs.call("/mounted/peer.dis", "realMagnitude", [-12.5, "signed"]);
trace(integer); // 8
trace(real);    // 12.5
```

Публикацию и вызов показывают [провайдер](../tests/styxrpc/peer-provider.as) и
[клиент](../tests/styxrpc/peer-caller.as). Доступно с FlashVM 0.2003
при подключённой сессии Styx RPC. Провайдером может быть модуль DisVM или объект, опубликованный
другой FlashVM. Для исполняемого файла, который принимает и возвращает
байты, служит [`vfs.exec`](STYX_VFS_EXEC.ru.md).


## Канал из ActionScript в Limbo и обратно

Смонтированный модуль `/library/target.dis` публикует функцию `bounce`. Селектор 1 готовит канал для параметра `chan of int`. У каждого канала один слот.

```actionscript
var request = vfs.chan(1, "i", 1);
request.send(41, channel.NOWAIT);
var reply = vfs.call("/library/target.dis", "bounce", [request]);
trace(reply.recv()); // 42
reply.close();
request.close();
```

```limbo
implement Library;

Library: module {
    bounce: fn(source: chan of int): chan of int;
};

bounce(source: chan of int): chan of int
{
    value := <-source;
    result := chan[1] of int;
    result <-= value + 1;
    return result;
}
```

[AS](../../lib/styxrpc/tests/flashvm/live-dis_direct.as) · [Limbo](../../lib/styxrpc/tests/flashvm/live-dis_library.b)
