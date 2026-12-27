# Observe TCP output progress in SWF 13

[Русский](README.ru.md) · [OutputProgressEvent guide](../../../doc/AVM2_OUTPUT_PROGRESS.md)

[OutputProgressMovie.as](OutputProgressMovie.as) verifies an explicit event,
clones a Number payload, then opens a loopback Socket. After `connect` it
writes a three-byte UTF-8 string and a four-byte big-endian integer. Before
flush the pending counter includes staged bytes; after flush a worker
owns its copy. On completion the owner receives `outputProgress`, closes
the connection and reconnects once to demonstrate reset of counters.

The independent ASC fixture substitutes its ephemeral loopback listening
port for 32123, compiles both optimization modes and checks the actual
seven wire bytes. Both execution engines and profile boundaries are tested.
The movie is not intended to connect to external servers.

Prerequisites: OS_PORTS, configured independent ASC SDK (`FVM_RUFFLE_ASC_ROOT`),
Python 3 and Java. From the configured FlashVM build directory:

```sh
cmake --build . --target flashvm_tests_avm2_output_progress
ctest -V -R '^flashvm_tests_avm2_output_progress$'
```

Expected final trace for each attempt: `sent 1 true 0` / `sent 2 true 0`,
followed by `closed 0`. A partial event may be coalesced. The loopback server
checks exact bytes and EOF; a denied or failed connection cannot be reported
as successful. No generated ABC or SWF is committed.

APIs: [Socket/flush/close](../../../doc/AVM2_SOCKET.md),
[OutputProgressEvent/bytesPending/bytesTotal](../../../doc/AVM2_OUTPUT_PROGRESS.md),
[host fvm_avm2_socket_pending](../../../doc/FVM_AVM2_SOCKET_PENDING.md),
[profile selection](../../../doc/AVM2_API_PROFILE.md). The worker is cancelled
on close and joined after quiescence. It does not own any guest object.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm2_socket_pending` | function | [include/flashvm/avm2_socket.h:27](../../../include/flashvm/avm2_socket.h#L27) |
<!-- source-links:end -->
