# Ref.recvOffer

[English](AS3_REF_RECV_OFFER.md) · [Реализация](../src/styxrpc/session_named_offers.cpp#L96)

Принять ожидающий граф на опубликовавшем его `flashvm.Ref`.

```actionscript
var proposal:Object = publisher.recvOffer();
if (proposal !== null)
{
    trace(proposal.value);
}
```

Метод без аргументов возвращает null при пустой очереди. Полученный объект
содержит отделённый граф в `value` и удерживает нативную ячейку с ревизией
для [commitOffer](AS3_REF_COMMIT_OFFER.ru.md). Вызов забирает предложение
и может ждать ответа Styx. Ошибка транспорта или декодирования вызывает
исключение и может привести к потере уже извлечённого предложения.
Используйте опубликовавшую ссылку или аренду из выдавшего процесса.
Освобождение возвращённого объекта снимает его аренду.

Требуются AVM2 со StyxRPC и активный маршрут создателя для ячейки типа 7.
[Аналог в SDK](../../lib/styxrpc/reference/cell_recv_offer.ru.md)
