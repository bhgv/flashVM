# Deferred child unload, cancellation and reload

**Build:** executable files are generated from source; see [source-only builds](../../../../docs/SOURCE-ONLY.md).


[Русский](README.ru.md) · [Catalog](../../README.md#example-player-unload_loading) ·
[Exact lifecycle contract](../../../doc/MOVIE_UNLOAD.md).

This executable C89 host starts a SWF8 which creates child/grandchild/peer clips,
starts a delayed form request, then clears the child on the next timeline frame.
The old active request is cancelled, the grandchild's queued request never starts,
the peer request survives, and a later child request reloads the same instance.
Script assertions check identity, an own property, deleted child bindings, absence
of the cancelled poison field and successful unrelated/fresh data delivery.

Files: fully annotated [main.c](main.c), annotated timeline [start.as](start.as),
standalone standard-library [bytecode generator](make_movies.py), executable
`start.swf`, [slow](slow.txt)/[never](never.txt)/[peer](peer.txt)/
[fresh](fresh.txt) form files and delayed loopback [server](serve.py).
The AS file is an explanatory sketch; the executable SWF is emitted directly by
this generator. No test imports or unfinished compiler backend are required.

## Native build and run

Requirements: C89/C++98 compilers, CMake, Python3 for generation/server, target SDL2
SDK and a worker-capable native socket or libcurl provider. From repository root:

```sh
cmake -S flashVM -B build-unload -DFVM_BUILD_DESKTOP_FRONTEND=ON \
  -DFVM_BUILD_EXAMPLES=ON -DFVM_BUILD_TESTS=ON -DFVM_PLAYER_SOCKET_HTTP=ON \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-jit.defs"
cmake --build build-unload --target flashvm_player flashvm_example_unload_loading
python3 flashVM/examples/player/unload_loading/make_movies.py
python3 flashVM/examples/player/unload_loading/serve.py
```

From a second terminal:

```sh
./build-unload/frontend/flashvm_example_unload_loading http://127.0.0.1:8000/start.swf
./build-unload/frontend/flashvm_player --interpreter --async-loads --loads 8 --frames 600 --fps 1000 --mute http://127.0.0.1:8000/start.swf
ctest --test-dir build-unload -R 'unload_loading' --output-on-failure
```

Expected: blank stage and exit 0; HTTP startup, peer and fresh requests in that
order, optionally interleaved with the cancelled slow request. `/never.txt` must
not be fetched. Cancellation can occur before the slow socket reaches the server.
The server intentionally delays `slow.txt`; the client closes that obsolete socket.
A wrong fresh reply fails the bounded script assertion. The fast frame rate and
600-frame limit suit loopback demonstration, not an Internet timeout guarantee.

## Ownership and API

All calls use the native UI/VM owner thread. The synchronous player call borrows
stack descriptors, URL and provider userdata until return. Workers only manipulate
native bytes; the owner pins managed targets and joins workers before unpinning.
The script only queues unloading; the owner commits it after leaving VM execution.
No script value or VM pointer enters the network worker. [fvm_desktop_shutdown](../../../frontend/common/player.h#L65)
ends the SDK session after all request and window cleanup.

| C API | Purpose, ownership and blocking; guide |
| --- | --- |
| [fvm_desktop_background_supported](../../../frontend/common/background.h#L58) | Query worker capability without starting I/O; BACKGROUND_TRANSFER.md. |
| [fvm_desktop_options_init](../../../frontend/common/options.h#L53) | Initialize caller-owned scalar settings; PLAYER_CONFIGURATION.md. |
| [fvm_desktop_background_loader_init](../../../frontend/common/background.h#L22) | Initialize caller-owned provider policy without a worker; BACKGROUND_TRANSFER.md. |
| [fvm_desktop_socket_transfer_fetch](../../../frontend/common/socket_http.h#L86) | Native worker adapter with borrowed immutable policy and cooperative stop; SOCKET_TRANSPORT.md. |
| [fvm_desktop_http_transfer_fetch](../../../frontend/common/http.h#L52) | Alternate worker adapter; checks safe curl global initialization; BACKGROUND_TRANSFER.md. |
| [fvm_desktop_run_source_async](../../../frontend/common/background.h#L46) | Borrow descriptors throughout synchronous playback; child/form delivery occurs at owner safe points; BACKGROUND_TRANSFER.md. |
| [`fvm_desktop_shutdown`](../../../frontend/common/player.h#L65) | End native SDK ownership only after synchronous return and joined jobs; PLAYER_HOST_OWNERSHIP.md. |

Detailed [background policy](../../../doc/BACKGROUND_TRANSFER.md),
[scalar settings](../../../doc/PLAYER_CONFIGURATION.md),
[socket transport](../../../doc/SOCKET_TRANSPORT.md),
[SDK ownership](../../../doc/PLAYER_HOST_OWNERSHIP.md).

## Cross-build and limits

Use the target SDL2 SDK and toolchain from [native/cross guide](../../../doc/DESKTOP_FRONTEND.md)
and [socket guide](../../../doc/SOCKET_TRANSPORT.md); build the same
`flashvm_example_unload_loading` target. Windows uses `.exe`. Linux ARM64/RISC-V64
and Windows x86_64 cross-link checks do not establish target runtime acceptance.
Libcurl builds disable SOCKET_HTTP and enable FVM_PLAYER_HTTP with a thread-safe
static target SDK. HTTPS additionally requires explicit target TLS libraries/trust;
the supplied server intentionally uses HTTP loopback.

Synthetic onUnload/MovieClipLoader events remain unsupported; root/_level0
unloading is available since v0.696 (see the lifecycle contract). Independent audio-device lifetime and uninterruptible DNS remain
host/provider concerns. Close/error joins native jobs; no worker is forcibly killed.
Dummy SDL verifies protocol/state behavior, not a physical window or remote OS.

## Linked startup bytes since v0.695

The same executable can skip fetching its startup SWF:

```sh
./build-unload/frontend/flashvm_example_unload_loading --embedded http://127.0.0.1:8000/start.swf
```

The generator also emits `movie.inc`: immutable counted SWF bytes linked
into the C program. `source.kind` selects [FVM_DESKTOP_SOURCE_MEMORY](../../../frontend/common/source.h#L6), `source.bytes`
borrows that array, and `source.size` uses sizeof rather than strlen. The supplied
URL is provenance, not a fetched startup resource. Relative slow/peer/fresh URLs
still resolve under its network directory, including after content unloading.
The origin is explicit; it does not silently become the process working directory.
No temporary SWF file is created. The array lives throughout synchronous playback.
The same automated C-host fixture checks URL and linked-memory startup and asserts
that memory startup performs no `/start.swf` HTTP request.

## Root and audio variant since v0.697

The same generator emits `root_start.swf`, `root_movie.inc`
and the matching explanatory [root AS](root_start.as). A retained onEnterFrame handler
clears `_level0`, verifies its own property and empty timeline, then receives a fresh
relative form response. The root variant drops both child and root pending loads;
no peer survives because every clip belongs to that root subtree. A looping PCM
control is included. The C tutorial explicitly mutes it and still checks lifecycle.

```sh
./build-unload/frontend/flashvm_example_unload_loading --root http://127.0.0.1:8000/root_start.swf
./build-unload/frontend/flashvm_example_unload_loading --root --embedded http://127.0.0.1:8000/root_start.swf
./build-unload/frontend/flashvm_player --async-loads --loads 8 --frames 160 --fps 1000 --stats http://127.0.0.1:8000/root_start.swf
```

The last command requires FVM_ENABLE_SDL_AUDIO=ON and a working native SDL audio
backend; configure that option before building. Expected final stats include
sound_events=1 and audio_device=0. Root unloading closes the old native device,
not the window or context. To test ownership without hardware, set SDL_AUDIODRIVER=dummy;
that demonstrates worker/device cleanup, not audible output. Without audio support
use --mute. The four-case C-host fixture checks child/root × URL/embedded startup.
`--root` chooses the linked root payload; URL mode still fetches the URL supplied.

Since v0.699 the child slow-form and root fresh-form scripts pass direct MovieClip
objects to global loadVariables. These destinations retain exact identity without
calling target.toString; URL and receiver forms share the same bounded owner queue.

The generator also emits `numbered_start.swf` and
`numbered_next.swf`, explained by [numbered.as](numbered.as).
Run the same C host with `http://127.0.0.1:8000/numbered_start.swf` (URL mode).
It cancels earlier child/root requests through unloadMovieNum(0), loads the new
root with loadMovieNum(..., "0", "GET"), and waits for relative fresh.txt data.
Expected requests: numbered_start.swf, numbered_next.swf, fresh.txt; neither
never.txt nor never.swf is fetched. Other levels and POST remain unsupported.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_desktop_background_loader_init` | function | [frontend/common/background.h:22](../../../frontend/common/background.h#L22) |
| `fvm_desktop_background_supported` | function | [frontend/common/background.h:58](../../../frontend/common/background.h#L58) |
| `fvm_desktop_http_transfer_fetch` | function | [frontend/common/http.h:52](../../../frontend/common/http.h#L52) |
| `fvm_desktop_options_init` | function | [frontend/common/options.h:53](../../../frontend/common/options.h#L53) |
| `fvm_desktop_run_source_async` | function | [frontend/common/background.h:46](../../../frontend/common/background.h#L46) |
| `fvm_desktop_shutdown` | function | [frontend/common/player.h:65](../../../frontend/common/player.h#L65) |
| `fvm_desktop_socket_transfer_fetch` | function | [frontend/common/socket_http.h:86](../../../frontend/common/socket_http.h#L86) |
| `FVM_DESKTOP_SOURCE_MEMORY` | macro / define | [frontend/common/source.h:6](../../../frontend/common/source.h#L6) |
<!-- source-links:end -->
