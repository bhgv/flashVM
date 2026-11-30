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

## Native record and typed RPC

1. [Limbo Owner](named-field_compound.b#L5) holds `title: string`,
   `total: big`, `child: ref Model` and `items: array of int`.
   `ref owner.items[indexonce()]` selects the original index 2 once.
   The publisher assigns a fresh array to `owner.items`. The captured
   reference stays with the first array.
2. [nativegraph](named-field_compound.b#L33) creates the value part.
   Four attachment locations contain placeholders. [compound](named-field_compound.b#L57)
   maps them to exact references. `copied` and `items[0]` stay ordinary
   values. A single `Message.Structure` carries the whole message.
3. The [AS peer](named-field_pair.as) reads `nativeRecord.child.hits` and
   assigns `nativeRecord.items[2] = 99`. Limbo checks 99 in the retained
   array and 71 in the new one. AS writes the minimum `big` using
   the String `"-9223372036854775808"`. Returned references retain their
   original identities.
4. [Relay.relay](ref-carrier_library.b) takes `chan of array of byte`,
   opens the descriptor through `Styxmodref.adopt`, edits the original
   `big` from 9007199254740992 to 9007199254740993, and returns
   the same descriptor on its result channel. [Caption.Text](ref-carrier_library.b)
   is a separate native pick example. This RPC returns the selected
   fields as `(int, string)`. AS builds a value with `id`, `text` and tag `Text`.
5. The [remaining operations](named-field_compound.b) verify a self
   cycle and shared child in a mixed graph, then edit a live Array.
   After deletion index 0 is absent and length is still 2.

Withdrawing a publication makes previously issued descriptors stale.
The pair confirms withdrawal of all four publications and releases its
channels and leases. [Array reference](../../../../flashVM/doc/STYX_RPC_NAMED_MEMBERS.md) ·
[Reference channel](../../../../flashVM/doc/STYX_RPC_BYTE_CHANNEL.md)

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
