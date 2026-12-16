# Native AS3 inheritance and SWC resources

[Русский](README.ru.md) · [Compiler service](../../../COMPILER-SERVICE.md#as3-projects)

[SceneBase](../../../../flashVM/tests/fixtures/avm2/project/inheritance/SceneBase.as3)
provides fields, a virtual price method and a frame callback.
[ScenePrices](../../../../flashVM/tests/fixtures/avm2/project/inheritance/ScenePrices.as3)
overrides the price and delegates to a package function linked with Flex.
[InheritedDocument](../../../../flashVM/tests/fixtures/avm2/project/inheritance/InheritedDocument.as3)
uses those members and an embedded sprite. The authored plan uses character
IDs also present in the SWC. The rendered pixel check verifies the remapped
bitmap fill and sprite placement.

Build the [compiler host](../../../COMPILER-SERVICE.md#build-and-package)
and the [price and art archives](../../../../flashVM/tests/fixtures/avm2/README.md#native-inheritance-and-embedded-flex-art).
Build [StaticCell.swc](../../../../lib/styxrpc/tests/flashvm/fixtures/avm2/README.md#build-and-run)
with `build-static-cell.sh OUTPUT_DIR --swc`. From the repository root, pass the
runtime executable, the fixture directory, the archive paths and a new output
directory to the runner. Keep `RuleScore.swc` beside `Tile.swc` or pass its
path with `--rules`. This example uses the default build tree and archives
in `out/test`.

```sh
python3 disVM/runtime/test_as3_inheritance.py build/workspace/disvm-runtime/disvm \
  flashVM/tests/fixtures/avm2/project out/test/StatefulLibrary.swc \
  out/test/Tile.swc out/test/StaticCell.swc out/test/inheritance
```

[main.b](main.b) opens each entry on the workspace owner and calls the normal
Build worker at that revision. It expects source diagnostics for missing,
cyclic and final bases, bad overrides and invalid timeline calls. Success
exports release, debug, labeled, eager-script and StyxRPC films. The Python
runner verifies the copied source map and the asset IDs. Use `--no-jit`
to run the DisVM build worker in the interpreter.

`EventDocument.swf` and `EventDocument-debug.swf` build subclasses of `Event`,
`EventDispatcher` and `ProgressEvent`. The playback trace checks that the
virtual `clone()` retains the authored field on redispatch. It also checks
listener cancellation and an overridden Player 9 `uint` accessor. The worker
rejects an incorrect `clone()` result type and a missing Event type argument.
[EventDocument.as3](../../../../flashVM/tests/fixtures/avm2/project/inheritance/EventDocument.as3)

`Constructors.swf` also verifies inherited Number constructor arguments.
The document forwards two values to its MovieClip base. Flex creates
[Score](../../../../flashVM/tests/fixtures/avm2/project/inheritance/Score.as3)
from the linked domain by class name. Flex calls `Number` and `void` methods
through [IScore](../../../../flashVM/tests/fixtures/avm2/project/inheritance/IScore.as3)
and its parent interface. It writes through the base setter and reads
through the overriding getter. The parent interface's reading method has
optional `Boolean` and `String` parameters.
Pass `--playback` with the built `flashvm_tests_avm2_scalar_build` executable
to the Python runner to check the constructor, inheritance, labeled scene and
standalone art traces in both engines. The constructor films print `71`.
The Flex call to `getDefinitionByName` starts the lazy class.
The art fixture checks a relocated bitmap, a glyph and interior and exterior
pixels of two bitmap-backed morphs at different placement ratios. It also checks
the linked SimpleButton type, enabled flag and idle pixel.

The [playback test](../../../../flashVM/tests/avm2_native_document.cpp) with
`--inherited-scene` checks the trace, pixels and playhead of the three document variants.
Expect `22`, followed by the
frame count and `53` from the frame callback in the labeled film.
The [source test](../../../../flashVM/tests/avm2_source_debug.cpp) takes
`--inheritance`, the debug film and its source index. It stops first in the
base constructor, then at the override breakpoint and finally in the package
function. The Python runner accepts the same test binary with `--debugger`.
Use `InheritedCells.swf` for the
[paired socket/TCP test](../../../../lib/styxrpc/tests/flashvm/avm2_cells.py).
Delete the generated output directory to repeat a run.

## Binary superclass chains

Run [build-swc-bases.sh](../../../../flashVM/tests/fixtures/avm2/build-swc-bases.sh)
with the same Flex and Player 9 setup and the `out/test` directory. Add
`--binary-bases out/test` to the Python command to compile
[BinaryDocument](../../../../flashVM/tests/fixtures/avm2/project/inheritance/BinaryDocument.as3)
against two binary archives. The source constructor forwards an argument
through both bases. Its calls exercise a public getter, setter, inherited
final method and override with an optional argument. With `--playback`,
both builds print `8`, `41`, `21` and `11` in both engines. The source
class implements `IBinaryScore`, which extends `IBinaryReading` across
the two archives. The binary base calls the override and getter through
those types and prints `31` and `10`.

The derived class then updates an inherited protected field and invokes a
protected override. The binary base invokes that override through its own
namespace. The calls print `15` and `14`, respectively.

The worker reports missing class and interface ancestors, wrong constructor
arity, invalid final overrides and an incomplete interface implementation
before publishing SWF. The debug index contains the source document. The
compiler reads public and protected instance signatures from SWC chains
ending in a supported player class. Protected names cannot fulfil public
interface contracts.

The same build script emits `SourceBacked.swc` with its base class external.
The test mounts a source tree containing the base and builds a new source
subclass across the binary class. Its trace is `10` in Build and Debug.
The index contains the discovered base. A cycle through the binary class is
diagnosed before publication. The test also resolves a transitive package
function by its `.as` extension, verifies editor snapshot precedence and
rejects an override of a source method declared `final`.
[Workspace source lookup](../../../compileproject.md)
