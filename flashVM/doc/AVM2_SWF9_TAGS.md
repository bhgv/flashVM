# SWF 9 container coverage

[SWF 10–24 continuation: progress](SWF13_3D_PROGRESS.md)

[Русский](AVM2_SWF9_TAGS.ru.md) · [Completion plan](SWF9_COMPLETION.md)

The SWF 9 reader accepts uncompressed FWS and zlib-compressed CWS.
`FileAttributes.ActionScript3` selects the AVM2 path. SWF 9 files with AVM1
use the native timeline and the shared [SWF 1–8 compatibility profile](SWF8_ROADMAP.md).
The table follows the [AVM2 tag admission code](../src/swf/avm2_profile.cpp).
Admitting a tag and rendering its content have separate requirements.

| Tags in the AVM2 profile | Behaviour and verification |
| --- | --- |
| `FileAttributes` (69), `DoABC` (82), legacy bare ABC (72), `SymbolClass` (76) | The first tag selects AS3. ABC has version 46.16 and can defer script initialization. Symbol 0 binds the document. A positive ID binds a defined sprite, DefineButton/2 or DefineFont2/3. [Header, ordering and verifier tests](../tests/avm2_abc.cpp) · [Linked sprites](../tests/avm2_linked_symbols.cpp) · [Linked buttons](../tests/avm2_button.cpp) · [Linked fonts](AVM2_TEXT_REFLECTION.md#embedded-font) |
| `End` (0), `ShowFrame` (1), `SetBackgroundColor` (9), `FrameLabel` (43), `DefineSceneAndFrameLabelData` (86) | Root frame progression, labels, background and scenes. The importer validates root frame ranges and tag boundaries. [Scenes and source fixtures](AVM2_SCENES_EVENTS.md) |
| `PlaceObject` (4), `RemoveObject` (5), `PlaceObject2` (26), `RemoveObject2` (28), `DefineSprite` (39), `PlaceObject3` (70) | Native depths, transforms, mask ranges and nested timelines. AVM2 accepts placement and removal at depth zero. A zero-frame sprite with only a header can bind an AS3 class and presents a blank frame on instantiation. The supported AVM2 placement flags exclude ClipActions. [Authored placement test](../tests/avm2_input.cpp) · [External constructor trace](SWF9_COMPLETION.md#timeline-benchmark-and-external-corpus) |
| `DefineShape` through `DefineShape4` (2, 22, 32, 83), `DefineMorphShape`, `DefineMorphShape2` (46, 84) | Shared vector and morph importer. Rendering features depend on the raster profile. [Graphics tests from AS3](../tests/fixtures/avm2/README.md#build-graphics-tests) · [Native morph fixtures](../tests/swf_morph.cpp) |
| `DefineBits`, `JPEGTables`, `DefineBitsJPEG2`, `DefineBitsJPEG3`, `DefineBitsLossless`, `DefineBitsLossless2` (6, 8, 21, 35, 20, 36) | Shared bitmap importer. JPEG requires the corresponding codec. Indexed and direct-color lossless data use zlib. [Authored bitmap fill](../tests/avm2_authored_bitmap.cpp) · [Bitmap decoder](../src/swf/bitmap.cpp) |
| `DefineFont`, `DefineFontInfo`, `DefineFont2`, `DefineFontInfo2`, `DefineFont3`, `DefineFontAlignZones`, `DefineFontName` (10, 13, 48, 62, 75, 73, 88). `DefineText`, `DefineText2`, `DefineEditText`, `CSMTextSettings` (11, 33, 37, 74) | Shared embedded text and font importer. The profile admits hint and smoothing metadata and validates the full name and copyright record emitted by Flex. Glyph painting, layout and editing depend on the build and fonts. [Authored text and limits](SWF_AUTHORED_TEXT.md) · [AS3 text](AVM2_TEXT_REFLECTION.md) |
| `Protect`, `ProductInfo`, `DebugID`, `EnableDebugger2`, `ScriptLimits`, `Metadata` (24, 41, 63, 64, 65, 77) | Admitted metadata. The document reader validates recognized fields. Source debugging requires its own setup. [Metadata contract](SWF_DOCUMENT_METADATA.md) |
| `DefineButtonSound` (17) | Root association for an authored DefineButton2. Stage input delivers transition sound and uses the existing PCM event path. [PCM and input test](../tests/swf_button_sound.cpp) |
| `DefineSound` (14), `StartSound` (15), `SoundStreamHead` (18), `SoundStreamBlock` (19), `SoundStreamHead2` (45) | Native timeline audio. The test verifies PCM start, stop and mixed samples. Authored streams use the existing root stream path and codec requirements. [Media test](../tests/avm2_media.cpp) · [Stream format](SWF_STREAM_SOUND.md) |
| `DefineVideoStream` (60), `VideoFrame` (61) | Native embedded video importer. The test verifies the decoded ScreenVideo pixels. Other codecs depend on the video build options. [Media test](../tests/avm2_media.cpp) · [Video coverage](AVM1_VIDEO.md) |
| `SetTabIndex` (66), `DefineScalingGrid` (78) | Admitted through the native timeline and resource profile. The native Tab walker uses authored and script indices. [Focus events](AVM2_SCENES_EVENTS.md#mouse-and-keyboard) |
| `DefineButton` (7), `DefineButtonCxform` (23), `DefineButton2` (34) | Actionless authored SimpleButton with live Up, Over, Down and HitTest states. Legacy RGB transforms apply to the visual records. Stage input checks masks and enabled state. AS3 can replace states and bind a SimpleButton subclass through SymbolClass. [Button playback test](../tests/avm2_button.cpp) · [AS3 state properties](avm2-display/SimpleButton.md) |
| `ImportAssets2` (71), `ExportAssets` (56) | Import or re-export visual symbols and embedded faces from the shared SWF dictionary. `SymbolClass` binds imported sprite, button or font IDs to classes in the importing movie. Visual instances retain the original artwork and play independently. External libraries supply the dictionary with their AVM2 scripts inactive. The importer rejects libraries with AVM1 actions. [Shared libraries](SWF_IMPORT_ASSETS.md) · [Native playback test](../tests/swf_import_assets.cpp) |
| Buttons with AVM1 actions, linked sound by class name and other unlisted tags | Outside the current AVM2 profile. Extend admission together with playback and lifetime tests. [Native compatibility](SWF8_ROADMAP.md) · [Completion plan](SWF9_COMPLETION.md) |

ABC checks and Player 9 APIs have their own coverage in the
[AVM2 roadmap](AVM2_ROADMAP.md). For byte layouts see the
[SWF File Format Specification](https://open-flash.github.io/mirrors/swf-spec-19.pdf).

The [ABC debugger](AVM2_SOURCE_DEBUG.md) verifies source records in DoABC in both engines.
The [Loader memory tests](AVM2_SWF_LOADER.md) cover FWS, CWS and the bitmap codec profile.
The [Loader stream tests](../tests/avm2_loader_stream.cpp) cover the same SWF
profile after incremental VFS input in the interpreter and JIT. Shared-domain
package lookup is checked with a SWF linked against an external compile-time
SWC and played after a different SWF provides the exported function.
[Domain fixture and build](../tests/fixtures/avm2/build-loader-bytes.sh)
