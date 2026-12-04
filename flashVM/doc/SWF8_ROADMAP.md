# FlashVM and SWF 1–8

[Русский](SWF8_ROADMAP.ru.md) · [Development roadmap](ROADMAP.md) · [Compatibility history](COMPATIBILITY_STATUS.md)

The player loads FWS and CWS files and executes AVM1. This checkpoint tracks
working paths and gaps in the SWF 1–8 target, the ActionScript extensions and
communication with DisVM. The file version and the features used by a movie
both matter when deciding whether it will run.

| Area | Available | Open work |
| --- | --- | --- |
| Container and execution | FWS 1–8, CWS 5–8, Protect, ScriptLimits and the UseNetwork flag, AVM1 interpreter and native JIT in supported builds, lexical functions, exceptions and version-dependent coercion. [Loading](SWF_LOADING.md) · [JIT targets](JIT_TARGETS.md) | Compare a broader corpus of real files and version-dependent behavior against a reference player. [Reference runner](SWF_REFERENCE_RUNNER.md) |
| Timeline and display | Root and sprite frames, shared visual libraries, placements, SWF 8 authored effects, ActionScript filters on MovieClip, Button and TextField, retained raster caching for eligible layers, displacement maps with bounded sampling beyond the viewport and shade effects in BitmapData, blendMode on MovieClip and Button, ClipDepth, ClipActions, bitmaps, Shape4 and morphs with clipped miter joins, independent end caps, the four stroke scaling modes and pixel hinting, projected SWF 8 clip bounds, Button class with authored colors and sounds, SetTabIndex, vector setMask and cached alpha masks in SWF 8, shape hit testing and scale9Grid. [Filters](AVM1_DISPLAY_FILTERS.md) · [Shared libraries](SWF_IMPORT_ASSETS.md) · [Buttons and Scale9](SWF_BUTTON_GRID.md) | Remaining mask cases, filter regions that exceed the raster budget, full bitmap filter parity, remaining mask and deferred cache combinations, complex curved-stroke envelopes and full Button accessibility behavior. |
| Text and standard objects | DefineText/2 with local font outlines and imported DefineFont2/3 outlines and dynamic TextField with source-local or shared embedded DefineFont2/3 and pair kerning, device TextField input with password masking and restrict, AVM1 bindings, HTML and TextFormat color and underline ranges, HTML families, variants and relative or absolute sizes in bidirectional paragraphs with wrapping, indents, tab stops and justification, versioned condenseWhite, TextFormat, Array, Date, BitmapData, XML/XMLNode trees and local SharedObject with registered AMF0 classes in SOL. [Authored text](SWF_AUTHORED_TEXT.md) · [Text APIs](STANDARD_TEXT.md) · [SharedObject](AVM1_SHARED_OBJECT.md) | Advanced antialiasing, remote SharedObject and quota UI. Adobe SOL alias numbering is available with explicit save-format provenance. |
| Data and loading | XML and LoadVars GET and POST with request headers, desktop redirects and SWF 8 HTTP status, MovieClipLoader for existing clips and numbered levels, legacy secondary level SWF and variable loads with GET and POST, background XMLSocket TCP with automatic and explicit socket policies and LocalConnection between contexts and Linux desktop processes of the same effective user. The desktop transport checks HTTP master cross-domain policies, and NetConnection sends HTTP AMF0 calls. [Data loads](AVM1_XML_DATA.md) · [MovieClipLoader](AVM1_MOVIE_LOADER.md) · [Connections](AVM1_CONNECTIONS.md) · [AMF0](AVM1_NET_REMOTING.md) | Browser navigation from send(), privileged application socket ports and the full local sandbox, LocalConnection on other OSes, Adobe player interoperability, browser target navigation, and additional host integrations. |
| Sound and video | PCM, ADPCM and MP3 in root sound resources and streams, with authored button event sounds and linked assets controlled by AS Sound with per-instance transforms and completion callbacks. The desktop mixer supports authored StartSound from sprites and separately loaded SWF files, linked Sound from those files, continuous child PCM, ADPCM and MP3 with aligned MP3 seeking, signed initial MP3 latency in streams and DefineSound, and inherited MovieClip routing for child streams and event voices. Embedded ScreenVideo v1, with Sorenson Spark and VP6 in MEDIA builds, and AS Video instances with clear, smoothing and deblocking properties. Progressive Sound.loadSound() for external MP3. NetStream plays file or progressive HTTP FLV with ScreenVideo v1, PCM, ADPCM and MP3, AMF0 metadata and common A/V buffering lead with continuous desktop PCM. Playback events were checked against Flash Player 7.0.19 and 8.0.22, and A/V markers against 8.0.22. MEDIA adds Sorenson Spark, VP6, VP6 with alpha, ScreenVideo v2, AAC and mono Nellymoser when the SDK provides those codecs. [NetStream](AVM1_NET_STREAM.md) · [Sound](AVM1_SOUND.md) · [Video](AVM1_VIDEO.md) · [Camera](AVM1_CAMERA.md) with explicit Linux V4L2 capture, device discovery, mode negotiation and measured Camera cadence. Optional persistent RTMP(S) receive and camera or data publishing with AMF0 calls and subscriptions. IPv6 and TLS use an exact host-approved application. [RTMP receive](AVM1_NET_STREAM.md#receive-from-a-local-rtmp-application) | Timing on physical audio devices, camera motion events and microphone capture for RTMP publishing. |
| Container APIs | Host-bound ExternalInterface, FileReference and FileReferenceList, with opt-in Linux GTK 3 selection and user-approved same-origin HTTP(S) transfers. [Host services](AVM1_HOST_SERVICES.md) | Desktop browser bindings, chooser and transfer providers for other platforms, and broader reference validation of the transfer lifecycle. |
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
