# Return live channels with copied values and graph changes

[Русский](CHANNEL_RESULTS.ru.md) · [SDK examples](../README.md) · [Provider contract](../../reference/channel_module_init.md)

The native Limbo client loads the same compiled interface from two providers. One is a source-built AS2 movie in the stock FlashVM player. The other is a C program linked to the independently built hosted SDK. Both produce a tuple with a ref alias and two queues, a duplex string endpoint, and a duplex rendezvous for int.

## Build and run

Run from the repository root. The paths below assume a built native DisVM and Limbo bootstrap, the paired FlashVM player and the AS2, FIR and SWL tools. For C, configure [the hosted SDK](../../README.md#build) with `STYXRPC_EXAMPLES=ON` and build `styxrpc-channel-results-device`.

```sh
python3 lib/styxrpc/tests/flashvm/mixed_pair.py \
    --source disVM --runtime build/disvm/disvm \
    --limbo build/disvm/bootstrap/limbo-bootstrap \
    --player build/flash/flashvm_styx_player \
    --as2 out/as2/as2_viewc --fir out/fir/fir1 \
    --fir-opt out/fir/fir1_opt --swl out/linker/swl --result-channels
```

```sh
python3 lib/styxrpc/examples/disvm/channel_results.py \
    --source disVM --runtime build/disvm/disvm \
    --limbo build/disvm/bootstrap/limbo-bootstrap \
    --device build/rpc/styxrpc-channel-results-device
```

Add `--jit` to exercise the JIT. Add `--tcp` for loopback TCP. With neither option the test uses the interpreter and a Unix socket. Both modes print `PASS native result-channels RPC paired VMs`. The C runner also requires `PASS independent C result provider` from the device. The run fails if a required exchange, retirement or process exit cannot be confirmed. Both runners close the carrier and remove their temporary build directory.

## Follow the compiled call

1. [The Limbo contract](../../tests/flashvm/result-channels_pair.b) declares `compose(box, option, absent)` with input shape `(r[i]is)` and result shape `((r[i]a[c[i]]c[s]))`. `absent` is a nil string, decoded as `null` by AS. It supplies an explicit nil for channel positions in the View-compiled movie. The [movie harness](../../tests/flashvm/result-channels_pair.as) publishes the exact compiled signature under `channel-results.dis`.
2. [The AS callback](../../tests/flashvm/result-channels_compose.as) sets the original box field to its value plus five. It returns the box, an array with two appearances of one integer queue plus nil, and a separate string queue. The C callback uses [`styxrpc_graph_diff`](../../reference/graph_diff.md) and the positional ref index, then writes current-group keys into the result child.
3. The provider commits the callback result and updates together. Every live channel leaf receives the new module token. The client changes the returned alias and observes that original box. Receiving 71 through an integer alias and `"label"` from the other route proves that the two keys have separate queues. A later write through one alias is read through the other.
4. The next attempt deliberately produces an invalid result after staging a ref update. AS refuses a descriptor with nine slots. The C device stages one key under incompatible element types. The caller sees a remote error and its original box stays at 41. A third call returns only nil channel leaves and applies its update to 46 without acquiring a channel lease.

## Use both directions after the callback

The [buffered initializer](../../tests/flashvm/result-channels_buffered.as) retains its owner endpoint and returns it from the string function. It successfully queues `"hello"`, then observes false when attempting a second send into the same one-slot outgoing FIFO. The Limbo client reads that seed and sends `"from-dis"` in the other direction. Between frames the movie takes it from the incoming FIFO and sends `"echo:from-dis"`.

The [rendezvous initializer](../../tests/flashvm/result-channels_meeting.as) creates zero slots. A Limbo `alt` has a send on this result and an idle branch on a separate local channel. Only the result branch completes. A second `alt` receives the sum 47. The owner keeps the computed value while its send returns false, and discards it after confirmation. The fixture uses nonempty text and nonzero integer values for its View predicates. In ordinary AS2, compare a polled result with `undefined` to distinguish idle from a received null, zero or empty string.

```limbo
# The idle local channel stays unready. The owner matches the remote send.
idle := chan of int;
alt {
sync <-= 42 => ;
unexpected := <-idle => raise "idle branch selected";
}
```

[The C device](channel_results_device.c) builds its module with the same signatures, owns the module registry, and drives the mailbox between calls to [`styxrpc_server_step_for`](../../reference/server_step_for.md). Each function fid owns the publication and has independent retirement. The guest releases its channel aliases. The final `retired` probe confirms both result resources are inactive. The device destroys the server first, drops the two owner references and destroys the module and carrier.

[Mailbox construction](../../reference/channel_mailbox_result_create.md) · [Typed module output](../../reference/channel_module_init.md) · [AS endpoints and composite results](https://github.com/bhgv/flashVM/blob/master/flashVM/doc/STYX_RPC_RESULT_CHANNELS.md)

## Live ADT field profile

Mounted DisVM modules advertise `unibus-channel-4` in `.unibus-version`.
A native caller advertises the negotiated profile alongside its reverse bus.
Profile 4 adds independently retained reverse references and indexed
operations. Profile 3 supports scoped references and whole-field operations.
The C SDK accepts the value and live profiles. Its typed channel validator
can carry a live record on the issuing route, including an echo.
Set `registry.live_refs = 1` before publishing a C module to select v4.
Its channel result can provide a lease-owned field service for relative keys.

| S-record tag | Body |
| --- | --- |
| 37 | Graph index byte and a 16-byte object key. Later aliases use tag 10 with the index byte. |
| 38 | Field ordinal byte and issued key. |
| 39 | Field ordinal byte, issued key and one typed value S-record. |
| 40 | Field ordinal byte, issued key, expected value and replacement value as complete S-records. |
| 41 | Graph index byte, 16-byte object key and either a 4-byte big-endian reverse PID or a 16-byte module token. |
| 42 | Graph index byte, 16-byte object key and a 4-byte big-endian reverse PID. |
| 43 | Field ordinal and key, optionally followed by an array index. Requests an array identity from that slot. |
| 44 | Array identity in a confirmed field reply. Contains a 16-byte key and 4-byte big-endian length. |
| 45 | Element field ordinal, 16-byte array key and 4-byte big-endian index. |
| 46 | Indexed address followed by a replacement S-record. |
| 47 | Indexed address followed by expected and replacement S-records. |
| 48 | Zero ordinal, 16-byte array key, 4-byte first index and 4-byte nonzero element count, both in big-endian order. |
| 49 | The tag 48 address followed by a graph record (tag 110) containing one typed array of exactly that count. |

The reply to tag 48 contains the same single-array graph after the status
byte. Each complete wire record fits within 64 KiB. The provider validates
the shape, bounds and decoded value count before committing tag 49.

The owner derives the field offset from the admitted type and ordinal.
The typed UniBus response has tag 30. Its first byte is 1 for confirmation,
0 for an observed comparison conflict, or 255 for refusal. A confirmed
read includes the typed value after that byte. Strings use their string or
nil record. Other managed fields use a graph record containing the one
field with its admitted shape. Writes, conflicts and
refusals carry only the status. A returned module bus uses the existing
token preface on the opened operation fid. A reverse grant selects
`.prog/<pid>/.unibus` in that session. A receiver of tag 42 can retain the
service with an open read-only fid before the enclosing call completes.
Operations use a separate read/write fid. The publisher and open fids hold
the shared service. The array key binds the exact selected array, including
when the ADT field is later replaced. A grant can relay reads, writes and
comparisons to the upstream owner.


The standalone SDK fixture issues its own native object on a v4 result
channel. Limbo mutates the C integer, string and an original array element
and returns the exact reference. The paired ActionScript fixture checks an
owned ADT and relays a received ADT through a separate result lease. Both
fixtures exercise ordinary channel sends and receives in interpreter and
JIT runs over Unix sockets and TCP.

[C issuer](live_stage_channel_owner.inc) · [FlashVM issuer](../../tests/flashvm/live-stage_owned.as) · [Relay](../../tests/flashvm/live-stage_relay.as)

[C field operations](../../reference/channel_field_until.md)

[Shared definitions](../../protocol/call_record.h) · [Native DisVM example](https://github.com/bhgv/flashVM/blob/master/disVM/examples/remote-scalar/STYX-CHANNEL.md#references-in-composite-elements)
