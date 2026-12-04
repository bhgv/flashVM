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
[`fvm_avm1_set_xml_socket_policy`](../include/flashvm/avm1_connections.h#L33).
An installed callback decides before DNS or TCP and takes priority over
script-registered policies. Ports below 1024 are rejected before the callback.
The socket uses plain TCP. A native DNS lookup can delay context destruction
on platforms with synchronous name resolution.

### Discover a socket policy

For a cross-host connection from an HTTP(S) SWF 7 or 8, the worker first
checks TCP port 843 on the destination for a master policy. A master policy
can authorize the requested port or use `site-control` with
`permitted-cross-domain-policies="none"` or `"master-only"` to decline
supplemental policies. When the master is absent or permits supplemental
policies, the worker tries registered endpoints followed by the destination
port itself. An unrecognized or incomplete master policy denies the attempt.
The TCP application connection opens separately, at the numeric address that
supplied the permission. When the master permits another probe, that probe
also uses the master's numeric address.

### Register an explicit socket policy

For an HTTP(S) movie compiled to SWF 7 or 8, register a policy endpoint before
connecting to a separate host. The policy server and the application server use
the same hostname. They may listen on different ports.

```actionscript
System.security.loadPolicyFile("xmlsocket://messages.example.test:1800");
var socket = new XMLSocket();
socket.onConnect = function(ok) {
    trace(ok);
};
socket.connect("messages.example.test", 1801);
```

For a movie served from `app.example.test`, the policy server on port 1800 can
return the following document, followed by one NUL byte. It receives
`<policy-file-request />` followed by NUL on a separate TCP connection.

```xml
<cross-domain-policy>
    <allow-access-from domain="app.example.test" to-ports="1801" />
</cross-domain-policy>
```

`loadPolicyFile()` registers a location and returns `undefined`. The worker
fetches it when a matching cross-host connection needs authorization. The
registrations belong to the owning context and the movie's hostname and source
scheme. The worker opens the application socket at the numeric peer address
that returned a matching policy. The destination hostname must match the
registered hostname throughout.

The parser checks the entire NUL-terminated document within 16 KiB. Rules
accept exact hostnames, `*` and domain suffix patterns such as
`*.example.test`, plus comma-separated ports, inclusive ranges and `*`.
`secure="true"` requires an HTTPS source movie. Comments and a plain external
DOCTYPE are allowed. The worker performs no entity expansion or external DTD
loads and rejects unknown directives. The master, up to four registered endpoints, and the destination port
share a three-second probe budget. The result arrives through the usual
`onConnect(ok)` callback.

HTTP data uses a separate master file. See [Cross-domain HTTP
data](AVM1_XML_DATA.md#cross-domain-http-data). Explicit socket policy ports
and application ports below 1024 remain out of scope. The native worker uses
port 843 only for the automatic master probe. The full Flash local sandbox
remains open.

[Flash ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/System/security.html) ·
[Worker](../src/standard/connection/xml_socket_policy_open.cpp) ·
[Loopback regression](../tests/avm1_xml_socket_os_ports.cpp)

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
that share one [`FVM_Runtime`](../src/core/runtime.hpp#L268) can exchange messages.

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
advance zero frames. [`fvm_movieclip_advance`](../include/flashvm/movieclip.h#L167) also delivers them after each
tick. Custom owner loops can call [`fvm_avm1_poll_connections`](../include/flashvm/avm1_connections.h#L51) directly.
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
| `fvm_avm1_enable_local_connection_ipc` | function | [include/flashvm/avm1_connections.h:42](../include/flashvm/avm1_connections.h#L42) |
| `fvm_avm1_poll_connections` | function | [include/flashvm/avm1_connections.h:51](../include/flashvm/avm1_connections.h#L51) |
| `fvm_avm1_set_xml_socket_policy` | function | [include/flashvm/avm1_connections.h:33](../include/flashvm/avm1_connections.h#L33) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `fvm_movieclip_advance` | function | [include/flashvm/movieclip.h:167](../include/flashvm/movieclip.h#L167) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Runtime` | struct | [src/core/runtime.hpp:268](../src/core/runtime.hpp#L268) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
| `OS_PORTS` | DEFS switch | [cmake/BuildDefinitions.cmake:11](../cmake/BuildDefinitions.cmake#L11) |
<!-- source-links:end -->
