# Styxnodes.pollat

[English](styx-nodes-pollat.md) · [Позиционные узлы](STYX-NODE-OFFSETS.ru.md) · [Объявление](../module/styxnodes.m#L76) · [Реализация](../limbo/styxnodes.b#L132)

```limbo
pollat: fn(node: ref Node): (ref Request, big);
```

Один раз проверяет очередь заимствованной публикации `node` в
процессе-владельце. Результат содержит один запрос во владении и его
смещение в байтах. Nil, закрытая публикация или пустая очередь дают
`(nil, big 0)`. Функция один раз читает регистрационный fd и
возвращается без ожидания нового запроса. Ошибка чтения или неверный
кадр владельца вызывает исключение.

В один момент узел читает один владелец. На полученный запрос ответьте
один раз через [Node.reply](styx-nodes-reply.ru.md) или
[Node.refuse](styx-nodes-refuse.ru.md). Для ожидания готового запроса
используйте [recvat](styx-nodes-recvat.ru.md).

```limbo
(request, offset) := nodes->pollat(node); # Проверяем очередь один раз перед другой работой.
if (request != nil) {
    node.refuse(request); # В минимальном примере отклоняем запрос.
}
```

[Цикл владельца с остановкой](../../lib/styxrpc/tests/flashvm/NAMED_FIELDS.ru.md)
