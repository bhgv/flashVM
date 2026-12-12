# SWF 9 container coverage

[Русский](AVM2_SWF9_TAGS.ru.md) · [Completion plan](SWF9_COMPLETION.md)

The SWF 9 reader accepts uncompressed FWS and zlib-compressed CWS.
`FileAttributes.ActionScript3` selects the AVM2 path. SWF 9 files with AVM1
use the native timeline and the shared [SWF 1–8 compatibility profile](SWF8_ROADMAP.md).
The table follows the [AVM2 tag admission code](../src/swf/avm2_profile.cpp).
Admitting a tag and rendering its content have separate requirements.

| Tags in the AVM2 profile | Behaviour and verification |
| --- | --- |
| `FileAttributes` (69), `DoABC` (82), legacy bare ABC (72), `SymbolClass` (76) | The first tag selects AS3, each ABC block has version 46.16, and an ABC block can defer script initialization. Symbol 0 binds the document and a positive ID binds a defined sprite. [Header, ordering and verifier tests](../tests/avm2_abc.cpp) · [Linked sprites](../tests/avm2_linked_symbols.cpp) |
| `End` (0), `ShowFrame` (1), `SetBackgroundColor` (9), `FrameLabel` (43), `DefineSceneAndFrameLabelData` (86) | Root frame progression, labels, background and scenes. The importer validates root frame ranges and tag boundaries. [Scenes and source fixtures](AVM2_SCENES_EVENTS.md) |
| `PlaceObject` (4), `RemoveObject` (5), `PlaceObject2` (26), `RemoveObject2` (28), `DefineSprite` (39), `PlaceObject3` (70) | Native depths, transforms, mask ranges and nested timelines. A sprite's nested stream admits frame, label, placement and removal controls plus its End. Any placement with ClipActions is rejected. [Authored placement test](../tests/avm2_input.cpp) · [Native scene controls](SWF_SCENE_CONTROLS.md) |
| `DefineShape` through `DefineShape4` (2, 22, 32, 83), `DefineMorphShape`, `DefineMorphShape2` (46, 84) | Shared vector and morph importer. Rendering features depend on the raster profile. [Graphics tests from AS3](../tests/fixtures/avm2/README.md#build-graphics-tests) · [Native morph fixtures](../tests/swf_morph.cpp) |
| `DefineBits`, `JPEGTables`, `DefineBitsJPEG2`, `DefineBitsJPEG3`, `DefineBitsLossless`, `DefineBitsLossless2` (6, 8, 21, 35, 20, 36) | Shared bitmap importer. JPEG requires the corresponding codec. Indexed and direct-color lossless data use zlib. [Authored bitmap fill](../tests/avm2_authored_bitmap.cpp) · [Bitmap decoder](../src/swf/bitmap.cpp) |
| `DefineFont`, `DefineFontInfo`, `DefineFont2`, `DefineFontInfo2`, `DefineFont3`, `DefineFontAlignZones` (10, 13, 48, 62, 75, 73); `DefineText`, `DefineText2`, `DefineEditText`, `CSMTextSettings` (11, 33, 37, 74) | Shared embedded text and font importer. Glyph painting, layout and editing limits depend on build and font availability. The profile admits hint and smoothing metadata. [Authored text and limits](SWF_AUTHORED_TEXT.md) · [AS3 text](AVM2_TEXT_REFLECTION.md) |
| `Protect`, `ProductInfo`, `DebugID`, `EnableDebugger2`, `ScriptLimits`, `Metadata` (24, 41, 63, 64, 65, 77) | Admitted metadata. The document reader validates recognized fields. Source debugging requires its own setup. [Metadata contract](SWF_DOCUMENT_METADATA.md) |
| Audio, video, authored buttons, scaling grids, tab order, asset import/export and other unlisted tags | Outside the current AVM2 profile. Extend admission together with native lifetime and playback tests. Some of these are available for AVM1. [Native compatibility](SWF8_ROADMAP.md) · [Display and asset milestone](SWF9_COMPLETION.md) |

ABC checks and Player 9 APIs have their own coverage in the
[AVM2 roadmap](AVM2_ROADMAP.md). For byte layouts see the
[SWF File Format Specification](https://open-flash.github.io/mirrors/swf-spec-19.pdf).
