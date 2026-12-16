# Ref.commitOffer

[Русский](AS3_REF_COMMIT_OFFER.ru.md) · [Implementation](../src/styxrpc/session_named_offers.cpp#L130)

Publish an owner-validated value if an offer's revision still matches.

```actionscript
var proposal:Object = publisher.recvOffer();
if (proposal !== null)
{
    var replacement:LocalClass = buildLocalValue(proposal.value);
    var applied:Boolean = publisher.commitOffer(proposal, replacement);
}
```

Pass the receipt returned by [recvOffer](AS3_REF_RECV_OFFER.md) on the same
native cell and a value built in the owning VM. The example's
`buildLocalValue` is application code that validates the detached data
and constructs a value of the declared type. FlashVM checks the existing
ABC constraint and the plans held by readers. An incompatible value
raises `TypeError` 1034. A null value follows the same class slot rules
as ordinary assignment.

True means the replacement was published. False indicates a revision conflict.
The receipt can be held by the owner until a decision is made. The call
can wait and a transport failure can leave the result uncertain. Read the
current value to reconcile. Requires AVM2 with StyxRPC and a live creator route.

[Working ActionScript case](../../lib/styxrpc/tests/flashvm/fixtures/avm2/bridge/AuthoredCellExchange.as) ·
[SDK equivalent](../../lib/styxrpc/reference/cell_commit.md)
