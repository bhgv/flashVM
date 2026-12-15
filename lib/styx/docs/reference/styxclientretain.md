# styxclientretain

Copyright (c) 2026 bhgv — reference annotations; original component licenses remain applicable.

[Русский](styxclientretain.ru.md) · [Index](../index.md)

## Syntax

```c
#include <styx/client/client.h>

int styxclientretain(StyxClient *client);
```

## Library

Styx::client; hosted native build

## Parameters

| Parameter | Declaration | Meaning and constraints |
| --- | --- | --- |
| `client` | `StyxClient *client` | Native client/session context; retain or consume it exactly as specified by this API. |

## Description

Acquire one reference to a borrowed live `client`. The reference count has
its own lock, so the call does not wait for an outstanding sequential RPC.

## Return value

Return `1` on success or `0` for `NULL` or an exhausted reference count.

## Errors and ownership

The caller holds a reference throughout the call and releases the new
reference with [styxclientfree](styxclientfree.md).

## Availability

Styx::client; hosted native build

## Example

Actual call-site excerpt; its enclosing source provides variable initialization and cleanup.

```c
int styxclientretain(StyxClient *client);
```

[Public declaration](../../client/client.h#L132)

## See also

- [Implementation: client/fd.c:54](../../client/fd.c#L54)
- [Public declaration](../../client/client.h)
- [API index](../index.md)
- [Protocol and lifetime](../protocol.md)
- [Main-project help](https://github.com/bhgv/flashVM/blob/master/disVM/native/client/README.md)
