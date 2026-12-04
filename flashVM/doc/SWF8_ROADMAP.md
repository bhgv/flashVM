# FlashVM and SWF 1–8

[Русский](SWF8_ROADMAP.ru.md) · [Development roadmap](ROADMAP.md) · [Compatibility history](COMPATIBILITY_STATUS.md)

The player loads FWS and CWS files and executes AVM1. This checkpoint tracks
working paths and gaps in the SWF 1–8 target, the ActionScript extensions and
communication with DisVM. The file version and the features used by a movie
both matter when deciding whether it will run.

| Area | Available | Open work |
| --- | --- | --- |
| Container and execution | FWS 1–8, CWS 6–8, Protect, ScriptLimits and the UseNetwork flag, AVM1 interpreter and native JIT in supported builds, lexical functions, exceptions and version-dependent coercion. [Loading](SWF_LOADING.md) · [JIT targets](JIT_TARGETS.md) | Compare a broader corpus of real files and version-dependent behavior against a reference player. [Reference runner](SWF_REFERENCE_RUNNER.md) |
| Timeline and display | Root and sprite frames, shared visual libraries, placements, SWF 8 authored effects, ActionScript filters on MovieClip, Button and TextField, displacement maps with bounded sampling beyond the viewport and shade effects in BitmapData, blendMode on MovieClip and Button, ClipDepth, ClipActions, bitmaps, Shape4 and morphs, Button class with authored colors and sounds, SetTabIndex, vector setMask, shape hit testing and scale9Grid. [Filters](AVM1_DISPLAY_FILTERS.md) · [Shared libraries](SWF_IMPORT_ASSETS.md) · [Buttons and Scale9](SWF_BUTTON_GRID.md) | Remaining mask cases, filter regions that exceed the raster budget, full bitmap filter parity, persistent raster caching, stroke options and full Button accessibility behavior. |
| Text and standard objects | DefineText/2 with DefineFont/2/3 outlines and authored dynamic TextField with embedded DefineFont2/3, device TextField input with password masking and restrict, AVM1 bindings, HTML color ranges, TextFormat, Array, Date, BitmapData, XML/XMLNode trees and local SharedObject with AMF0 SOL storage. [Authored text](SWF_AUTHORED_TEXT.md) · [Text APIs](STANDARD_TEXT.md) · [SharedObject](AVM1_SHARED_OBJECT.md) | Richer HTML, advanced antialiasing, remote SharedObject, quota UI and typed SOL objects. |
| Data and loading | XML and LoadVars GET and POST with request headers, desktop redirects and SWF 8 HTTP status, MovieClipLoader for existing clips, background XMLSocket TCP and LocalConnection between contexts and Linux desktop processes of the same effective user. [Data loads](AVM1_XML_DATA.md) · [MovieClipLoader](AVM1_MOVIE_LOADER.md) · [Connections](AVM1_CONNECTIONS.md) | Browser navigation from send(), Flash socket policy discovery and local sandbox, LocalConnection on other OSes, Adobe player interoperability and remaining MovieClipLoader targets and host integrations. |
| Sound and video | PCM, ADPCM and MP3 in root sound resources and streams, with authored button event sounds and root linked assets controlled by AS Sound. Embedded ScreenVideo v1, with Sorenson Spark and VP6 in MEDIA builds, and AS Video instances with clear, smoothing and deblocking properties. [Sound](AVM1_SOUND.md) · [Video](AVM1_VIDEO.md) | External Sound and Video, onSoundComplete, sound transforms, NetConnection and NetStream, further codec/flag conformance and full child-timeline audio synchronization. |
| Native extensions | AS1 and AS2 OS-thread tasks, cancellation and captured binding notifications, channels, SRecord views and variable references. [Tasks](ASINC_TASK.md) · [References](AS_VARIABLE_REFS.md) · [S-records](UNIBUS_SRECORD.md) | Live `ref` capture across worker heaps, graph identity across nested roots in separate captures and direct access to a live MovieClip from a worker. |
| StyxRPC | The C SDK and DisVM share the S-record format, scoped references and file operations. A blocked named operation holds one reply read until it can finish or is cancelled. [C SDK](../../lib/styxrpc/README.md) · [Named channels](../../lib/styxrpc/reference/named_channel.md) | The C SDK's optional callback cancellation still samples its caller-supplied predicate. |

The context clock advances its loaded root with [`fvm_advance`](../include/flashvm/flashvm.h#L97). Embedders and
the desktop player use the same timeline importer. [Context clock](FVM_ADVANCE.md) · [Root](SWF_ROOT.md)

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
| `fvm_advance` | function | [include/flashvm/flashvm.h:97](../include/flashvm/flashvm.h#L97) |
<!-- source-links:end -->
