# Ref.offer

[English](AS3_REF_OFFER.md) · [Именованные ссылки](AS_VARIABLE_REFS.ru.md#as3-в-swf-9) · [Реализация](../src/styxrpc/session_named_offers.cpp#L190)

Предложить отделённый граф замены через полученную корневую классовую ссылку `Ref`.

```actionscript
import flashvm.Ref;

function propose(cell:Ref):Boolean
{
    return cell.offer({comment: "reviewed"});
}
```

Единственный параметр задаёт полную замену в переносимом Object или Array.
Общие ссылки и циклы сохраняются. Вызов читает текущую ревизию и пытается поставить граф для
неё. Чтобы связать правку с ревизией, прочитанной заранее, используйте
[вызов SDK или Limbo](../../lib/styxrpc/reference/cell_offer.ru.md), в котором
ревизия передаётся явно.

True означает, что владелец может принять граф. False означает изменение
ревизии, существующее предложение или закрытого создателя. Видимое значение
обновляется отдельной записью. Ошибка Styx может вызвать исключение.
При неопределённом исходе предложение уже может быть доступно владельцу.
Требуются AVM2 со StyxRPC и реестр с поддержкой предложений.

[Ref.recvOffer](AS3_REF_RECV_OFFER.ru.md) ·
[Парная проверка](../../lib/styxrpc/tests/flashvm/fixtures/avm2/bridge/AuthoredCellExchange.as)
