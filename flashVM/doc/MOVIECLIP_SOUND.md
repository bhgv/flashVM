# Authored MovieClip sound delivery

## Supported path

MovieClip imports DefineSound (14) from the movie dictionary and StartSound (15)
on the movie's root and authored sprite timelines. This includes movies loaded
into a child clip. Register
[`fvm_movieclip_set_sound_callback`](../include/flashvm/movieclip.h#L26) before advancing a sound frame. Its
[`FVM_MovieClipSoundCallback`](../include/flashvm/movieclip.h#L21) receives `(context, clip, event_index, userdata)` at
actual frame entry. The clip is the entering instance. The zero-based index addresses the entering movie's
[`fvm_swf_sound_event_at`](../include/flashvm/swf_sound.h#L73) and [`fvm_swf_sound_mixer_submit`](../include/flashvm/swf_sound_mixer.h#L95). The host chooses its
mixer, output geometry and device queue. No hidden audio device/thread is created.
This extends [incremental mixing](SWF_SOUND_MIXER.md), not automatic device-clock
synchronization. [Runnable C89 example](../examples/multimedia/swf_event_mixer/README.md).

## Loading and source identity

For movies containing these tags, first call [`fvm_load_memory`](../include/flashvm/flashvm.h#L90) with the same SWF,
then [`fvm_movieclip_load_swf`](../include/flashvm/movieclip.h#L130). FWS and equivalent CWS share canonical FWS bytes.
A mismatch or absent context source returns INVALID_ARGUMENT with null clip output.
The sound metadata parser validates definitions and all selected events,
including resource resolution and SOUNDINFO syntax; importing does not decode or
play audio. Unsupported sound codecs can therefore be imported but a host mixer
can reject their later execution. Dictionary IDs are shared with visual symbols;
a sound cannot be placed on the display list or redefine another character.
DefineSound remains in its movie's root dictionary. `loadMovie` and
`MovieClipLoader.loadClip` bind the new timeline to its own canonical bytes.
During a sound callback, event and sound metadata queries use those bytes. The
callback may create a native voice that owns its data. A borrowed SoundData
pointer expires when the callback returns. Event sounds through ImportAssets
remain open.
Movies without sound retain the old independent importer behavior.

[GC:] The imported frame graph retains ordered scalar ordinals and a complete
canonical source snapshot encoded as ASCII hex, like transport-safe action data.
Sprite frame tables refer to the shared source through the clip library.
The graph holds only managed data. Before frame event delivery, the owner compares
the bound root's actual bytes with the loaded SWF or reconstructs a separately
loaded movie's own canonical bytes. This work scales with the source length.
Hex uses twice the source byte length plus managed/container overhead; import also
has transient decoded/source-string storage. Existing decode/graph limits apply;
this is not a new aggregate memory-budget guarantee. A future prepared source
index may reduce this cost without weakening source checks.

## Continuous PCM in child timelines

The desktop mixer plays `SoundStreamHead` or `SoundStreamHead2` with
`SoundStreamBlock` in authored sprites and SWFs loaded into child clips.
Uncompressed PCM can use 8-bit or 16-bit samples, one or two channels and
the four nominal SWF sample rates. The importer prepares ADPCM whole blocks
and partial blocks whose sample count can be determined from the packet.
For MP3, it uses the root stream decoder across all blocks of each segment,
keeps the MPEG reservoir and applies the signed header latency once.
The resulting child PCM uses portable little-endian samples. The import
budget covers decoded SWF bytes and expanded child audio.
The owning MovieClip supplies frame permission. Adjacent blocks in one stream
segment retain the native resampler's fractional phase and are mixed with event
voices and an already composed root stream. A root with an authored PCM sprite
selects composition at startup.

Each entered frame authorizes only its own block. The desktop applies the clip's
playing state after frame actions. `stop()` holds the stream cursor until
`play()` resumes. A seek or loop begins a new conversion interval. An unloaded
clip loses its future contributions as soon as the owner observes its removal
or replacement. PCM already mixed or accepted by the audio device follows the
queue's existing latency. The clip's `Sound(target)` volume and stereo routing
combine with those of each enclosing clip. The mixer updates the affected
stream and event voices together before producing more output.

Missing blocks end the contiguous PCM interval. Explicit empty MP3 blocks
keep the resampling phase until the next block. Child MP3 uses the same signed
`SeekSamples` position as the root after a discontinuity. A backward seek can
start in an earlier prepared block. A forward seek skips samples only as the
child timeline authorizes their blocks. The selected empty frame can also
carry a seek. Out-of-range positions fall back to the selected block. Negative
header latency adds silence before the first decoded sound. [MP3 timing](MP3_AUDIO.md)

When the desktop player can load another movie, for example with `--loads 2`,
it prepares composition before starting a root stream. Audio from a child that
arrives later can then join the same device queue. A silent parent opens the
device at the first child block. The standalone root-only output of an embedding
can still be selected at startup.

Public root stream metadata and event-ordinal callbacks retain their existing
source scopes. Desktop PCM fixtures check placement, loading, volume, root mixing,
pause, seek and unload in interpreter and JIT modes. The compressed fixtures check
inferred and whole ADPCM exactly and use FFmpeg as an independent MP3 sample oracle.

Reloading unrelated context bytes leaves old directly bound visual graphs alive but their sound delivery
returns INVALID_ARGUMENT. Loading the original canonical file again permits a
new explicit frame entry to execute. The callback cannot reload the source during
delivery. Hosts must pin/root the clip until their operations finish.

## Callback registration contract

`fvm_movieclip_set_sound_callback(context, callback, userdata)` borrows callback
and userdata until replacement or context destruction; it allocates nothing and
never owns/frees userdata. Null callback unregisters and ignores userdata.
A valid owning-thread context returns OK. Null, terminal GC/destroy state or
registration during a sound callback returns INVALID_ARGUMENT without replacing
the previous registration. This is a per-context setting, independent of every
clip graph and audio channel.

The callback runs synchronously on the VM thread, under the existing native-call
GC barrier. It can query metadata and submit to a host-owned mixer. It must not
mutate the clip/frame graph, execute script or destroy runtime/host resources in
use. Context destruction is already refused during the native barrier. Recursive
[`fvm_movieclip_advance`](../include/flashvm/movieclip.h#L167), callback replacement and [`fvm_load_memory`](../include/flashvm/flashvm.h#L90) are rejected
with INVALID_ARGUMENT during sound delivery. Host userdata must outlive the call.
A C++ bad_alloc becomes OUT_OF_MEMORY; other escaped exceptions become ERROR;
returned VM statuses are propagated unchanged. Busy state resets on every exit.

## Execution order and errors

Actual frame entry applies the visual scene, marks the entry consumed, delivers
its StartSounds in source order, then executes that frame's DoAction blocks.
Normal child advance/onEnterFrame behavior follows the existing MovieClip path.
Visual reconstruction for goto/loop never executes sounds of skipped frames.
A stopped already-entered frame does not repeat its sounds on later host ticks.
An explicit seek back to the same frame creates another entry; a natural loop
also executes its destination frame's sounds again. Sound flags remain the mixer's
responsibility; the callback is a notification, not an implicit voice owner.
Interpreter and JIT frame actions share this host dispatch path.

A sound entry without a registered callback returns UNSUPPORTED; sound is not
silently discarded. Any source mismatch, callback error or OOM aborts that advance
before its DoAction blocks. Visual changes and successful earlier host callbacks
are not rolled back. The entry is already consumed: automatic retry could duplicate
voices or external I/O. Abort playback or explicitly seek/retry with host recovery;
registration alone does not replay a failed entry. This API provides no hardware
queue rollback, frame skipping, resampling or hard real-time deadline guarantee.
AVM1 StopSounds still affects registered context audio channels; clearing an
independent software mixer/device queue requires an appropriate host stop bridge.

## Graph transport and checks

Frame/source data serialize as ordinary managed graph edges. A receiver installs
its own callback and mixer and loads the matching SWF for a directly bound root.
The original source context can then be destroyed. Regression tests
cover this path through GC, root pinning and an explicit retry after missing callback.
Other tests cover Stop, goto, same-frame re-entry, natural loops, ordered controls,
source replacement, exception/reentry guards, import OOM, duplicate IDs, invalid
flags, attempted sound placement, malformed sprite sound controls, equivalent FWS/CWS,
and actual interpreter/native JIT entries. The C89 tutorial tests both manual and
timeline-driven controls against exact native PCM bytes. These software checks do
not constitute audible device or Windows/macOS/Android acceptance.
[Sound.attachSound and clip controls](AVM1_SOUND.md) use the same source
dictionary. The desktop PCM test places a sound-bearing sprite and checks
its transformed audio independently from a root event. It also checks playback
from an independently loaded movie when the parent is silent and when both
movies play different sounds with the same dictionary ID. The loaded clip keeps
its volume setting, and its authored stop leaves the parent sound playing.
For separately loaded sounds, SyncNoMultiple checks active voices in the mixer.

[Ordinal snapshots](SOUND_SNAPSHOT.md) — v0.637.

Canonical validation of every sound-bound entry, including empty frames: [v0.640](SOUND_SNAPSHOT.md#canonical-frame-binding-v0640).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_load_memory` | function | [include/flashvm/flashvm.h:90](../include/flashvm/flashvm.h#L90) |
| `fvm_movieclip_advance` | function | [include/flashvm/movieclip.h:167](../include/flashvm/movieclip.h#L167) |
| `fvm_movieclip_load_swf` | function | [include/flashvm/movieclip.h:130](../include/flashvm/movieclip.h#L130) |
| `fvm_movieclip_set_sound_callback` | function | [include/flashvm/movieclip.h:26](../include/flashvm/movieclip.h#L26) |
| `FVM_MovieClipSoundCallback` | callback typedef | [include/flashvm/movieclip.h:21](../include/flashvm/movieclip.h#L21) |
| `fvm_swf_sound_event_at` | function | [include/flashvm/swf_sound.h:73](../include/flashvm/swf_sound.h#L73) |
| `fvm_swf_sound_mixer_submit` | function | [include/flashvm/swf_sound_mixer.h:95](../include/flashvm/swf_sound_mixer.h#L95) |
<!-- source-links:end -->
