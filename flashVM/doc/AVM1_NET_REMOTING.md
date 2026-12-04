# Call an AMF0 service from AVM1

[Русский](AVM1_NET_REMOTING.ru.md) · [NetStream](AVM1_NET_STREAM.md) · [Data transport](AVM1_XML_DATA.md)

`NetConnection` in SWF 6–8 can send AMF0 messages to an absolute HTTP or
HTTPS endpoint. In a desktop build with an HTTP provider, `--async-loads`
keeps the owner's timeline and callbacks running while the host waits on
the gateway. The host resolves transport security and redirects using the
calling movie's source. An embedding host can accept the binary POST through
[`fvm_avm1_set_data_request_ex`](../include/flashvm/avm1_data.h#L78).

```actionscript
var connection = new NetConnection();
connection.connect("https://example.test/gateway");
var response = {};
response.onResult = function(value) {
    trace(value);
};
response.onStatus = function(error) {
    trace(error);
};
connection.onStatus = function(event) {
    if (event == undefined) {
        trace("The HTTP request failed");
    }
};
connection.addHeader("Application", false, "example");
connection.call("Example.echo", response, "hello");
```

`connect(url)` registers a gateway URI and returns `true` for a supported
scheme. HTTP remoting uses short-lived requests. It leaves `isConnected`
and `connected` false and sends no connection-success event. The local
`connect(null)` path enables `NetStream` and sends its normal status.

`addHeader(name, mustUnderstand, value)` sets an AMF envelope header.
Names compare case-insensitively. A replacement takes the last position in
the header list. When omitted, `mustUnderstand` is true and `value` is null.
The VM snapshots the header value at assignment and includes the current
header list when it submits a packet.

`call(command, responder, ...arguments)` snapshots the arguments and queues
the call. Pass null to skip responder callbacks. Calls queued together for
the same endpoint and caller can share one `application/x-amf` POST. Each
body is a strict array with its own references. The gateway's numbered
`/N/onResult` and `/N/onStatus` replies call that responder with the
decoded value on the owner thread. Transport errors, including HTTP 404,
call the connection's `onStatus()` with no arguments. Malformed packets
deliver no callbacks. Closing or reconnecting discards queued and late
replies for the previous endpoint.

An envelope can contain up to 64 calls and 32 headers, with a 1 MiB packet
limit. There are up to 32 unsent batches per context. This profile covers
HTTP AMF0. AMF3, RTMP, and all Flash Remoting server-side protocol extensions
remain open.

[Connection bindings](../src/standard/connection/net_connection.cpp) ·
[Owner batch dispatch](../src/standard/connection/net_remoting.cpp) ·
[Envelope codec](../src/standard/connection/amf_packet.cpp) ·
[Desktop loopback checks](../frontend/tests/netconnection_http.py)

## Persistent RTMP calls

Wait for `NetConnection.Connect.Success` on an admitted RTMP or RTMPS
application. `connection.call("method", responder, value)` sends a
sequence of AMF0 arguments on the application connection. `_result` and
`_error` deliver the first returned value to `responder.onResult` and
`responder.onStatus` respectively. Use a null responder for a one-way call.
Each application holds up to 32 responders. Closing the connection releases
them. Protocol operations such as `createStream` and `publish` are handled
by the NetStream methods. The AMF0 HTTP envelope and its headers keep their
own behavior.

A server that offers `FCSubscribe` can receive
`connection.call("FCSubscribe", null, "demo")`. Set `connection.onFCSubscribe`
to observe the status object. `FCUnsubscribe` and `onFCUnsubscribe` provide
the corresponding release and notice. Use the server's published stream
name and then call `NetStream.play` to receive media.
[RTMP setup](AVM1_NET_STREAM.md#receive-from-a-local-rtmp-application) ·
[Owner dispatch](../src/standard/connection/rtmp_rpc.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_set_data_request_ex` | function | [include/flashvm/avm1_data.h:78](../include/flashvm/avm1_data.h#L78) |
<!-- source-links:end -->
