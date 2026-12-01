# FlashVM and SWF 1–8

[Русский](SWF8_ROADMAP.ru.md) · [Development roadmap](ROADMAP.md) · [Compatibility history](COMPATIBILITY_STATUS.md)

The player loads FWS and CWS files and executes AVM1. This checkpoint tracks
working paths and gaps in the SWF 1–8 target, the ActionScript extensions and
communication with DisVM. The file version and the features used by a movie
both matter when deciding whether it will run.

| Area | Available | Open work |
| --- | --- | --- |
| Container and execution | FWS 1–8, CWS 6–8, AVM1 interpreter and native JIT in supported builds, lexical functions, exceptions and version-dependent coercion. [Loading](SWF_LOADING.md) · [JIT targets](JIT_TARGETS.md) | Compare a broader corpus of real files and version-dependent behavior against a reference player. [Reference runner](SWF_REFERENCE_RUNNER.md) |
| Timeline and display | Root and sprite frames, linkage, placements and moves including ordinary SWF 8 PlaceObject3, ClipActions, bitmap resources and Shape4 fills and strokes in supported styles. [Scene controls](SWF_SCENE_CONTROLS.md) · [ClipActions](CLIP_ACTIONS.md) | ClipDepth masks, DefineMorphShape, authored buttons, nonempty placement filters and non-normal blend modes. BitmapData has separate filter operations. |
| Text and standard objects | Script-created TextField and TextFormat, host font shaping, Array, Date and BitmapData. [Text APIs](STANDARD_TEXT.md) | Embedded authoring font and text tags, further rich-text behavior, XML/XMLSocket and Local SharedObject. |
| Sound and video | Root sound resources and streaming PCM, ADPCM and MP3. [Sound mixer](SWF_SOUND_MIXER.md) · [MP3 streams](SWF_STREAM_MP3.md) | Embedded video tags, further codec support and full child-timeline audio synchronization. |
| Native extensions | AS1 and AS2 OS-thread tasks, cancellation and captured binding notifications, channels, SRecord views and variable references. [Tasks](ASINC_TASK.md) · [References](AS_VARIABLE_REFS.md) · [S-records](UNIBUS_SRECORD.md) | Live `ref` capture across worker heaps, graph identity across nested roots in separate captures and direct access to a live MovieClip from a worker. |
| StyxRPC | Standalone C SDK and native DisVM share the named-channel S-record format, scoped references and file operations. [C SDK](../../lib/styxrpc/README.md) · [Module references](../../lib/styxrpc/reference/module_refs.md) | Named-channel rendezvous still queries for reply readiness. Moving that wait to deferred Styx I/O needs the paired provider, the hosted C provider and the Limbo client to agree. |

Use the MovieClip timeline API or the desktop player to advance a loaded scene.
The context-level [`fvm_advance`](../include/flashvm/flashvm.h#L94) entry point
still reports [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48). [MovieClip timeline](SWF_MOVIECLIP_TIMELINE.md)

The current acceptance uses Linux x86-64. Platform, reference-player and real
media-device coverage depend on the target and are tracked in the respective
feature references.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_advance` | function | [include/flashvm/flashvm.h:94](../include/flashvm/flashvm.h#L94) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
