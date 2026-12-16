# Ref.commitOffer

[English](AS3_REF_COMMIT_OFFER.md) · [Реализация](../src/styxrpc/session_named_offers.cpp#L130)

Опубликовать проверенное владельцем значение при совпадении ревизии предложения.

```actionscript
var proposal:Object = publisher.recvOffer();
if (proposal !== null)
{
    var replacement:LocalClass = buildLocalValue(proposal.value);
    var applied:Boolean = publisher.commitOffer(proposal, replacement);
}
```

Передайте объект от [recvOffer](AS3_REF_RECV_OFFER.ru.md) для той же нативной
ячейки и значение из VM владельца. Функция `buildLocalValue` в примере
принадлежит приложению. Она проверяет отделённые данные и создаёт значение
объявленного типа. FlashVM сверяет исходное ограничение ABC и планы у
держателей. Несовместимое значение вызывает `TypeError` 1034.
Null следует правилам обычного присваивания классовому слоту.

True подтверждает публикацию замены. False означает конфликт ревизии.
Владелец может удерживать принятый объект до принятия решения. Вызов может
ждать, а ошибка транспорта может оставить исход неопределённым. Уточните
исход чтением текущего значения. Требуются AVM2 со StyxRPC и активный
маршрут создателя.

[Рабочий пример ActionScript](../../lib/styxrpc/tests/flashvm/fixtures/avm2/bridge/AuthoredCellExchange.as) ·
[Аналог в SDK](../../lib/styxrpc/reference/cell_commit.ru.md)
