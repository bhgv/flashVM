# send канала ссылок

[English](STYX_RPC_REF_CHANNEL_SEND.md)

[vfs.refChannel](STYX_RPC_REF_CHANNEL.ru.md) · [Реализация](../src/styxrpc/module_ref_carrier.cpp)

```actionscript
refs.send(ref value [, flags])
```

Передаёт уже опубликованную ссылку на экспорт этой пары. `value`
выбирает привязку или член контейнера с этой ссылкой. Операнд `ref`
сохраняет владельца, Qid, режим и вид. Скалярное значение остаётся в
исходной ВМ. Поддерживаются `int`, `big` и `string`. Обычную
локальную привязку предварительно публикуют в соответствующем сервисе.

Опустите `flags` или передайте 0 для обычного режима канала.
`channel.NOWAIT` запрашивает пробу. Возвращается Boolean канала.
Неудачная проба оставляет кадр неотправленным. Недоступная область,
закрытый канал или неподдерживаемый операнд дают ошибку. Удерживайте
публикацию до завершения обращений читающей стороны. Операции одного
дескриптора выполняются последовательно. Ожидание, доставку и отмену
определяет исходный канал.

```actionscript
var sent = refs.send(ref state.total, channel.NOWAIT);
```

Другой участник использует [recv](STYX_RPC_REF_CHANNEL_RECV.ru.md) или
`<-carrier` в Limbo и [Styxmodref.adopt](../../disVM/runtime/styx-modref-api/adopt.ru.md).
[Рабочая пара](../../lib/styxrpc/tests/flashvm/NAMED_FIELDS.ru.md)
