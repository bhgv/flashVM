# Player 9 Socket

[Русский](AVM2_SOCKET.ru.md) · [Player 9 coverage](SWF9_COMPLETION.md)

`flash.net.Socket` exchanges binary data over a policy-authorized TCP
connection in the OS ports profile. Native jobs service the transport.
The VM owner delivers `connect`, `socketData`, `close`, `ioError` and
`securityError`. Wait for `connect` before calling I/O methods.

The AS3 `Security.loadPolicyFile(url)` binding accepts explicit
`xmlsocket://host:port` policy endpoints for XMLSocket in the OS ports profile.
The registration belongs to the originating hostname and scheme. An installed
host policy takes precedence. A null URL raises `TypeError #2007`.
[AS3 binding](../src/avm2/library_connections.cpp) ·
[Endpoint selection](../src/standard/connection/xml_socket_security.cpp)

| API | Behaviour |
| --- | --- |
| `connected`, `bytesAvailable` | Read the connection state and number of unread bytes. A packet can be split across data events. |
| `endian`, `objectEncoding` | Select the byte order for numeric and length fields and the AMF version for object reads and writes. Defaults are big endian and AMF3. |
| `IDataInput` reads | Decode from the unread prefix. A fixed-size read that needs more bytes raises `EOFError #2030` and leaves the prefix intact. `readUTFBytes` consumes the requested count and stops the returned string at a zero byte. |
| `IDataOutput` writes, `flush()` | Encode to the pending output. `flush()` hands those bytes to the native job for transmission. |
| `close()` | Retire the active connection and discard its buffers. The same Socket can connect again. The peer's closure generates `close`. Script reads, writes, flushes or closes on a disconnected Socket raise `IOError #2002`. |

For SWF 13 / FP11.0, see [output progress](AVM2_OUTPUT_PROGRESS.md).

Use the loopback test to check both execution engines and Flex
configurations. Its server checks the request bytes before responding,
then supplies one byte and waits for confirmation of the short read
before sending the remainder. The movie then checks local close, reuse
and peer close. Another run verifies the host policy veto.
[Fixture and test command](../tests/fixtures/avm2/README.md#player-9-proxy-socket-and-weak-listeners) ·
[Binary method binding](../src/avm2/socket.cpp) ·
[Transport and policy](../src/standard/connection/xml_socket.cpp)

Local AVM2 policy — [fvm_context_set_avm2_local_sandbox](FVM_CONTEXT_SET_AVM2_LOCAL_SANDBOX.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_context_set_avm2_local_sandbox` | function | [include/flashvm/avm2_api_profile.h:62](../include/flashvm/avm2_api_profile.h#L62) |
<!-- source-links:end -->
