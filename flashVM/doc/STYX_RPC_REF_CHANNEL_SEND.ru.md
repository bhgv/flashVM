# Отправка по каналу ссылок

[English](STYX_RPC_REF_CHANNEL_SEND.md) · [vfs.refChannel](STYX_RPC_REF_CHANNEL.ru.md) · [Реализация](../src/styxrpc/module_ref_carrier.cpp)

```actionscript
refs.send(value [, flags])
```

Кодирует `value` и отправляет один кадр через канал. Обычные значения и объекты копируются с сохранением поддерживаемых общих узлов и циклов. Явный `ref` выбирает действующую публикацию `int`, `big` или `string` в корне, поле объекта или элементе Array. Дескриптор сохраняет исходную пару, Qid, режим доступа и тип.

| Флаги | Поведение |
| --- | --- |
| 0 или отсутствует | Обычная отправка исходного канала. |
| `channel.NOWAIT` | Проба. False означает, что кадр остался неотправленным. |
| `channel.COPY` | Снимок обычного аргумента, включая текущие значения живых членов. |
| `channel.NOWAIT + channel.COPY` | Проба со снимком. |

Возвращает Boolean исходного канала. Явный корневой `ref` вместе с `COPY`, недоступная публикация, ошибочные флаги, закрытый канал или кадр длиннее 8192 байтов вызывают ошибку. Согласуйте вызовы одного дескриптора. Граф копируется перед попыткой отправки.

```actionscript
var sent = refs.send(["counter", ref state.total], channel.NOWAIT);
```

[recv](STYX_RPC_REF_CHANNEL_RECV.ru.md) · [Декодер Limbo](../../disVM/runtime/styx-named-api/unpack.ru.md) · [Рабочий пример](../../lib/styxrpc/tests/flashvm/AGGREGATE.ru.md)
