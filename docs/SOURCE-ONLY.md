# Source-only builds

[Русский](SOURCE-ONLY.ru.md) · [Workspace build](../BUILDING.md) · [FlashVM](../flashVM/README.md)

Do not add SWF, Dis, ABC, SWC, executables, APKs, archives or generated binary
assets to Git or GitHub. Do not commit generated C headers containing complete
compiled movies or fonts. Build results belong in ignored build/output
directories; GitHub Actions executes tests but does not publish artifacts.
Install the local index guard once:

```sh
git config core.hooksPath tools/git-hooks
python3 tools/check_source_only.py
```

The check reads staged Git objects, not arbitrary working-tree files; it rejects
forced additions, binary signatures and known generated payload headers.
Long first-party C byte arrays with SWF, OpenType CFF or ELF signatures or
explicit generator marks are also rejected. Small handwritten protocol
literals and upstream source tables are retained. This heuristic does not
prove the absence of arbitrary obfuscation; review provenance and readability.
Run its self-test with `python3 tools/test_source_only.py`.
`tools/source-only-legacy.tsv` is a closed inventory of unchanged original
third-party documentation/license resources, old screenshots and a historical
serialized format oracle, plus non-UTF8 source text. These are not generated
SWF or executable outputs. Do not extend the inventory without the user's
approval. Previous Git history is not rewritten.

## Build the executable examples and resources

| Source | Output and command |
|---|---|
| [AVM1 player examples](../flashVM/examples/README.md) | `cmake --build build/vm --target fvm_player_movies` (when configured with examples/tests or desktop). Output: `build/vm/generated-player/`. Direct: `python3 flashVM/scripts/build_player_movies.py --output build/player --ffmpeg ffmpeg`. FFmpeg is optional for ADPCM. |
| [AVM2 document regression movies](../flashVM/tests/fixtures/avm2/README.md) | Apache Flex 4.16.1 and Player 9 `playerglobal.swc` configured with `FLEX_HOME` / `PLAYERGLOBAL_HOME` (or CMake `FVM_SWF9_MXMLC`). `cmake --build build/vm --target fvm_document_movies`. Output: `build/vm/generated-avm2/`. If not installed, those named independent compiler tests are marked disabled, not passed. |
| [AS3 standalone widgets](../ide/widgets/README.md) | `python3 ide/widgets/build.py --output build/widgets`. The desktop IDE build also builds all six. The Linux chooser itself is compiled to a build-local SWF/C include. Java and the pinned ASC toolchain are build-time dependencies only. Set `FVM_RUFFLE_ASC_ROOT` to an existing checkout to avoid network access; otherwise the pinned sparse checkout is reused from the external user cache. |
| [Numeric AS2 first steps](../examples/firststeps/README.md) | `bash examples/firststeps/build.sh` (full AS2→FIR→SWO→SWF toolchain); VM-only packages use the small source compiler `examples/firststeps/build-demo.py`, limited to integer trace expressions. It is not a full AS2 compiler. |
| [Synthetic video](../examples/firststeps/video/README.md) | `bash examples/firststeps/video/build.sh build/video` (FFmpeg). |
| [Paired terminal](../ide/examples/paired-terminal/README.md) | Its existing `build.sh` compiles both terminal.as and terminal.b using the project's tools into the requested output directory. The DesktopIDE profile builds the pair automatically. |
| [CellMovie](../lib/styxrpc/tests/flashvm/fixtures/avm2/README.md) | `FLEX_HOME=/sdk/flex sh lib/styxrpc/tests/flashvm/fixtures/avm2/build-cell.sh build/cells`. Automatically built for configured StyxRPC interface tests with Flex; otherwise supply the source-built file or tests are disabled. |
| [Test fonts](../flashVM/tests/fixtures/README.md) | `python3 flashVM/scripts/generate_test_font.py --output build/fonts` (Python fontTools). The VM test build generates the TTF faces and [CFF](../flashVM/tests/fixtures/avm2/font4/build_face.py) with their includes under generated-fonts; production VM library builds do not need fontTools. |
| [ClipActions input probes](../flashVM/frontend/tests/build_clip_movies.py) | `cmake --build build/vm --target fvm_frontend_clip_movies` with desktop and tests enabled. Two headers in frontend/generated; the recipes assemble SWF8 from event records and AVM1 operations. Direct: `python3 flashVM/frontend/tests/build_clip_movies.py --output build/clip-fixtures`. |
| [IDE font](../ide/assets/fonts/README.md) | `python3 ide/assets/fonts/prepare.py build/fonts/default.ttf`. The original OFL font is not a project build product or source. Its exact upstream commit and SHA-256 are pinned; download once to the user's cache or provide the verified local TTF via `FVM_NOTO_FONT`. Font is bundled only in local installation. |
| [Linker samples](../linker/examples/README.md) | `python3 linker/examples/build-assets.py build/linker-assets` (Pillow); generates the original synthetic JPEG and 440 Hz PCM WAV. Linker tests call this recipe in a temporary directory. |

No Java, Flex, Python or fontTools dependency is added to the deployed VM
runtime. These are build/test tools; the core library can still be built without
the test/desktop-example profiles.
