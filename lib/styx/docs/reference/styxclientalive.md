# styxclientalive

Copyright (c) 2026 bhgv — reference annotations; original component licenses remain applicable.

[Русский](styxclientalive.ru.md) · [Index](../index.md)

## Syntax

```c
#include <styx/client/client.h>

int styxclientalive(StyxClient *client);
```

## Library

Styx::client; hosted native build

## Parameters

| Parameter | Declaration | Meaning and constraints |
| --- | --- | --- |
| `client` | `StyxClient *client` | Native client/session context; retain or consume it exactly as specified by this API. |

## Description

Read the current local transport state. A sequential client reads the
snapshot independently of an active request. A multiplexed client reads its
connection and native multiplexer state. The snapshot describes the last
reported liveness at the time of the call.

## Return value

Return `1` for a live transport or `0` for `NULL` or a failed or closed link.

## Errors and ownership

The caller holds a live client reference throughout the call.

## Availability

Styx::client; hosted native build

## Example

Actual call-site excerpt; its enclosing source provides variable initialization and cleanup.

```c
int good = denied && !styxclientopen(denied, 1) && styxclientalive(client);
```

[Complete calling context](../../examples/memory_phy/main.c#L23)

## See also

- [Implementation](../../client/readable_parts/session-c/part-001.inc#L366)
- [Public declaration](../../client/client.h)
- [API index](../index.md)
- [Protocol and lifetime](../protocol.md)
- [Main-project help](https://github.com/bhgv/flashVM/blob/master/disVM/native/client/README.md)
