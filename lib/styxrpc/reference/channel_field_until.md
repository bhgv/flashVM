[Русская версия](channel_field_until.ru.md) · [C SDK](../README.md)

# styxrpc_channel_field_until

Read or replace one field of a live ADT received on a typed UniBus channel.
The same function can capture an array field and access one of its elements.
It uses the existing module lease or reverse Styx session.

```c
#include <styxrpc/channel_client.h>

StyxRpcStatus styxrpc_channel_field_until(const StyxRpcFieldTarget *target,
    const void *replacement, size_t size, void *reply, size_t capacity,
    StyxRpcChannelResult *result, unsigned timeout_ms,
    StyxRpcCallStop stop, void *state);
```

| Parameter | Meaning |
| --- | --- |
| `target` | Borrowed address. Set `reference` to the live ADT node in a validated channel element and `ordinal` to the zero-based flattened field number. Set `lease` and `route_index` for a module channel or `reverse` and `pid` for a reverse channel. An explicit grant in the node carries its own token or PID. |
| `target->view` | Set to 1 for a read that captures the selected array. The reply contains a view record or nil. Otherwise use 0. |
| `target->array`, `target->index` | For an element operation, borrow the view record from this service, select the zero-based index and use `ordinal` for the element's field. Use ordinal 0 for a scalar element. Leave `array` null for an ADT field. |
| `target->count` | Zero for a field or element. A positive number selects a range starting at `index`. Use the captured `array` and zero `ordinal` and `view`. Read or write a graph with one typed array of exactly `count` elements. |
| `target->expected`, `target->expected_size` | Optional complete scalar record for a conditional replacement. A confirmed mismatch returns `STYXRPC_OK` and `selected == 0`. Use null and zero for an unconditional operation. |
| `replacement`, `size` | Null and zero to read. Supply one complete typed S-record to write. Scalars and strings use their value records. Managed fields such as arrays and references use a singleton graph record. |
| `reply`, `capacity` | Caller-owned response storage in bytes, up to `STYXRPC_MANAGED_LIMIT`. Keep it alive while using the returned view. |
| `result` | On success, a read sets `value` and `size` to the full field record in `reply`. A write has an empty value. Errors preserve the caller's result. |
| `timeout_ms` | Operation budget from 1 to 60,000 milliseconds. |
| `stop`, `state` | Optional cancellation predicate and borrowed argument. The call serializes I/O on its owner and closes the temporary operation fid. |

`STYXRPC_OK` confirms the read or replacement. `STYXRPC_REMOTE_ERROR`
reports a refusal from the owner. `STYXRPC_INVALID` reports invalid inputs,
framing or transport failure. `STYXRPC_MORE` reports expiration of the
polling budget. Cancellation returns `STYXRPC_CANCELLED` or
`STYXRPC_CANCELLED_UNCERTAIN` according to submission state. Treat a timeout
or uncertain cancellation during a replacement as an unknown write outcome.

Keep the issuing route alive throughout the call. A tag-42 reverse service
can be retained past its issuing call by opening its `.unibus` read-only
before the issuing scope ends. Close that fid when its references are no
longer used. The field operation itself uses a separate read/write fid.
Indexed operations require the profile announced as `unibus-channel-4`.

[C example](../examples/disvm/live_stage_channel_fields.inc) · [Wire layout](../examples/disvm/CHANNEL_RESULTS.md#live-adt-field-profile)
