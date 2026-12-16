# Ref.offer

[Русский](AS3_REF_OFFER.ru.md) · [Named references](AS_VARIABLE_REFS.md#as3-in-swf-9) · [Implementation](../src/styxrpc/session_named_offers.cpp#L190)

Propose a detached replacement graph through a received class-typed root `Ref`.

```actionscript
import flashvm.Ref;

function propose(cell:Ref):Boolean
{
    return cell.offer({comment: "reviewed"});
}
```

The single parameter supplies a complete candidate as a portable Object or
Array. Shared references and cycles are preserved.
The call samples the current revision, then tries to queue the supplied graph
at that revision. To tie an edit to a separately sampled revision, use the
[SDK or Limbo call](../../lib/styxrpc/reference/cell_offer.md) which takes the
revision as an argument.

True means the owner can receive the graph. False indicates a competing
revision or proposal, or a closed creator. The visible value is updated
only by a separate write. Styx errors can raise an exception. After an
uncertain result the owner may already have the proposal. Requires AVM2
with StyxRPC and registry support for offers.

[Ref.recvOffer](AS3_REF_RECV_OFFER.md) ·
[Paired fixture](../../lib/styxrpc/tests/flashvm/fixtures/avm2/bridge/AuthoredCellExchange.as)
