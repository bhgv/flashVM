# AVM1 XMLSocket and LocalConnection

[Русский](AVM1_CONNECTIONS.ru.md) · [SWF 1–8 compatibility](SWF8_ROADMAP.md)

## XMLSocket

SWF 5–8 can use `new XMLSocket()`, `connect(host, port)`, `send(value)`
and `close()` in builds with [`OS_PORTS`](../cmake/BuildDefinitions.cmake#L11). Pass `null` for the host to use the
source movie's hostname. `send()` converts its argument to text and queues it
with a trailing NUL. The worker resolves the peer, connects and splits incoming
TCP bytes at each NUL, including empty messages and messages spanning reads.

Assign `onConnect(success)` to check the connection, and either `onData(text)`
to receive text or `onXML(document)` to use the standard XML parser.
The default `onData` invokes `onXML` with a new document. A peer disconnect
delivers `onClose` after the complete messages. `close()` cancels the attempt
and its queued events. Calling `connect()` again replaces the previous attempt.

```actionscript
var socket = new XMLSocket();
socket.onConnect = function(ok) {
    if (ok) {
        this.send("<hello />");
    }
};
socket.onXML = function(message) {
    trace(message.firstChild.nodeName);
};
socket.connect(null, 8001);
```

By default an HTTP(S) movie can connect to its source hostname. For trusted
local files or additional destinations, install a host callback with
[`fvm_avm1_set_xml_socket_policy`](../include/flashvm/avm1_connections.h#L30). Ports below 1024 are rejected before the
callback. The socket uses plain TCP. Flash socket policy discovery and the
full Flash local sandbox are open. A native DNS lookup can delay context
destruction on platforms with synchronous name resolution.

## LocalConnection

SWF 6–8 can register a receiver with `connect(name)` and queue
`send(name, method, ...args)` from another LocalConnection. Each receiver
connects to one name at a time. Names are case-insensitive. An ordinary name
uses the sender's domain, an explicit `domain:name` selects a domain, and an
unqualified name starting with `_` selects a shared name within the runtime.

```actionscript
var receiver = new LocalConnection();
receiver.showMessage = function(message) {
    trace(message.text);
};
receiver.connect("preview");

var sender = new LocalConnection();
sender.onStatus = function(info) {
    trace(info.level);
};
sender.send("preview", "showMessage", {text: "Hello"});
```

`send()` returns whether the message was queued. The sender's `onStatus`
reports `level = "status"` for an admitted receiver and `level = "error"`
when no receiver accepts the message. Call `domain()` to inspect the movie's
domain. Receivers can supply `allowDomain(senderDomain)` for a different
origin or to restrict senders from the same domain. An HTTPS receiver uses
`allowInsecureDomain(senderDomain)` for an unencrypted sender in the SWF 7–8
profile. SWF 6 uses a superdomain for channel names and `domain()`. When
either endpoint uses SWF 7 or later, authorization uses the exact hostnames.
Call `close()` to unregister the receiver.

AMF0 arguments are copied at send time, with a 40 KiB limit. Ordinary objects,
arrays, Date and XML values can be transferred, including repeated object
references and cycles. Each receiver owns its deserialized objects. Contexts
that share one [`FVM_Runtime`](../src/core/runtime.hpp#L221) can exchange messages.

## LocalConnection between Linux processes

The native Linux desktop player with [`OS_PORTS`](../cmake/BuildDefinitions.cmake#L11) connects FlashVM instances
running as the same effective user. Use the same ActionScript `connect()`
and `send()` calls in either process. A channel can have only one listener
in the process namespace. Its name becomes available when the listener closes
or the process exits.

The owner checks the peer's Unix credentials before exchanging a bounded
packet. The receiver applies the same SWF domain rules as an in-runtime
receiver. The owner loop queues the copied AMF0 packet and reads an
acknowledgement without blocking for the other process. A missing channel,
denial, expired exchange or disconnect produces `onStatus` with
`level = "error"`. A pending exchange has a three-second deadline.

In custom hosts, call `fvm_avm1_enable_local_connection_ipc(context)` on the owner
before binding or sending on a context. The return is [`FVM_OK`](../include/flashvm/flashvm.h#L44) when enabled,
[`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) for an invalid context or an existing in-flight route,
or [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48) when the build or the host lacks Linux Unix socket binding. Repeated calls on an
enabled context succeed. The VM owns the socket descriptors and closes them
during context teardown. Poll both owners, including when their movies are idle.
The desktop's managed source mode leaves this opt-in to the host.

The native trust boundary is the effective Linux UID. A different program
running with that UID can implement this wire format and supply its own
origin metadata. Adobe player interoperability and other OS transports remain
open. [Linux socket port](../ports/linux/local_ipc.c) ·
[Owner dispatch](../src/standard/connection/local_ipc.cpp)

## Embedding

[`fvm_advance`](../include/flashvm/flashvm.h#L97) delivers connection callbacks, including on idle calls that
advance zero frames. [`fvm_movieclip_advance`](../include/flashvm/movieclip.h#L166) also delivers them after each
tick. Custom owner loops can call [`fvm_avm1_poll_connections`](../include/flashvm/avm1_connections.h#L48) directly.
The worker owns the TCP connection and byte buffers. ActionScript callbacks
run on the context owner.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_advance` | function | [include/flashvm/flashvm.h:97](../include/flashvm/flashvm.h#L97) |
| `fvm_avm1_enable_local_connection_ipc` | function | [include/flashvm/avm1_connections.h:39](../include/flashvm/avm1_connections.h#L39) |
| `fvm_avm1_poll_connections` | function | [include/flashvm/avm1_connections.h:48](../include/flashvm/avm1_connections.h#L48) |
| `fvm_avm1_set_xml_socket_policy` | function | [include/flashvm/avm1_connections.h:30](../include/flashvm/avm1_connections.h#L30) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `fvm_movieclip_advance` | function | [include/flashvm/movieclip.h:166](../include/flashvm/movieclip.h#L166) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Runtime` | struct | [src/core/runtime.hpp:221](../src/core/runtime.hpp#L221) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
| `OS_PORTS` | DEFS switch | [cmake/BuildDefinitions.cmake:11](../cmake/BuildDefinitions.cmake#L11) |
<!-- source-links:end -->
