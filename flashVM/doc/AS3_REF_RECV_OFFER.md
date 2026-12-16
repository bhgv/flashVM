# Ref.recvOffer

[Русский](AS3_REF_RECV_OFFER.ru.md) · [Implementation](../src/styxrpc/session_named_offers.cpp#L96)

Receive the queued graph on the publishing `flashvm.Ref`.

```actionscript
var proposal:Object = publisher.recvOffer();
if (proposal !== null)
{
    trace(proposal.value);
}
```

The method takes no arguments and returns null for an empty queue. A received
object contains the detached graph at `value` and retains the native
identity and revision required by [commitOffer](AS3_REF_COMMIT_OFFER.md).
The call consumes the offer and can wait for Styx to deliver the reply.
A transport or decode failure raises an exception and can lose the consumed
offer. Use the publishing reference or its issuer-owned lease. Releasing
the returned object releases its retained lease.

Requires AVM2 with StyxRPC and a live type 7 creator route.
[SDK equivalent](../../lib/styxrpc/reference/cell_recv_offer.md)
