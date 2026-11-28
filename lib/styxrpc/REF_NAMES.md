# Optional ADT field names on a Styx RPC module

[Русский](REF_NAMES.ru.md) · [FlashVM named binding](https://github.com/bhgv/flashVM/blob/master/flashVM/doc/STYX_RPC_NAMED_ADT.md) · [Compiled metadata](https://github.com/bhgv/flashVM/blob/master/tools/limbo-bootstrap/STYX-TYPE-TABLE.md#compressed-metadata)

The optional read-only `.ref-names` file describes field names at positions in the same held directory's `.interface`. A provider can omit this file or publish a subset of its methods. A selected method's map covers every `r[...]` reference site and may include plain ADT value sites, including elements of arrays, lists and channels. The compiler uses the same structural wire shape for a value ADT and a tuple. Only the name site distinguishes their presentation in FlashVM. Requests, results, updates and channel payloads use the established records.

## Wire format

The file is an immutable byte sequence with a maximum length of 32768 bytes. After the literal four-byte marker `RN1\n`, it contains one or more of the following entries, ending at EOF.

| Bytes | Meaning |
| --- | --- |
| 4 | Nonzero compiled signature, unsigned big-endian. |
| 2 | Size of the site list in bytes, unsigned big-endian. |
| 2–49 | Export name terminated by NUL, matching the `.interface` entry. |
| Site list | Repeated position, count and field names. |

Each site starts with the one-byte zero-based offset of `r` for a reference or the opening parenthesis of a value ADT. Count from the beginning of the full argument shape, including its outer list parenthesis. Add 128 to the offset in the full result shape. The outer list itself cannot have a site. The next byte is the number of direct fields, from 1 to 8. Each name is a NUL-terminated UTF-8 identifier of 1 to 63 bytes, excluding NUL. Sites appear in increasing offset order. Field names appear in declaration order and are unique within the site. Each export can appear once. In a compiled image, method entries follow export order.

For `combine`, `(r[b]c[i])` contains the argument ref at offset 1 and `((r[b]c[b]))` contains the result ref at offset 2. The metadata sites are 1 and 130. Both describe the single field `value`. The `b` in each shape still gives the field's type.

A record `Packet` with fields `sequence: int`, `text: string` and `missing: string` gives `((iss))` as a single result. Its site is 129. For a single `chan of Packet` result the shape is `(c[(iss)])` and the site is 131. [Verified Limbo declarations](tests/flashvm/packet_values.b#L8)

## Read or publish names

A consumer reads and verifies the optional file with [`styxrpc_module_ref_names_at_until`](reference/module_ref_names_at_until.md). Use [`styxrpc_ref_names_method`](reference/ref_names_method.md) to select one method and [`styxrpc_ref_names_site`](reference/ref_names_site.md) to inspect its fields. Keep the returned file alive while using the borrowed strings. An empty view denotes a positional module.

A C provider can attach compiler-compatible metadata to an initialized graph or channel module with [`styxrpc_graph_module_ref_names`](reference/graph_module_ref_names.md). Build the provider with `StyxRpc::serve`. The application supplies immutable bytes. Keep them alive through server destruction. The module checks every entry against its compiled profile before enabling the file. Rebuild consumers that allocate the public graph or channel module structs with the updated headers.

The portable codec in `StyxRpc::rpc` also supports [open](reference/ref_names_open.md), [entry iteration](reference/ref_names_next.md), [shape checking](reference/ref_names_shape.md), [profile checking](reference/ref_names_profile.md) and [site comparison](reference/ref_names_same.md). [Verified C example](examples/disvm/live_stage_client.c) · [C provider and malformed-metadata fixture](tests/ref_names.c)

## Compiled metadata

The compiler stores this table with the public declaration in one zlib stream. The live module presents the verified table as a separate read-only Styx file. [Image and protocol layout](DIS_INTERFACE.md)
