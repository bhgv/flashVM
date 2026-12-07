# Standalone Styx channels

[Русский](STYX_RPC_LOCAL_CHANNELS.ru.md) · [Channel API](ACTIONSCRIPT_EXTENSIONS.md#channels) · [Two FlashVM peers](STYX_RPC_PEER_CHANNELS.md)

The ordinary desktop player can create private UniBus channels without a
connected FlashVM or DisVM. It starts the existing Styx channel server on a
private Unix socket pair at the first channel or live worker record. The
movie and its workers share that session. There is no listener to configure.

A native Linux64 [`OS_PORTS`](../cmake/BuildDefinitions.cmake#L11) build enables
this service by default. CMake builds the C SDK from the sources under `lib/`.
Set `CMAKE_PREFIX_PATH` to select an installed hosted SDK. An external SDK
used with the shared player host needs position-independent archives.
If the existing build directory has `FVM_ENABLE_STYXRPC=OFF`, reconfigure
it with `-DFVM_ENABLE_STYXRPC=ON`.

```sh
cmake -HflashVM -Bbuild/flash -DFVM_BUILD_DESKTOP_FRONTEND=ON
cmake --build build/flash --target flashvm_player
```

`new Channel()` creates a FIFO with no VFS path. Send scalar values, graphs
and live `ref` operands through its ordinary `send` method. Pass the channel's
`token` to a worker, which can use `new Channel(token)` to open its own fid.
Keep the original open through admission. A token issued by a standalone
movie is valid only on its session.

## fvm_styxrpc_local_channels

```c
FVM_Result fvm_styxrpc_local_channels(FVM_Context *context);
```

Include [flashvm/styxrpc_channel.h](../include/flashvm/styxrpc_channel.h) and link
the `flashvm_styxrpc` target. Call on the VM owner after installing the standard
objects and before executing user code. The function installs the `Channel`
constructor and its worker record codec. Install the `Async` namespace through
[`fvm_async_install`](../include/flashvm/async.h#L15) when the host runs compiled `asinc` code.

It returns [`FVM_OK`](../include/flashvm/flashvm.h#L44) when attached, including repeated calls on that context,
[`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) for a missing context or conflicting host setup,
[`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46) when setup storage cannot be allocated, or
[`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48) when the bridge was built without native Unix OS ports.
Failures starting the socket pair are reported at first use. Movie teardown
cancels and joins its workers before stopping the service. The movie owns
the attached state. Child workers borrow it through their lifetime.

[Implementation](../src/styxrpc/local_channels.cpp) · [SDK local server](../../lib/styxrpc/reference/named_peer_local.md)

## Run the regression

From the repository root, use the compiled AS2, FIR and SWL tools. The driver's
SDL dummy backend needs no window server. It verifies a mixed `thread.run`
argument, a reply with a worker-created reference, a private channel shared by
token and cancellation of an `asinc` receive during movie teardown.

```sh
python3 ide/tests/check_flash_peers.py --standalone-channels \
  --player build/flash/frontend/flashvm_player --as2 build/as2/view/as2_viewc \
  --fir build/fir --swl build/linker/swl
```

Expect one PASS for each execution mode. Worker input and result run through
the same service. Since 0.2015 the per-record `L` limit is the UniBus
format limit of 16 MiB.

[Test movie](../tests/styxrpc/standalone-channels.as) · [Waiting worker](../tests/styxrpc/standalone-channel-wait.as)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_async_install` | function | [include/flashvm/async.h:15](../include/flashvm/async.h#L15) |
| `FVM_Context` | struct | [src/core/runtime.hpp:353](../src/core/runtime.hpp#L353) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_styxrpc_local_channels` | function | [include/flashvm/styxrpc_channel.h:172](../include/flashvm/styxrpc_channel.h#L172) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
| `OS_PORTS` | DEFS switch | [cmake/BuildDefinitions.cmake:11](../cmake/BuildDefinitions.cmake#L11) |
<!-- source-links:end -->
