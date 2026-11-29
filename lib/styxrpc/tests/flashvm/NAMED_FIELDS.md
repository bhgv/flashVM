# Native Limbo ADT fields in a paired StyxRPC session

[Русский](NAMED_FIELDS.ru.md) · [Styxfield guide](../../../../disVM/runtime/STYX-NATIVE-FIELDS.md) · [Int32 wire profile](../../reference/module_ref_port.md)

The [Limbo application](named-field_pair.b) publishes the `hits` and
`misses` fields of one native [Model ADT](named-field_pair.b#L10).
The host compiler captures `hits` before publication with `ref choose(first).hits`.
The fixture verifies one evaluation of `choose` and checks a captured pick
field after leaving its case, including refusal for a mismatched tag.
The [AS participant](named-field_pair.as) attaches both references and
can inspect either field. It writes `hits` and forwards both references
with their original modes.

| Step | What the pair verifies |
| --- | --- |
| Publish | A failed capture withdraws its provisional file. The two real exports retain the original Model even when the publisher's variable is rebound. |
| Read and write | Direct Limbo assignments show up in AS. AS writes the signed Int32 minimum into the original `hits`. Reassigning the local AS root alias leaves the field live through the other binding. |
| Forward | The returned references preserve Qid, path and mode. The channel can close before further reads or writes. |
| Refuse | The `misses` reference is read-only. An explicit accessor on the replacement export declines one write without changing the field. |
| Replace | Closing both owners withdraws the files. At the same pathname a new field gets a different identity and old references fail. |

The Limbo app owns the field publications. `Field.close()` stops each
owner process. Both participants close their channel handles. Limbo also
closes the forwarded handles after verifying staleness.

## Run

Use the [paired workspace command](../../../../disVM/runtime/STYX-CHANNEL.md#acceptance)
from the repository root with `--named-field`. It compiles the Limbo
adapters and ADT and builds the ActionScript SWF. The driver creates the
parent directories for the temporary `.var` exports. Add `--tcp` or
`--jit` to exercise TCP and JIT. Expected output is
`PASS native named-field RPC paired VMs`. A failed check reports the field, identity or permission contract it found violated.

[Styxfield.publishintref](../../../../disVM/runtime/styx-field-api/publishintref.md) ·
[Styxfield.Field.close](../../../../disVM/runtime/styx-field-api/close.md) ·
[AS send](../../../../flashVM/doc/STYX_RPC_NAMED_SEND.md) ·
[AS recv](../../../../flashVM/doc/STYX_RPC_NAMED_RECV.md)
