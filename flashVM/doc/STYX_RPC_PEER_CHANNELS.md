# Named channels between two FlashVMs

[Русский](STYX_RPC_PEER_CHANNELS.ru.md) · [Paired player](STYX_RPC_PLAYER.md#connect-two-flashvms) · [ActionScript API](STYX_RPC_NAMED_CHANNEL.md)

Two current FlashVM peers enable named rendezvous on the attached connection
when they exchange the named-service capability in Styx attach. The role
`forward` hosts one libstyxrpc registry for both peers. The role `reverse`
mounts its service on an independent logical stream of the same carrier.

Both `vfs.chan(path)` and `os.chan(path)` use that registry. An absolute
path starts at its root and a relative path uses the caller's current
`vfs.pwd()` before joining. The channel namespace follows the forward
player's live callback tree. The root and existing traversable callback
directories admit free channel names. Ordinary files, directories,
`mounted` and reserved service paths refuse enrollment. A channel
reservation blocks callback publication at the same path and is hidden
from ordinary directory reads. If a parent is replaced, existing participants
can finish through their fids. New joins succeed after the old name retires.

The matching `send` and `recv` calls block. Native dispatchers advance the
rendezvous and cell operations while a movie is waiting. Its frames and
ordinary AS callbacks run on the movie owner once it is available. Closing
the last channel participant releases its name. A live shared cell keeps
its own lease. Connection loss cancels pending exchanges.

Numbers, strings, booleans, null, undefined and supported graphs pass
by value. Capture a writable AS slot with `ref` to pass a live cell.
Reading the reference accesses the cell. Bind the reference to an own field
to write through it, and use `send(ref bindings.alias)` to forward the same
cell. [ActionScript variable references](AS_VARIABLE_REFS.md)

## Relay an issued variable

Use the [live variable example](STYX_RPC_LIVE_VARIABLES.md) to transfer a shared
slot between two movies. To forward a received reference, use `port.send(ref state.alias)`.
The original owner still handles access. A read-only native reference stays
read-only after forwarding.

In a mixed pair, the Limbo or C owner sends a [module reference](../../disVM/runtime/STYX-MODULE-REFS.md)
over the named channel. The movie receives it through the same `recv()` interface.

## Run acceptance

Use the [paired player check](STYX_RPC_PLAYER.md#run-acceptance). It builds
the [caller](../tests/styxrpc/peer-named-caller.as) and
[provider](../tests/styxrpc/peer-named-provider.as) with AS2, FIR and SWL.
The movies exchange a graph with repeated references and a cycle, update
shared slots from each side, then read them after closing the channel.
The provider waits for another value when the test disconnects the caller.

The two movies also join one `new Channel(1)` by token, exchange a string
with a live reference and check full and empty results with `channel.NOWAIT`.
A local worker joins another channel using the same API.

The caller also gives a peer-owned reference and a 16 KiB string to
[`thread.runSuspended`](ACTIONSCRIPT_EXTENSIONS.md#thread-namespace-and-handles).
The [worker](../tests/styxrpc/peer-named-worker.as) changes the peer's cell and
returns two live references. The caller verifies both after `join()`, and the
provider confirms the final write. Run the same command with and without
`--tcp` for the TCP loopback and Unix-socket carriers.

The same check builds the [module caller](../tests/styxrpc/peer-module-refs-caller.as),
[provider](../tests/styxrpc/peer-module-refs-provider.as) and
[readiness callback](../tests/styxrpc/peer-module-refs-start.as). They relay
a writable and a read-only reference and verify that both reflect updates
to the original export after the channel closes.

The stock DisVM pair uses its named service on the existing mount. Limbo
can [relay exported Int32 variables of either VM](../../disVM/runtime/STYX-MODULE-REFS.md).
The [runnable Limbo example](../../lib/styxrpc/examples/disvm/REF_PORT_CANCELLATION.md) interrupts a wait on a FlashVM export.
Applications embedding the C SDK can use the
[hosted named peer](../../lib/styxrpc/reference/named_peer_host.md).

[Exchange between ActionScript and Limbo over private tokens](../../lib/styxrpc/tests/flashvm/PRIVATE_CHANNEL.md) checks a mixed record and Styx teardown.
