# Adaptive UniBus message lanes

**Byte-pressure admission (0.3068).** A new [size trigger](reference/message_lanes_size_trigger.md) proposes a lane when a fitting prefix of a single tag reaches the configured encoded-byte threshold, even for one large record. The count, age and RTT triggers and existing wire schemas are unchanged. The SDK default leaves the size trigger disabled; the mounted adaptive DisVM profile enables it at half its ordinary message payload budget. This is independent of total logical transfer length.

[Русский](MESSAGE_LANES.ru.md)

The hosted C SDK can open a dedicated TCP/TLS lane for a burst of ordinary
UniBus messages. A burst is eligible when the pending message count, oldest
pending age or measured base-port round-trip time reaches a configured
threshold. The controller selects a prefix for one application tag. The
original port carries the invitation, acceptance and completion. Both peers
can opt into multiple simultaneous lanes per direction, with one active
epoch per tag. Each lane closes when its batch completes or fails.

Each application tag has an independent 64-bit sequence in each direction.
The receiver uses the existing [UniBus ordered queues](../libunibus/README.md)
across both paths. A later message of the same tag can arrive by the original
port before the batch if the receiver grants enough reorder credit. It stays
in the ordered queue until the gap closes. A callback for another tag can
run during that wait. On refusal, an expired invitation or a failed lane, the
sender queues the same encoded packets on the original port. The receiver
discards duplicates of already admitted packets.

## Set up the SDK

1. Build on Linux with `-DSTYXRPC_HOSTED=ON -DSTYXRPC_BULK_TLS=ON
   -DSTYXRPC_MESSAGE_LANES=ON`, an installed UniBus SDK with
   `Unibus::queues`, and the [TCP/TLS prerequisites](BULK_TCP.md).
   Link `StyxRpc::message_lanes` alongside the existing client or server
   target. Enable the profile at both ends of a dedicated message port.
2. [Create](reference/message_lanes_create.md) one controller per endpoint.
   Supply the allowed application tags, opposite side numbers, numeric
   local and peer addresses, and a fresh shared 32-byte session key from
   trusted setup. The SDK derives a distinct TCP/TLS key for each epoch.
   Configure queue, batch, reorder and timing budgets for the application.
3. [Get the two registrations](reference/message_lanes_types.md) and add
   them to the port specification. Their direction-local send tags must
   be free in this port. Keep the controller alive while the port can use
   these registrations. To allow multiple lanes, add the [third capability
   registration](reference/message_lanes_parallel.md) before opening the
   port. The base profile uses one additional lane per direction until
   both peers advertise higher capacity.
4. [Send](reference/message_lanes_send.md) a message with an application tag
   and monotonic timestamp. After `MORE`, retry it when queue space is
   available. [Step](reference/message_lanes_step.md) on the port owner
   and continue the existing UniBus event loop. Step after a transport
   notification or readiness event. After MORE use
   [next_delay](reference/message_lanes_next_delay.md) to arm only the
   earliest future deadline, or wait indefinitely when it returns -1.
   Callbacks run on the port owner.
   Workers signal readiness through the optional `notify` callback.
   The callback can be invoked concurrently.
5. On port shutdown retire the registrations and [close](reference/message_lanes_close.md)
   the controller. A terminal base port loss ends the local delivery
   guarantee. Applications that need recovery across sessions must
   reconcile unconfirmed effects at their own layer.

## Control and ordering

The base registry advertises `styxrpc.unibus.lanes` v1 and the existing
`styxrpc.bulk.tcp.tls` v1 transport control. Fields below are unsigned
big-endian. The directional epoch ID is positive. Its low bit identifies
the originator, and each originator uses increasing IDs for one session.

When both peers declare `styxrpc.unibus.lanes.parallel` v1, each sends its
positive per-direction slot capacity as a four-byte unsigned big-endian
value in that schema. Each sender uses the smaller of its local slot
capacity and the peer's advertised capacity. The original invite, reply,
data and TLS records keep their formats.

| Command | Body |
| --- | --- |
| 1 DATA | Command byte followed by one ordered S-record |
| 2 INVITE | Command, epoch u64, tag u32, first ordinal u64, record count u32, encoded byte count u64 |
| 3 READY | Command, epoch u64, granted overtaking records u32 |
| 4 REFUSE | Same fields as READY with zero credit |
| 5 DROP | Same fields as READY with zero credit, retires an unanswered or abandoned invitation |
| 6 PROBE | Command, probe identifier u64, zero u32 |
| 7 ECHO | Same fields as PROBE with the exact request identifier |

Only the selected tag enters a batch. All records of that tag use the same
sequence on both paths. The original port delivers older base records before
the invitation. The receiver calculates how many following same-tag records
can enter its reorder window and grants that many credits. The data worker
validates the tag, ordinal range, framing and exact size of the whole TCP
batch before it becomes eligible for dispatch. The original port stays
available for unrelated messages and for replay. The controller keeps its
original encoded frames until it can release them or queue them for replay.
Pending and replay queues belong to each tag. The scheduler rotates across
eligible tags. A failure releases its slot and sends only that tag's
retained frames back to the base port. The receiver can refuse another
batch when its aggregate encoded staging budget is occupied.

This SDK profile uses one-shot lanes. Set all three trigger fields to zero
for base-only delivery through the same ordered profile. The optional RTT
probe measures elapsed time from base-port enqueue to the owner processing
the reply, including queueing and dispatch time. Only one probe per direction
is outstanding. A sample is valid for the configured probe interval plus
the transport idle timeout. The count trigger groups tags with multiple
waiting records. Cooldown delays a failed tag's next offer.

## Run the two-process test

```sh
ctest --test-dir build -R '^styxrpc-message-lanes$' --output-on-failure
```

[The fixture](tests/message_lanes.c) mounts a TCP base port between two
processes. It wires both owners, triggers lane creation by count, age and RTT,
holds the TCP accept to force reordering, and repeats epochs on one session.
It also checks budget refusal, key mismatch, all-base delivery and an expired
invitation. Parallel cases verify two active lanes per direction, delivery
on the healthy lane before a stalled lane falls back, slot reuse, aggregate
staging refusal, asymmetric capacities and operation with a single-lane
peer. A zero exit code means that callbacks saw each expected record once
and in order.

[DisVM mounted host setup and interpreter/JIT tests](../../disVM/UNIBUS-MESSAGE-LANES.md)
