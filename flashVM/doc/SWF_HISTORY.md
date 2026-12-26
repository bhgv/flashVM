# FlashVM technical reference: SWF 1–43 / Flash Player 1–32

Continuation / plan: [AIR and SWF 44–51: R49–R55, C ABI, DisVM and ANE/FRE](AIR_COMPATIBILITY_ROADMAP.md).

[Русский](SWF_HISTORY.ru.md) · [FlashVM documentation](../README.md) · [API index](API_INDEX.md) · [SWF 1–8](SWF8_ROADMAP.md) · [AVM2 / SWF 9](AVM2_ROADMAP.md) · [SWF 10–43 roadmap](SWF13_3D_ROADMAP.md) · [Progress](SWF13_3D_PROGRESS.md)

The historical survey describes compatibility requirements; consult the current roadmap and progress for the implementation status of AVM2 and other features.

**v1.0 · 2026-12-26 · engineering reference, not a conformance claim**

Scope: standalone and browser Flash Player history; AIR only for comparison. The proposed architecture is not a repository audit. The public SWF v19 specification, AVM2 overview, API reference and selected Adobe release announcements are the basis. A question mark means an unresolved exact introduction/build or missing release-note evidence. No confirmed tag/opcode addition does not mean none existed. The API list is a representative implementation inventory, not a complete playerglobal member-by-member diff.

## Contents

