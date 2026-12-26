# Child PNG, GIF and JPEG loading

**Build:** executable files are generated from source; see [source-only builds](../../../../docs/SOURCE-ONLY.md).


[Русский](README.ru.md) · [Catalog](../../README.md#example-player-image_loading) ·
[Image contract](../../../doc/IMAGE_LOADING.md).

The annotated [C89 host](main.c) runs executable `PNG`,
`GIF` or `JPEG` startup movies. They keep one clip
identity through image arrival, unload and `SWF reload`. Assertions
check dimensions through ActionGetProperty, removed old child, retained own data,
identity and actual replacement frame execution. A wrong/missing result fails a
bounded wait. The host uses one joined native-byte queue and owner-thread decode.

[make_movies.py](make_movies.py) emits deterministic bytecode, `PNG`,
`GIF`, `JPEG` and annotated `linked startup`.
It needs only Python stdlib; the JPEG is an explicit fixed 8×8 color fixture,
not a runtime Pillow dependency. [PNG AS](png-start.as) and [replacement AS](after.as)
explain the timeline; they are sketches, not compiler/backend acceptance evidence.

From repository root, with C89/C++98, CMake and target SDL2 SDK:

```sh
cmake -S flashVM -B build-image-player -DFVM_BUILD_DESKTOP_FRONTEND=ON \
  -DFVM_BUILD_EXAMPLES=ON -DFVM_BUILD_TESTS=ON -DFVM_PLAYER_SOCKET_HTTP=ON \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-images.defs"
cmake --build build-image-player --target flashvm_player flashvm_example_image_loading
python3 flashVM/examples/player/image_loading/make_movies.py
python3 -m http.server 8000 --bind 127.0.0.1 --directory flashVM/examples/player/image_loading
```

In another terminal:

```sh
./build-image-player/frontend/flashvm_example_image_loading http://127.0.0.1:8000/png-start.swf
./build-image-player/frontend/flashvm_example_image_loading http://127.0.0.1:8000/gif-start.swf
./build-image-player/frontend/flashvm_example_image_loading http://127.0.0.1:8000/jpeg-start.swf
./build-image-player/frontend/flashvm_example_image_loading --embedded http://127.0.0.1:8000/png-start.swf
ctest --test-dir build-image-player -R 'image_loading' --output-on-failure
```

Expected exit 0 and three HTTP requests: startup, selected image, after.swf.
Embedded mode skips startup I/O and uses its explicit URL as the relative base.
No temporary startup file is created. Images briefly appear on a small plain stage;
this is a fast loopback lifecycle example, not an animation or Internet timeout
promise. For a slower visual run use the player with --async-loads --loads 8
--frames 500 --fps 30 --mute and the same startup URL. Native/cross setup is in
[DESKTOP_FRONTEND.md](../../../doc/DESKTOP_FRONTEND.md), network SDK/TLS/trust in
[SOCKET_TRANSPORT.md](../../../doc/SOCKET_TRANSPORT.md). Other CPUs/OS use the same
target with target SDL/codec libraries; foreign linking does not prove execution.
Libcurl uses FVM_PLAYER_HTTP instead of SOCKET_HTTP and requires thread-safe globals.

All stack descriptors, URL and provider userdata live until synchronous return.
The worker only owns bytes; GC pins and image publication stay on the owner.
Joined cancellation precedes unpin/free. Input payloads are immutable and job-owned
until import; decoded bitmap pixels belong to the clip graph afterwards.

| C API | Purpose, ownership and blocking; guide |
| --- | --- |
| [fvm_desktop_background_supported](../../../frontend/common/background.h#L58) | Query worker support without I/O; BACKGROUND_TRANSFER.md. |
| [fvm_desktop_options_init](../../../frontend/common/options.h#L53) | Fill caller scalar descriptor; PLAYER_CONFIGURATION.md. |
| [fvm_desktop_background_loader_init](../../../frontend/common/background.h#L22) | Fill caller provider descriptor without job creation; BACKGROUND_TRANSFER.md. |
| [fvm_desktop_socket_transfer_fetch](../../../frontend/common/socket_http.h#L86) | Native worker adapter with borrowed policy and cooperative stop; SOCKET_TRANSPORT.md. |
| [fvm_desktop_http_transfer_fetch](../../../frontend/common/http.h#L52) | Alternate curl worker adapter with global-safety check; BACKGROUND_TRANSFER.md. |
| [fvm_desktop_run_source_async](../../../frontend/common/background.h#L46) | Borrow descriptors through synchronous owner playback; BACKGROUND_TRANSFER.md. |
| [fvm_desktop_shutdown](../../../frontend/common/player.h#L65) | End SDK after joined jobs/window cleanup; PLAYER_HOST_OWNERSHIP.md. |

Limits: static full-canvas GIF89a only; GIF87a/animation and root image startup
remain unsupported. Source SWF profiles and byte/dimension bounds apply. No synthetic
MovieClipLoader/unload events, progressive streaming decode or physical display/OS
acceptance is implied. The C tutorial is muted; root streaming/audio limits remain.

## Named geometry and location (v0.706)

The delivered SWFs now read `_width`/`_height`, double the image width and triple
its height through SetMember, and compare the result with numeric indices 8/9.
They retain `_url`, attempt a readonly assignment, then unload and reload the SWF
using the unchanged private source base. The linked startup payload is regenerated
from the same generator. `png-start.as` is the commented timeline sketch.

| Script property | Meaning and ownership |
| --- | --- |
| `_width` | Current parent-space painted width; assignment converts once and changes native scales. |
| `_height` | Current parent-space painted height; uses the same geometry as numeric index 9. |
| `_url` | Readonly retained source origin; assignment does not change relative-load resolution. |

[Full named-property contract](../../../doc/MOVIECLIP_NAMED_PROPERTIES.md) /
[RU](../../../doc/MOVIECLIP_NAMED_PROPERTIES.ru.md). No full loader-event lifecycle
or original-player acceptance is implied.

Relative requests in the root frame use the root caller origin. The image
`_url` separately describes the image origin, including a final redirect URL.

## Completed content queries (v0.709)

The actual SWFs now require exact getBytesLoaded/getBytesTotal input counts for
each image, getSWFVersion=-1, unchanged counts immediately after a deferred unload
request in the same frame, and exact canonical counts/version after the SWF reload.
The root SWF's version is also checked. URL and linked-memory startup execute the
same regenerated payload.

| Script method | Result used by this example |
| --- | --- |
| `getBytesLoaded()` | Complete encoded image length, then canonical uncompressed SWF length. |
| `getBytesTotal()` | Same committed length; no worker progress or partial decoding. |
| `getSWFVersion()` | -1 for the image, 8 for the loaded SWF; language profile remains separate. |

[Full counter/version contract](../../../doc/MOVIECLIP_CONTENT_INFO.md) /
[RU](../../../doc/MOVIECLIP_CONTENT_INFO.ru.md). Unknown internal-symbol counts and
progressive loader/event acceptance remain open.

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
<!-- source-links:end -->
