# fvm_swf_root_ex

[Русская версия](SWF_ROOT_EX.ru.md) · [Declaration](../include/flashvm/swf.h) · [Implementation](../src/swf/context_playback.cpp)

```c
#include <flashvm/swf.h>
#include <flashvm/movieclip.h>

FVM_Result fvm_swf_root_ex(FVM_Context *context, unsigned long flags, FVM_Object **out);
```

Obtain the canonical root after loading the SWF with [`fvm_load_memory`](../include/flashvm/flashvm.h#L90).
`context` owns the movie. `out` receives the borrowed MovieClip on success and
is cleared on failure when supplied. The context retains its root until a
successful movie replacement or context destruction. Pin the root first if a
host needs it beyond replacement.

Pass zero for ordinary playback or [`FVM_SWF_IMPORT_MUTE_ROOT_STREAMS`](../include/flashvm/movieclip.h#L214) when the
host handles or mutes the root's timeline audio stream. The latter validates
the stream in the loaded movie and omits its timeline stream controls.
Supported child timeline PCM remains active; muting is restricted to the root.
Event sounds and the original source bytes remain available to the host.
Alternatively pass [`FVM_SWF_IMPORT_RETAIN_ROOT_STREAMS`](../include/flashvm/movieclip.h#L216) (4) to decode and
retain supported root stream blocks in the canonical MovieClip's frame table,
using the existing child-stream importer, including its import-budget checks.
Use a streaming Sound owner provider before advancing. The paired player
chooses this mode only with the explicit `--audioqueue` endpoint; see
[paired timeline audio](STYX_RPC_PLAYER_AUDIO.md). This option is only for
[`fvm_swf_root_ex`](../include/flashvm/swf.h#L153), not arbitrary [`fvm_movieclip_load_swf_ex`](../include/flashvm/movieclip.h#L226) input. It cannot
be combined with MUTE_ROOT_STREAMS; unsupported or malformed root streams
return importer errors. PCM retention is not device acquisition.
Flags affect first construction. With an existing root, valid flags return
that same root with its original import policy.

Call on the owner thread outside GC and teardown. Construction leaves the
playhead at its initial position and executes no script. It can synchronously
call the context's library reader to resolve a linked asset. Install services
before the first frame; advancing the canonical root makes the same logical
AS3 Stage available to the player and to embedded hosts.

[`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) reports a missing context or output, an invalid lifecycle
phase or an unknown flag bit. A context without a loaded SWF returns
[`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48). Other failures propagate from the importer.

The desktop player calls this function after preflight, before pinning the
root. [Player setup](../frontend/common/player_impl/playback_setup.inc) · [Default entry](SWF_ROOT.md) · [Audio preflight](PLAYER_PREFLIGHT.md)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:382](../src/core/runtime.hpp#L382) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `fvm_load_memory` | function | [include/flashvm/flashvm.h:90](../include/flashvm/flashvm.h#L90) |
| `fvm_movieclip_load_swf_ex` | function | [include/flashvm/movieclip.h:226](../include/flashvm/movieclip.h#L226) |
| `FVM_Object` | struct | [src/core/runtime.hpp:235](../src/core/runtime.hpp#L235) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_SWF_IMPORT_MUTE_ROOT_STREAMS` | macro / define | [include/flashvm/movieclip.h:214](../include/flashvm/movieclip.h#L214) |
| `FVM_SWF_IMPORT_RETAIN_ROOT_STREAMS` | macro / define | [include/flashvm/movieclip.h:216](../include/flashvm/movieclip.h#L216) |
| `fvm_swf_root_ex` | function | [include/flashvm/swf.h:153](../include/flashvm/swf.h#L153) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