1. [Version matrix](#1-version-matrix)
2. [Binary container and tags](#2-binary-container-and-tags)
3. [AVM1 action reference](#3-avm1-action-reference)
4. [AVM2 and ABC reference](#4-avm2-and-abc-reference)
5. [API classes, methods and events](#5-api-classes-methods-and-events)
6. [Codecs and media](#6-codecs-and-media)
7. [Deprecations and limits](#7-deprecations-and-limits)
8. [FlashVM architecture and acceptance tests](#8-flashvm-architecture-and-acceptance-tests)
9. [How to complete the API inventory](#9-how-to-complete-the-api-inventory)
10. [Sources](#10-sources)

## 1. Version matrix

Header version is not the player build or ABC version. The AVM1/AVM2 distinction is per loaded movie, not selected merely by SWF ≥9. FP API IDs below are documented for 10–20 only; dash = not established by this chart. [S4]

| SWF | FP | Year | AIR | FP API | Tag IDs added | Retired/limited | Main changes | Sources |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 1 | 1 | 1996 | — | — | 0, 1, 2, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13 | — | Vector shapes, timeline, bitmap JPEG, buttons, glyph text, basic navigation actions. | S1 |
| 2 | 2 | 1997 | — | — | 14, 15, 17, 18, 19, 20, 21, 22, 23, 24 | — | Event and streaming PCM/ADPCM audio; lossless bitmaps and expanded shape styles. | S1 |
| 3 | 3 | 1998 | — | — | 26, 28, 32, 33, 34, 35, 36, 39, 43, 45, 46, 48 | — | Nested sprites, alpha, morph shapes, placement by depth, frame labels, new font and button records. | S1 |
| 4 | 4 | 1999 | — | — | 37 | — | Stack arithmetic, variables, conditions, string operations, editable text, MP3. | S1 |
| 5 | 5 | 2000 | — | — | 56, 57, 58 | — | AS1, dynamic prototype objects, functions, arrays, XML, bit operations, runtime asset sharing. | S1 |
| 6 | 6 | 2002 | — | — | 59, 60, 61, 62, 64 | 58 → 64 | CWS/zlib, UTF-8 strings, video (Sorenson Spark), camera/microphone, drawing API, SharedObject, LocalConnection, event handlers. | S1 |
| 7 | 7 | 2003 | — | — | 65, 66 | — | AS2 compiler-level classes/interfaces, AVM1 exceptions, inheritance flags; CSS, MovieClipLoader, script limits. | S1 |
| 8 | 8 | 2005 | — | — | 69, 70, 71, 73, 74, 75, 77, 78, 83, 84 | 57 → 71 | BitmapData, filters, blend modes, bitmap caching, 9-slice, VP6/alpha video, advanced font rendering; local sandbox. | S1 |
| 9 | 9 | 2006 | 1.0 | — | 76, 82, 86, 87, 88, 89 | 12/59: AVM1 only | AVM2/ABC and AS3, display list, typed traits, event propagation, ByteArray; H.264/AAC playback in 9.0.115. | S1 S2 |
| 10 | 10.0 / 10.1 | 2008/2010 | 1.5 / 2.0–2.5 | 662/665/667 | 90, 91 | — | FP10.0: Vector, FTE/CFF fonts, 2.5D, Pixel Bender, generated audio, Speex; FP10.1: multitouch, gestures, memory/power management, direct video decoding where available. | S1 S3 |
| 11 | 10.2 | 2011 | 2.6 | 670 | — | — | StageVideo hardware overlay, full-screen optimization. | S3 |
| 12 | 10.3 | 2011 | 2.7 | 672 | — | — | Acoustic echo suppression, enhanced microphone API, storage/privacy settings integration. | S3 |
| 13 | 11.0 | 2011 | 3.0 | 674 | — | — | ZWS/LZMA, Stage3D/AGAL, JSON, native 64-bit player, G.711 telephony support. | S1 S3 |
| 14 | 11.1 | 2011 | 3.1 | 676 | — | — | Maintenance and platform compatibility; no identified new public tag or opcode. | S3? |
| 15 | 11.2 | 2012 | 3.2 | 678 | — | — | Right/middle mouse events, mouse lock, multithreaded video decoding on supported desktops. | S3 |
| 16 | 11.3 | 2012 | 3.3 | 680 | — | — | Interactive fullscreen keyboard input, texture streaming, Stage3D constrained profile. | S3 |
| 17 | 11.4 | 2012 | 3.4 | 682 | — | — | Desktop AS3 workers, MessageChannel, Stage3D baseline extended, LZMA ByteArray compression. | S3 S5 |
| 18 | 11.5 | 2012 | 3.5 | 684 | 93 | — | Shareable ByteArray, atomic CAS, Mutex/Condition; telemetry for Scout, including tag 93 (EnableTelemetry; exact build gating needs testing). | S1 S3? |
| 19 | 11.6 | 2013 | 3.6 | 686 | — | — | Graphics.readGraphicsData(); graphics introspection and runtime optimizations. | S3 |
| 20 | 11.7 | 2013 | 3.7 | 688 | — | — | Stage3D 16-bit texture formats; maintenance of secure video and graphics. | S3 |
| 21 | 11.8 | 2013 | 3.8 | 690 | — | — | RectangleTexture, larger textures, GameInput gamepad, stopAllMovieClips. | R1 |
| 22 | 11.9 | 2013 | 3.9 | 692 | — | — | Safari safe-mode compatibility and macOS package installer; sandbox/host behavior. | R2 |
| 23 | 12 | 2014 | 4.0 | 694 | — | — | Stage3D buffer usage improvements; investigate per-member metadata before claiming exact API delta. | S3? |
| 24 | 13 | 2014 | 13 | 696 | — | — | Stage3D improvements and text/runtime fixes; precise public member delta not verified. | S3? |
| 25 | 14 | 2014 | 14 | 698 | — | — | Stage3D standard profile (AGAL2), more GPU capabilities. | R3 |
| 26 | 15 | 2014 | 15 | 700 | — | — | Stage3D browser zoom responsiveness; mobile standard profile changes are AIR-specific. | R3 R4 |
| 27 | 16 | 2014 | 16 | 702 | — | — | Stage3D standardConstrained for less capable GPUs. | R3 |
| 28 | 17 | 2015 | 17 | 704 | — | — | Stage3D/runtime improvements; exact release member delta unverified. | S3? |
| 29 | 18 | 2015 | 18 | 706 | — | — | Stage3D browser zoom support extended to more plugin hosts. | R4 |
| 30 | 19 | 2015 | 19 | 708 | — | — | Array/Vector insertAt, removeAt; Stage3D error diagnostics; optional HTML browserzoom. | R4 |
| 31 | 20 | 2015 | 20 | 710 | — | — | Video rotation metadata, Stage3D instancing announced jointly (method documented AIR-only), hardware-acceleration control on selected Windows hosts. | R5 |
| 32 | 21 | 2016 | 21 | — | — | — | Context3D.totalGPUMemory for GPU allocation accounting. | R6 |
| 33 | 22 | 2016 | 22 | — | — | — | macOS release/beta installer separation; fixes; AIR HTMLLoader plugin change is not FP API. | R7 |
| 34 | 23 | 2016 | 23 | — | — | local filesystem default | Browser local SWFs default to local-with-network rather than local-with-filesystem. | S8 |
| 35 | 24 | 2016 | 24 | — | — | — | Spherical/equirectangular video metadata access. | R8 |
| 36 | 25 | 2017 | 25 | — | — | — | Separate HTTP/HTTPS microphone and camera permissions extended to Linux control panel. | R11 |
| 37 | 26 | 2017 | 26 | — | — | — | Direct2D vector printing in selected Windows browser hosts. | R9 |
| 38 | 27 | 2017 | 27 | — | — | — | AudioDeviceManager and AudioOutputChangeEvent; selection requires user action. | R10 |
| 39 | 28 | 2017 | 28 | — | — | — | Fixes to Stage3D memory, file dialog and DRM playback; no new public tag verified. | R12 |
| 40 | 29 | 2018 | 29 | — | — | — | Maintenance; many contemporary AIR SDK changes are not Flash Player APIs. | ? |
| 41 | 30 | 2018 | 30 | — | — | — | Maintenance and security; exact FP API delta not established. | ? |
| 42 | 31 | 2018 | 31 | — | — | — | Maintenance and security; exact FP API delta not established. | ? |
| 43 | 32 | 2018 | 32 | — | — | EOL | Last international Adobe browser/player generation; support ended 2020-12-31, playback block from 2021-01-12. | S7 |



## 2. Binary container and tags

FWS (v1): raw body. CWS (v6): zlib body after the first 8 bytes. ZWS (v13): SWF-specific LZMA wrapper after the length; validate its compressed length and 5-byte properties, not a generic .xz stream. Header: 3-byte signature, UI8 version, UI32 little-endian uncompressed length including the header, then RECT (twips, 20 per pixel), FIXED8 frame rate, UI16 frame count. Tag record: LE UI16, code = header >> 6; length = header & 63; 63 means a following 32-bit length. Decode within a bounded tag slice. Dictionary IDs are UI16, independent of display depth. [S1]

| ID | Hex | Min SWF | Tag | Purpose |
| --- | --- | --- | --- | --- |
| 0 | 0x00 | 1 | End | End root or sprite |
| 1 | 0x01 | 1 | ShowFrame | Advance display timeline |
| 2 | 0x02 | 1 | DefineShape | Vector shape |
| 4 | 0x04 | 1 | PlaceObject | Character and depth |
| 5 | 0x05 | 1 | RemoveObject | Remove character at depth |
| 6 | 0x06 | 1 | DefineBits | JPEG using shared tables |
| 7 | 0x07 | 1 | DefineButton | Button states/actions |
| 8 | 0x08 | 1 | JPEGTables | Shared JPEG tables |
| 9 | 0x09 | 1 | SetBackgroundColor | Stage RGB |
| 10 | 0x0A | 1 | DefineFont | Glyph outlines |
| 11 | 0x0B | 1 | DefineText | Static glyph runs |
| 12 | 0x0C | 1 | DoAction | AVM1 action list |
| 13 | 0x0D | 1 | DefineFontInfo | Font mapping/flags |
| 14 | 0x0E | 2 | DefineSound | Sound asset |
| 15 | 0x0F | 2 | StartSound | SoundInfo playback |
| 17 | 0x11 | 2 | DefineButtonSound | Button-associated sound |
| 18 | 0x12 | 2 | SoundStreamHead | Frame-synchronized stream |
| 19 | 0x13 | 2 | SoundStreamBlock | Stream payload |
| 20 | 0x14 | 2 | DefineBitsLossless | zlib bitmap |
| 21 | 0x15 | 2 | DefineBitsJPEG2 | Self-contained image |
| 22 | 0x16 | 2 | DefineShape2 | Extended styles |
| 23 | 0x17 | 2 | DefineButtonCxform | Button color transform |
| 24 | 0x18 | 2 | Protect | Authoring restriction; not DRM |
| 26 | 0x1A | 3 | PlaceObject2 | Depth-based update/replace |
| 28 | 0x1C | 3 | RemoveObject2 | Depth only |
| 32 | 0x20 | 3 | DefineShape3 | RGBA styles |
| 33 | 0x21 | 3 | DefineText2 | RGBA text |
| 34 | 0x22 | 3 | DefineButton2 | Conditional actions |
| 35 | 0x23 | 3 | DefineBitsJPEG3 | Image plus zlib alpha |
| 36 | 0x24 | 3 | DefineBitsLossless2 | Premultiplied RGBA |
| 37 | 0x25 | 4 | DefineEditText | Editable/dynamic text |
| 39 | 0x27 | 3 | DefineSprite | Nested timeline |
| 43 | 0x2B | 3 | FrameLabel | Label; named anchor from 6 |
| 45 | 0x2D | 3 | SoundStreamHead2 | Extended stream header |
| 46 | 0x2E | 3 | DefineMorphShape | Interpolated geometry |
| 48 | 0x30 | 3 | DefineFont2 | Font metrics, codes |
| 56 | 0x38 | 5 | ExportAssets | Export named characters |
| 57 | 0x39 | 5 | ImportAssets | Legacy import; max SWF 7 |
| 58 | 0x3A | 5 | EnableDebugger | SWF 5 only |
| 59 | 0x3B | 6 | DoInitAction | AVM1 sprite init |
| 60 | 0x3C | 6 | DefineVideoStream | Codec and dimensions |
| 61 | 0x3D | 6 | VideoFrame | Compressed video frame |
| 62 | 0x3E | 6 | DefineFontInfo2 | Language code |
| 64 | 0x40 | 6 | EnableDebugger2 | New debugger marker |
| 65 | 0x41 | 7 | ScriptLimits | Recursion and timeout |
| 66 | 0x42 | 7 | SetTabIndex | Focus order |
| 69 | 0x45 | 8 | FileAttributes | Required first tag; AS3 flag from 9 |
| 70 | 0x46 | 8 | PlaceObject3 | Filters/blend/cache; later fields |
| 71 | 0x47 | 8 | ImportAssets2 | Replacement for 57 |
| 73 | 0x49 | 8 | DefineFontAlignZones | Font hint zones |
| 74 | 0x4A | 8 | CSMTextSettings | Advanced text settings |
| 75 | 0x4B | 8 | DefineFont3 | High-resolution glyphs |
| 76 | 0x4C | 9 | SymbolClass | Character to AVM2 class |
| 77 | 0x4D | 8 | Metadata | XML metadata |
| 78 | 0x4E | 8 | DefineScalingGrid | 9-slice |
| 82 | 0x52 | 9 | DoABC | Flags/name/ABC |
| 83 | 0x53 | 8 | DefineShape4 | Stroke/fill rules |
| 84 | 0x54 | 8 | DefineMorphShape2 | Extended morph styles |
| 86 | 0x56 | 9 | DefineSceneAndFrameLabelData | Scene/label indexes |
| 87 | 0x57 | 9 | DefineBinaryData | Embedded bytes |
| 88 | 0x58 | 9 | DefineFontName | Font name/copyright |
| 89 | 0x59 | 9 | StartSound2 | By AS3 class; FP 9.0.45+ |
| 90 | 0x5A | 10 | DefineBitsJPEG4 | JPEG deblocking |
| 91 | 0x5B | 10 | DefineFont4 | OpenType CFF |
| 93 | 0x5D | 18? | EnableTelemetry | Optional profiling marker; verify build |



Historical/implementation-only codes (not all part of the normative spec): distinguish unknown/reserved from deprecated. Do not generate these by default. [S11, S13]

| ID | Name | Classification |
| --- | --- | --- |
| 3 | FreeCharacter | Historical SWF1 |
| 25 | PathsArePostscript | Historical; semantics uncertain |
| 29 | SyncFrame | Historical |
| 31 | FreeAll | Historical |
| 38 | DefineVideo | Historical; not DefineVideoStream |
| 40 | NameCharacter | Historical SWF3 |
| 41 | ProductInfo | Tool metadata, version uncertain |
| 42 | DefineTextFormat | Historical |
| 47 | GenerateFrame | Generator legacy |
| 49 | GeneratorCommand | Generator legacy |
| 50 | DefineCommandObject | Generator legacy |
| 51 | CharacterSet | Historical |
| 52 | ExternalFont | Historical |
| 63 | DebugID | SWF6-era debugger metadata |
| 72 | DoABC / DoABCDefine | Early SWF9 raw ABC; distinguish 82 flags/name |
| 94 | PlaceObject4 | Implementation-known AMF placement extension; exact minimum SWF not verified |



Important field evolution: PlaceObject2 adds clip actions (SWF5); event flags expand in SWF6; FileAttributes 69 adds ActionScript3 in SWF9 and UseGPU/UseDirectBlit in SWF10. DoABC (82) has flags and a NUL-terminated name; code 72 is not interchangeable. The SWF v19 spec does not enumerate every future tag. Never reject a valid later file simply because it has no new tags.

## 3. AVM1 action reference

Action records: UI8 opcode; opcodes ≥0x80 have UI16 length then payload. 0x00 terminates an action list. Version groups below are the documented SWF action generations (the SWF v19 spec groups early navigation under SWF3, although earlier players had basic actions) based on S1; verify per-action edge semantics with S10. No new normative AVM1 instruction set was identified for SWF8–43. AS2 compiles to AVM1.

| Min SWF | Opcode | Action |
| --- | --- | --- |
| 3 | 0x04 | NextFrame |
| 3 | 0x05 | PreviousFrame |
| 3 | 0x06 | Play |
| 3 | 0x07 | Stop |
| 3 | 0x08 | ToggleQuality |
| 3 | 0x09 | StopSounds |
| 3 | 0x81 | GotoFrame |
| 3 | 0x83 | GetURL |
| 3 | 0x8A | WaitForFrame |
| 3 | 0x8B | SetTarget |
| 3 | 0x8C | GoToLabel |
| 4 | 0x0A | Add |
| 4 | 0x0B | Subtract |
| 4 | 0x0C | Multiply |
| 4 | 0x0D | Divide |
| 4 | 0x0E | Equals |
| 4 | 0x0F | Less |
| 4 | 0x10 | And |
| 4 | 0x11 | Or |
| 4 | 0x12 | Not |
| 4 | 0x13 | StringEquals |
| 4 | 0x14 | StringLength |
| 4 | 0x15 | StringExtract |
| 4 | 0x17 | Pop |
| 4 | 0x18 | ToInteger |
| 4 | 0x1C | GetVariable |
| 4 | 0x1D | SetVariable |
| 4 | 0x20 | SetTarget2 |
| 4 | 0x21 | StringAdd |
| 4 | 0x22 | GetProperty |
| 4 | 0x23 | SetProperty |
| 4 | 0x24 | CloneSprite |
| 4 | 0x25 | RemoveSprite |
| 4 | 0x26 | Trace |
| 4 | 0x27 | StartDrag |
| 4 | 0x28 | EndDrag |
| 4 | 0x29 | StringLess |
| 4 | 0x30 | RandomNumber |
| 4 | 0x31 | MBStringLength |
| 4 | 0x32 | CharToAscii |
| 4 | 0x33 | AsciiToChar |
| 4 | 0x34 | GetTime |
| 4 | 0x35 | MBStringExtract |
| 4 | 0x36 | MBCharToAscii |
| 4 | 0x37 | MBAsciiToChar |
| 4 | 0x8D | WaitForFrame2 |
| 4 | 0x96 | Push |
| 4 | 0x99 | Jump |
| 4 | 0x9A | GetURL2 |
| 4 | 0x9D | If |
| 4 | 0x9E | Call |
| 4 | 0x9F | GotoFrame2 |
| 5 | 0x3A | Delete |
| 5 | 0x3B | Delete2 |
| 5 | 0x3C | DefineLocal |
| 5 | 0x3D | CallFunction |
| 5 | 0x3E | Return |
| 5 | 0x3F | Modulo |
| 5 | 0x40 | NewObject |
| 5 | 0x41 | DefineLocal2 |
| 5 | 0x42 | InitArray |
| 5 | 0x43 | InitObject |
| 5 | 0x44 | TypeOf |
| 5 | 0x45 | TargetPath |
| 5 | 0x46 | Enumerate |
| 5 | 0x47 | Add2 |
| 5 | 0x48 | Less2 |
| 5 | 0x49 | Equals2 |
| 5 | 0x4A | ToNumber |
| 5 | 0x4B | ToString |
| 5 | 0x4C | PushDuplicate |
| 5 | 0x4D | StackSwap |
| 5 | 0x4E | GetMember |
| 5 | 0x4F | SetMember |
| 5 | 0x50 | Increment |
| 5 | 0x51 | Decrement |
| 5 | 0x52 | CallMethod |
| 5 | 0x53 | NewMethod |
| 5 | 0x60 | BitAnd |
| 5 | 0x61 | BitOr |
| 5 | 0x62 | BitXor |
| 5 | 0x63 | BitLShift |
| 5 | 0x64 | BitRShift |
| 5 | 0x65 | BitURShift |
| 5 | 0x87 | StoreRegister |
| 5 | 0x88 | ConstantPool |
| 5 | 0x94 | With |
| 5 | 0x9B | DefineFunction |
| 6 | 0x54 | InstanceOf |
| 6 | 0x55 | Enumerate2 |
| 6 | 0x66 | StrictEquals |
| 6 | 0x67 | Greater |
| 6 | 0x68 | StringGreater |
| 7 | 0x2A | Throw |
| 7 | 0x2B | CastOp |
| 7 | 0x2C | ImplementsOp |
| 7 | 0x69 | Extends |
| 7 | 0x8E | DefineFunction2 |
| 7 | 0x8F | Try |



| Operands and behavior | Implementation |
| --- | --- |
| 0x96 Push | Typed values: string, float, null, undefined, register, boolean, double, integer, constant8/16. Types beyond early literals are version-dependent. |
| 0x99 Jump / 0x9D If | SI16 displacement from end of action; boundary check. |
| 0x9B DefineFunction / 0x8E DefineFunction2 | Parameter list, code size; register allocation and preload/suppress flags in Function2. |
| 0x8F Try / 0x94 With | Bounded nested blocks; catch register/name; finally, scope chain. |
| 0x0A Add vs 0x47 Add2 | Legacy numeric vs dynamic coercion/concatenation; test NaN and undefined. |
| 0x22/23 Get/SetProperty | Legacy numeric movie property index; not the same as GetMember/SetMember. |



Legacy value representation, prototype chain, _root/_parent/_levelN, target paths, event ordering, case sensitivity (SWF≤6 commonly case-insensitive, SWF7+ case-sensitive), Unicode and numeric coercion need differential tests. Do not allocate standard opcodes to FlashVM-specific Limbo extensions.

## 4. AVM2 and ABC reference

AVM2 appears with SWF9/FP9. Typical ABC version is 46.16 (major.minor; stored minor first). ABC pools: int, uint, double, string, namespace, namespace set, multiname. Then method_info, metadata, instances/classes, scripts, method bodies, exception tables and traits. Namespace identity and runtime multinames are essential. U30 uses variable-length encoding (up to 5 bytes); S24 branch offsets, signed/unsigned operands, stack and scope verification must be independent of host integer size. [S2,S9]

| Group | Opcode | Mnemonic |
| --- | --- | --- |
| Control | 0x01 | bkpt |
| Control | 0x02 | nop |
| Control | 0x03 | throw |
| Control | 0x08 | kill |
| Control | 0x09 | label |
| Control | 0x0C | ifnlt |
| Control | 0x0D | ifnle |
| Control | 0x0E | ifngt |
| Control | 0x0F | ifnge |
| Control | 0x10 | jump |
| Control | 0x11 | iftrue |
| Control | 0x12 | iffalse |
| Control | 0x13 | ifeq |
| Control | 0x14 | ifne |
| Control | 0x15 | iflt |
| Control | 0x16 | ifle |
| Control | 0x17 | ifgt |
| Control | 0x18 | ifge |
| Control | 0x19 | ifstricteq |
| Control | 0x1A | ifstrictne |
| Control | 0x1B | lookupswitch |
| Control | 0x47 | returnvoid |
| Control | 0x48 | returnvalue |
| Stack | 0x20 | pushnull |
| Stack | 0x21 | pushundefined |
| Stack | 0x24 | pushbyte |
| Stack | 0x25 | pushshort |
| Stack | 0x26 | pushtrue |
| Stack | 0x27 | pushfalse |
| Stack | 0x28 | pushnan |
| Stack | 0x29 | pop |
| Stack | 0x2A | dup |
| Stack | 0x2B | swap |
| Stack | 0x2C | pushstring |
| Stack | 0x2D | pushint |
| Stack | 0x2E | pushuint |
| Stack | 0x2F | pushdouble |
| Stack | 0x31 | pushnamespace |
| Scope & names | 0x04 | getsuper |
| Scope & names | 0x05 | setsuper |
| Scope & names | 0x06 | dxns |
| Scope & names | 0x07 | dxnslate |
| Scope & names | 0x1C | pushwith |
| Scope & names | 0x1D | popscope |
| Scope & names | 0x30 | pushscope |
| Scope & names | 0x59 | getdescendants |
| Scope & names | 0x5D | findpropstrict |
| Scope & names | 0x5E | findproperty |
| Scope & names | 0x5F | finddef |
| Scope & names | 0x60 | getlex |
| Scope & names | 0x64 | getglobalscope |
| Scope & names | 0x65 | getscopeobject |
| Scope & names | 0x67 | getouterscope |
| Object & call | 0x40 | newfunction |
| Object & call | 0x41 | call |
| Object & call | 0x42 | construct |
| Object & call | 0x43 | callmethod |
| Object & call | 0x44 | callstatic |
| Object & call | 0x45 | callsuper |
| Object & call | 0x46 | callproperty |
| Object & call | 0x49 | constructsuper |
| Object & call | 0x4A | constructprop |
| Object & call | 0x4C | callproplex |
| Object & call | 0x4E | callsupervoid |
| Object & call | 0x4F | callpropvoid |
| Object & call | 0x53 | applytype |
| Object & call | 0x55 | newobject |
| Object & call | 0x56 | newarray |
| Object & call | 0x57 | newactivation |
| Object & call | 0x58 | newclass |
| Object & call | 0x5A | newcatch |
| Object & call | 0x61 | setproperty |
| Object & call | 0x66 | getproperty |
| Object & call | 0x68 | initproperty |
| Object & call | 0x6A | deleteproperty |
| Object & call | 0x6C | getslot |
| Object & call | 0x6D | setslot |
| Object & call | 0x6E | getglobalslot |
| Object & call | 0x6F | setglobalslot |
| Locals | 0x62 | getlocal |
| Locals | 0x63 | setlocal |
| Locals | 0x92 | inclocal |
| Locals | 0x94 | declocal |
| Locals | 0xC2 | inclocal_i |
| Locals | 0xC3 | declocal_i |
| Locals | 0xD0 | getlocal_0 |
| Locals | 0xD1 | getlocal_1 |
| Locals | 0xD2 | getlocal_2 |
| Locals | 0xD3 | getlocal_3 |
| Locals | 0xD4 | setlocal_0 |
| Locals | 0xD5 | setlocal_1 |
| Locals | 0xD6 | setlocal_2 |
| Locals | 0xD7 | setlocal_3 |
| Iteration | 0x1E | nextname |
| Iteration | 0x1F | hasnext |
| Iteration | 0x23 | nextvalue |
| Iteration | 0x32 | hasnext2 |
| Conversion | 0x70 | convert_s |
| Conversion | 0x71 | esc_xelem |
| Conversion | 0x72 | esc_xattr |
| Conversion | 0x73 | convert_i |
| Conversion | 0x74 | convert_u |
| Conversion | 0x75 | convert_d |
| Conversion | 0x76 | convert_b |
| Conversion | 0x77 | convert_o |
| Conversion | 0x78 | checkfilter |
| Conversion | 0x80 | coerce |
| Conversion | 0x81 | coerce_b |
| Conversion | 0x82 | coerce_a |
| Conversion | 0x83 | coerce_i |
| Conversion | 0x84 | coerce_d |
| Conversion | 0x85 | coerce_s |
| Conversion | 0x86 | astype |
| Conversion | 0x87 | astypelate |
| Conversion | 0x88 | coerce_u |
| Conversion | 0x89 | coerce_o |
| Arithmetic | 0x90 | negate |
| Arithmetic | 0x91 | increment |
| Arithmetic | 0x93 | decrement |
| Arithmetic | 0x95 | typeof |
| Arithmetic | 0x96 | not |
| Arithmetic | 0x97 | bitnot |
| Arithmetic | 0xA0 | add |
| Arithmetic | 0xA1 | subtract |
| Arithmetic | 0xA2 | multiply |
| Arithmetic | 0xA3 | divide |
| Arithmetic | 0xA4 | modulo |
| Arithmetic | 0xA5 | lshift |
| Arithmetic | 0xA6 | rshift |
| Arithmetic | 0xA7 | urshift |
| Arithmetic | 0xA8 | bitand |
| Arithmetic | 0xA9 | bitor |
| Arithmetic | 0xAA | bitxor |
| Arithmetic | 0xAB | equals |
| Arithmetic | 0xAC | strictequals |
| Arithmetic | 0xAD | lessthan |
| Arithmetic | 0xAE | lessequals |
| Arithmetic | 0xAF | greaterthan |
| Arithmetic | 0xB0 | greaterequals |
| Arithmetic | 0xB1 | instanceof |
| Arithmetic | 0xB2 | istype |
| Arithmetic | 0xB3 | istypelate |
| Arithmetic | 0xB4 | in |
| Arithmetic | 0xC0 | increment_i |
| Arithmetic | 0xC1 | decrement_i |
| Arithmetic | 0xC4 | negate_i |
| Arithmetic | 0xC5 | add_i |
| Arithmetic | 0xC6 | subtract_i |
| Arithmetic | 0xC7 | multiply_i |
| Debug | 0xEF | debug |
| Debug | 0xF0 | debugline |
| Debug | 0xF1 | debugfile |
| Debug | 0xF2 | bkptline |



Later / implementation-dependent instructions: 0x35 li8, 0x36 li16, 0x37 li32, 0x38 lf32, 0x39 lf64, 0x3A si8, 0x3B si16, 0x3C si32, 0x3D sf32, 0x3E sf64, 0x50 sxi1, 0x51 sxi8, 0x52 sxi16: domain-memory extensions associated with FP10+; exact acceptance depends on ABC and runtime. 0x53 applytype is associated with generic Vector in FP10, not initial public FP9 use. Some debug/legacy/internal or float/decimal opcodes differ across engines. No verified per-release new general-purpose opcode list for SWF11–43. Keep unsupported/reserved explicit; do not execute merely based on a mnemonic from an implementation.

Verifier checklist: decode each instruction and operand; validate constant pool and local indices; branch to an instruction boundary; lookupswitch offsets are relative to its opcode, ordinary branches relative to the next instruction; build CFG including exceptions; merge compatible types and stack/scope heights; check max_stack/local_count/init_scope_depth/max_scope_depth; reject malformed methods before interpreter/JIT. GC roots must include operand stack, local registers, scope stack, closures, class traits, exceptions and native handles.

## 5. API classes, methods and events

Representative API index by first relevant SWF generation, not an exhaustive member inventory; mixed rows may include older supporting classes or later exact-build features. For member-level introduction, consult the linked Runtime Versions metadata and SWC diff procedure in §9.

| SWF | Classes / members / events | Implementation concern |
| --- | --- | --- |
| 4 | _root, _levelN, _x, _y, _alpha, gotoAndPlay, tellTarget, getURL, trace | Timeline property/action bridge; not AS3 classes. |
| 5 | Object, Function, Array, String, Number, Boolean, Math, Date, XML, XMLSocket; MovieClip.attachMovie, duplicateMovieClip; Sound.start, stop | Prototype objects and dynamic methods; first-generation AS1 standard library. |
| 6 | SharedObject.getLocal, flush; LocalConnection.connect, send; NetConnection.connect, NetStream.play; Camera.get, Microphone.get; MovieClip.beginFill, lineTo; onPress, onRelease, onEnterFrame, onLoad, onData | Persistence, network, AV capture and callback model. |
| 7 | MovieClipLoader.loadClip, addListener; LoadVars.sendAndLoad; TextField.StyleSheet; onLoadInit, onLoadError | Load progress, AS2/MovieClip support; LoadVars originated earlier (FP6). |
| 8 | flash.display.BitmapData, draw, copyPixels, lock/ unlock; flash.filters.BlurFilter, DropShadowFilter, ColorMatrixFilter; MovieClip.cacheAsBitmap, blendMode, scale9Grid; ExternalInterface.call, addCallback; FileReference.browse, upload, download | AVM1/AS2 API; bitmap compositor, browser bridge and file picker. |
| 9 | flash.display.DisplayObject, Sprite, MovieClip, Stage, Loader, LoaderInfo, Graphics, Shape, Bitmap, BitmapData; addChild, removeChild, getChildAt, gotoAndStop, addFrameScript; flash.events.EventDispatcher.addEventListener, dispatchEvent | AS3 display tree and capture/target/bubble event propagation; do not alias AS2 objects. |
| 9 | Event.ADDED, REMOVED, ENTER_FRAME, COMPLETE; MouseEvent.CLICK, MOUSE_DOWN, MOUSE_MOVE; KeyboardEvent.KEY_DOWN; ProgressEvent.PROGRESS; IOErrorEvent.IO_ERROR; SecurityErrorEvent.SECURITY_ERROR | Typed event classes, dispatch order and cancellation. |
| 9 | flash.utils.ByteArray.readInt, writeInt, readObject, writeObject; Dictionary; Timer.start/stop; TimerEvent.TIMER; ApplicationDomain.getDefinition; URLLoader.load; Socket.connect; NetStream, XML, XMLList, QName, Namespace | AMF serialization, timer queue, domains, networking, E4X. |
| 9 | flash.media.Sound.play, SoundChannel.stop, SoundTransform, SoundMixer.computeSpectrum; Video.attachNetStream; Camera.getCamera, Microphone.getMicrophone | AS3 multimedia facade; H.264/AAC at 9.0.115 for external playback. |
| 10 | Vector.<T>, fixed; Matrix3D, Vector3D, PerspectiveProjection; DisplayObject.transform.matrix3D, z, rotationX/Y/Z; Graphics.drawTriangles; Shader, ShaderJob, ShaderFilter | Typed vectors, projected rendering, Pixel Bender. |
| 10 | flash.text.engine.TextBlock, TextElement, TextLine, FontDescription, ElementFormat; createTextLine; Sound.extract, SampleDataEvent.SAMPLE_DATA | FTE shaping and streaming audio callback; FP10.0. |
| 10 | Multitouch.inputMode, TouchEvent.TOUCH_BEGIN/MOVE/END; TransformGestureEvent.GESTURE_ZOOM/PAN/ROTATE; GestureEvent.GESTURE_TWO_FINGER_TAP | FP10.1; stage mapping, touch identity and gesture recognizer. |
| 11 | Stage.stageVideos; StageVideo.attachNetStream, viewPort; StageVideoEvent.RENDER_STATE; StageVideoAvailabilityEvent.STAGE_VIDEO_AVAILABILITY | Overlay/fallback and hardware capability. |
| 12 | Microphone.getEnhancedMicrophone, MicrophoneEnhancedOptions | Echo cancellation is provider-dependent. |
| 13 | Stage.stage3Ds; Stage3D.requestContext3D; Event.CONTEXT3D_CREATE; Context3D.configureBackBuffer, clear, present, createProgram, createVertexBuffer, createIndexBuffer, createTexture, drawTriangles, setProgram, setTextureAt; Program3D.upload; JSON.parse/stringify | GPU state machine, AGAL shader validation; JSON. |
| 15 | MouseEvent.RIGHT_CLICK, MIDDLE_CLICK, RIGHT_MOUSE_DOWN, MIDDLE_MOUSE_DOWN; MouseEvent.movementX/Y; Stage.mouseLock | Host pointer capability. |
| 16 | StageDisplayState.FULL_SCREEN_INTERACTIVE, FullScreenEvent.FULL_SCREEN_INTERACTIVE_ACCEPTED; Context3DProfile.BASELINE_CONSTRAINED; TextureBase/Texture streaming | User consent; streaming texture uploads. |
| 17 | WorkerDomain.current.createWorker; Worker.start, terminate, createMessageChannel, setSharedProperty, getSharedProperty; MessageChannel.send, receive, close; Event.CHANNEL_MESSAGE, WORKER_STATE; ByteArray.compress/uncompress with CompressionAlgorithm.LZMA | Separate heaps and message delivery; check exact LZMA build. |
| 18 | ByteArray.shareable, atomicCompareAndSwapIntAt, atomicCompareAndSwapLength; Mutex.lock, tryLock, unlock; Condition.wait, notify, notifyAll | FP11.5 per member documentation; recursive mutex, shared backing memory, aligned CAS. Domain memory is distinct. |
| 19 | Graphics.readGraphicsData; IGraphicsData, GraphicsPath, GraphicsStroke, GraphicsSolidFill | Reverse graphics representation and roundtrip. |
| 20 | Context3DTextureFormat.BGR_PACKED, BGRA_PACKED | 16-bit texture formats; query capability. |
| 21 | Context3D.createRectangleTexture, RectangleTexture; DisplayObjectContainer.stopAllMovieClips; GameInput, GameInputDevice, GameInputControl; GameInputEvent.DEVICE_ADDED, DEVICE_REMOVED | GPU and game controllers; test platform availability. |
| 25 | Context3DProfile.STANDARD | AGAL2 capability, feature limits. |
| 27 | Context3DProfile.STANDARD_CONSTRAINED | Reduced hardware profile. |
| 30 | Array.insertAt/removeAt, Vector.insertAt/removeAt | Check coercion, negative index and fixed vector length. |
| 31 | Video rotation metadata; Context3D.drawTrianglesInstanced (AIR20 only per API reference) | Do not expose AIR-only methods as FP API without SWC evidence. |
| 32 | Context3D.totalGPUMemory | Track GPU object allocations and disposal. |
| 35 | NetStream spherical video metadata (member name to verify in SWC) | Expose projection metadata without assuming full VR renderer. |
| 38 | flash.media.AudioDeviceManager.audioDeviceManager, deviceNames, selectedDeviceIndex; AudioOutputChangeEvent.AUDIO_OUTPUT_CHANGE | Device hotplug and user-authorized selection. |



## 6. Codecs and media

IDs in SWF tags, FLV packet headers and FFmpeg codec IDs are separate namespaces. Minimum versions with ? require further verification. [S1, S3]

| Kind | ID | Min generation | Codec / notes |
| --- | --- | --- | --- |
| Audio | 0 | 1/2 | Native-endian PCM (historical), avoid treating as universal LE. |
| Audio | 1 | 2 | SWF ADPCM; variable bit depth, reset blocks. |
| Audio | 2 | 4 | MP3; SWF seek/sample count and gapless accounting. |
| Audio | 3 | 4+ | Little-endian uncompressed PCM. |
| Audio | 4,5,6 | 6+? | Nellymoser 16 kHz, 8 kHz, generic; exact historical introduction differs by ID. |
| Audio | 11 | 10 | Speex; primarily voice streaming. |
| Video | 2 | 6 | Sorenson Spark (FLV1). |
| Video | 3 | 6 | Screen Video / zlib. |
| Video | 4 | 8 | On2 VP6. |
| Video | 5 | 8 | On2 VP6 with alpha. |
| Video | 6 | 8 | Screen Video v2. |
| FLV audio | 10 | FP9.0.115 | AAC in FLV/MP4 streaming; not DefineSound type 10. |
| FLV video | 7 | FP9.0.115 | AVC/H.264 in FLV/MP4; not a standard DefineVideoStream codec ID in Adobe SWF spec. |
| FLV audio | 7,8 | FP11 | G.711 A-law/μ-law in applicable streaming paths; distinguish from SWF sound assets. |
| Image | 6/21/35/90 | 1/2/3/10 | JPEG variants; PNG/GIF89a payload support from SWF10; alpha plane in 35/90. |
| Image | 20/36 | 2/3 | zlib-compressed indexed, RGB15/RGB24 or ARGB according to bitmap format and tag. |



Audio header parameters: sound rate index 0/1/2/3 corresponds nominally to 5.5/11/22/44 kHz (often 5512.5/11025/22050/44100); 8/16-bit flag and mono/stereo flag. Some compressed codecs determine their own sample rate. Decode with exact sample clocks; do not use frame timing as the only audio clock. VideoFrame frame number is not an external stream PTS.

## 7. Deprecations and limits

| SWF/FP | Removed, replaced or restricted | FlashVM policy |
| --- | --- | --- |
| 3+ | PlaceObject(4)/RemoveObject(5) superseded by 26/28; not formally removed. | Keep both parsers. |
| 6 | EnableDebugger 58 deprecated; replaced by 64. | Accept metadata safely; not an auth boundary. |
| 7–8 | Cross-domain checks strengthened; 57 ImportAssets deprecated in 8; local-with-filesystem vs local-with-network. | Version-aware model plus stricter user policy. |
| 9 | AVM1 actions and AVM2 ABC are not interchangeable; AS3 cannot directly manipulate AS2 objects. | Keep AVM1 support; bridge only through defined mechanisms. |
| FP10+ | File and clipboard operations may require real user gestures; cross-domain and sandbox rules. | No silent permissions. |
| FP11.1/11.2 | Android browser plugin discontinued; classic Linux NPAPI later resumed; not SWF-format removals. | Android arm64 native frontend independent of plugin. |
| FP23 / SWF34 | Browser local filesystem access no longer default. | Explicit grant or per-run policy. |
| FP32 / SWF43 | Official EOL and execution block; not removal of SWF syntax. | Independent implementation, no original plugin required. |



Limits to enforce: tag payload size and decompression budget, recursion/timeout from ScriptLimits constrained by host maximum, bounded bitmap dimensions and multiplication, Stage3D caps by profile, network/timeouts, worker/message limits. Do not promise exact Adobe platform-specific maximums without measurements. AIR-only NativeProcess, File/FileStream, NativeWindow, ANE, HTMLLoader, StageWebView are outside browser Flash Player conformance.

## 8. FlashVM architecture and acceptance tests

Suggested design: the AVM1 and AVM2 engines share rendering, multimedia, I/O and debug services but maintain different object models and scheduling. The paths below refer to the known project layout conceptually; they are not claims about current checked-out source files.

```text
SWF container -> version-aware tag parser -> resources / timeline
                       |                  |
             AVM1 Actions           AVM2 ABC + verifier
             interp / JIT           interp / JIT / GC
                       \                  /
                       runtime adapters
      graphics2D / Stage3D / text / audio / video / network
                  frontends + debugger
AS1 / AS2 / AS3 / Limbo -> FIR v1 -> target-specific bytecode -> linker
```

| Subsystem | Proposed change | Acceptance test (EN) |
| --- | --- | --- |
| Loader / parser | FWS/CWS/ZWS; bitreader, twips, signed fields, tag sub-readers, bounded allocation. | Malformed size, truncation, recursive sprite, compression bomb, unknown tag. |
| Timeline & display | Shared render resources, distinct AVM1 depth model and AVM2 display tree; masks, blend, filters, nine-slice. | Golden pixel tests at SWF 1/3/8/9/10, event order. |
| AVM1 | Preserve existing interpreter/JIT, version-aware coercions/case sensitivity, stack underflow behavior, scopes and target lookup. | Differential traces across SWF4/5/6/7/8 and late AVM1 SWFs. |
| AVM2 | Independent ABC reader, verifier, traits, multinames, domains, class init, interpreter, GC roots and exception unwinding. | Invalid bytecode rejection; verifier CFG joins; exception tables; inheritance; E4X. |
| JIT & FIR | Keep shared low-level IR but preserve language-specific semantic helpers; explicit exception/safepoint edges; deoptimization and W^X. | Same trace, output, heap and error under interpreter/JIT on x64/arm64. |
| Compiler/linker | C99 Coco/R frontends AS1/AS2/AS3/Limbo; AS3 emits ABC, AS1/AS2 emits Actions; separate asset linker and version-aware checks. | Round trips; reproducible output; reject features above target version. |
| Text & fonts | Font1/2/3 vector glyphs, CFF/FTE, Unicode, bidi/shaping; use platform adapters or FreeType/HarfBuzz. | Glyph metrics, mixed RTL/LTR, selection, clipping, embedded fonts. |
| Multimedia | Existing src/multimedia FFmpeg bridge: per-codec decoder, audio mixer, clock, stream scheduling, capture permission, optional hardware acceleration. | PCM/ADPCM/MP3/VP6 etc; timestamp drift, seek, loop, no clicks on Android. |
| Stage3D | Translate validated AGAL to backend shaders; state tracker, buffer/texture ownership, context loss, profile-specific caps; software fallback or report unavailable. | Profile limits; shader op tests; malformed AGAL; context recreation; GPU memory. |
| Workers | Separate AVM2 heaps, shared memory ownership, message serialization, mutex/condition, atomics; keep existing Limbo channels distinct. | Ordering, close/terminate, deadlock tests, race detector, cancellation. |
| Host & sandbox | Network/file/clipboard/camera/mic permissions separate from target SWF; no default unrestricted IO; frontends SDL, GTK3, Qt5, Clutter3D, Linux FB, Android. | Denied/allowed permissions, origin and cross-domain policies, fullscreen/gesture. |
| Debugger | VM/worker ID, original source map, bytecode offset, interpreter/JIT flag, globals/locals/params when available; crash ZIP redaction. | Non-force/force mode, exceptions, JIT stack reconstruction and source mapping. |



| SWF | Milestone (not existing R25 numbering) |
| --- | --- |
| 1–3 | loader, timeline, shapes, sound |
| 4–7 | AVM1 actions, prototypes, CWS, video, AS2 exception tests |
| 8 | bitmap, blend, filters, text, VP6; full AVM1 regression |
| 9 | ABC parser/verifier, AS3 interpreter, domains, GC, event tree |
| 10–12 | Vector, FTE, 2.5D, audio generation, StageVideo, touch |
| 13–16 | LZMA, AGAL, Stage3D profiles, texture streaming |
| 17–18 | Worker/IPC/synchronization and telemetry |
| 19–25 | graphics introspection, gamepads, GPU profiles |
| 26–43 | member-by-member version gates, host APIs, security and regression |



## 9. How to complete the API inventory

To obtain a truly exhaustive API delta, acquire authorized historical playerglobal.swc files for FP9, 10.0, 10.1, 10.2, 10.3, 11.0–11.9, 12–32; record SHA256, source, FP version and compiler target. Unzip catalog.xml/library.swf, parse ABC traits and metadata. Normalize by namespace-qualified class/member, kind, static flag, signature, default values, inheritance and API metadata; compare neighboring snapshots. Record added, removed, changed and runtime-only behavior separately. AS1/AS2 require historical class documentation and AVM1 runtime tests because no equivalent playerglobal ABC exists. Do not distribute proprietary SWCs or assume an AIR SDK SWC is the same.

```text
swf_version,player_build,api_id,vm,namespace,class,member,kind,
signature,change,source,evidence,platform,flashvm_status,test_id
```

Implementation statuses: UNKNOWN, PARSED, INTERPRETED, JIT, HOST_DEPENDENT, CONFORMANT, UNSUPPORTED. Acceptance requires positive and negative tests per version; a parser accepting the header is not conformance. Use original generated fixtures and compare interpreter/JIT traces, frame hashes with tolerances, audio sample counts and event timelines. Check the latest SWF header even when only very early tags appear. Outstanding research: exact FP APIs for late releases flagged ?, introduction of undocumented tag 94, precise codec and opcode gates, differences among NPAPI/PPAPI/ActiveX/projector, and full SWC member diff.

## 10. Sources

- **S1** — [Adobe SWF File Format Specification v19, 2012](https://open-flash.github.io/mirrors/swf-spec-19.pdf)

- **S2** — [Adobe AVM2 Overview, May 2007](https://jmendeth.com/snapshot/4d9475cfb10af8142e331551dc9b91e1217dc8c6/media/2014-05-17-reverse-engineering-flash/avm2overview.pdf)

- **S3** — [AS3 API reference (Adobe documentation mirror; Runtime Versions on members)](https://docs.ruffle.rs/en_US/FlashPlatform/reference/actionscript/3/)

- **S4** — [Ruffle SWF/FP/API version chart](https://github.com/ruffle-rs/ruffle/wiki/SWF-version-chart)

- **S5** — [Adobe documentation: communicating between workers](https://docs.ruffle.rs/en_US/as3/dev/WS2f73111e7a180bd0-5856a8af1390d64d08c-7ffe.html)

- **S6** — [Library of Congress: SWF family and historical specification archives](https://wwws.loc.gov/preservation/digital/formats/fdd/fdd000629.shtml)

- **S7** — [Adobe Flash EOL](https://www.adobe.com/products/flashplayer/end-of-life.html)

- **S8** — [Flash Player 23 release announcement excerpt (secondary archive)](https://nautilus.bjornweb.nl/files/playing-in-the-sandbox-confidence-20190604.pdf)

- **S9** — [Adobe Flash avmplus ABC 46.16 format](https://github.com/adobe-flash/avmplus/blob/master/doc/abcFormat-46-16.txt)

- **S10** — [Ruffle SWF AVM specification errata](https://github.com/ruffle-rs/ruffle/wiki/SWF-AVM-Specification-Errata)

- **S11** — [SWF tags supplemental index (includes unofficial entries)](https://madetoorder.software/swf_tags)

- **S12** — [Adobe Flash Player 32 admin guide](https://developer.adobe.com/flash/devnet/flashplayer/articles/flash-player-admin-guide)

- **R1** — [Adobe FP 11.8 release](https://community.adobe.com/questions-638/7-9-2013-flash-player-11-8-release-announcement-691793)

- **R2** — [Adobe FP 11.9 release](https://community.adobe.com/questions-638/10-8-2013-flash-player-11-9-release-announcement-694808)

- **R3** — [Adobe FP 16 release (also FP 14–15 profile history)](https://community.adobe.com/questions-638/12-9-2014-release-flash-player-16-703502)

- **R4** — [Adobe FP 19 release (including FP 15/18 zoom history)](https://community.adobe.com/questions-638/9-21-2015-release-flash-player-19-708651)

- **R5** — [Adobe FP 20 release](https://community.adobe.com/questions-638/12-08-2015-release-flash-player-20-709468)

- **R6** — [Adobe FP 21 release](https://community.adobe.com/questions-638/3-10-2016-release-flash-player-21-710479)

- **R7** — [Adobe FP 22 release](https://community.adobe.com/questions-638/6-16-2016-release-flash-player-22-711470)

- **R8** — [Adobe FP 24 release](https://community.adobe.com/questions-638/12-13-2016-release-flash-player-24-712842)

- **R9** — [Adobe FP 26 release](https://community.adobe.com/questions-638/6-13-2017-release-flash-player-26-714201)

- **R10** — [Adobe FP 27 release](https://community.adobe.com/questions-638/9-12-2017-release-flash-player-27-714768)

- **S14** — [Adobe API: Mutex FP11.5](https://docs.ruffle.rs/en_US/FlashPlatform/reference/actionscript/3/flash/concurrent/Mutex.html)

- **S15** — [Adobe API: ByteArray FP11.5 shareable and atomics](https://docs.ruffle.rs/en_US/FlashPlatform/reference/actionscript/3/flash/utils/ByteArray.html)

- **S16** — [Adobe API: Context3D; instancing marked AIR20](https://docs.ruffle.rs/en_US/FlashPlatform/reference/actionscript/3/flash/display3D/Context3D.html)

- **S17** — [Adobe API: Condition FP11.5](https://docs.ruffle.rs/en_US/FlashPlatform/reference/actionscript/3/flash/concurrent/Condition.html)

- **R11** — [Adobe FP 25 release](https://community.adobe.com/questions-638/3-14-2017-release-flash-player-25-713585)

- **R12** — [Adobe FP 28 release](https://community.adobe.com/questions-638/12-12-2017-release-flash-player-28-715280)

- **S13** — [Ruffle tag code implementation index](https://github.com/ruffle-rs/ruffle/blob/master/swf/src/tag_code.rs)

Historical official Adobe release notes are partially retired; references R1–R12 are surviving release announcements, not a complete archive. S3 is a mirrored reference; S11/S13 are implementation/secondary references, not normative specifications. Use S6 to locate earlier specification editions.
