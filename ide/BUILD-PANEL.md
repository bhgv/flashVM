[Explicit binary/debug export — Ctrl+F7 / Ctrl+Shift+F7](ARTIFACT-EXPORT.md)

In the AS3 desktop, **Build** and **Compile** check a bound MovieClip or
frame script with the compiler for its language. **Run** applies the checked
script and starts the containing scene or clip. The editor highlights the
error range and shows a wrapped message above or below it. **Esc** hides
the message. **F8** or **Error** brings it back. The build log retains the
full message. [MovieClip scripts](MOVIECLIP-AUTHORING.md)

# Build panel on Dis — v0.1905

In the paired desktop, **Build → Build** compiles the current source and opens
the first located error. The editor highlights the reported range, or the line
if the compiler supplies only a line number, and shows the message inside the
window. **Error** revisits the location and **Log** shows the build output.
Includes are compiled from the workspace. If an open include buffer differs
from the file, the build log holds the error and the editor keeps its selection.
**Term** opens the interactive Inferno shell. [Paired desktop controls](DESKTOP-PAIRED.md#build-debug-and-terminal)

The graphical editor builds its current document with **F7** and selects its
last source diagnostic with **F8**. Application policy executes in Limbo/Dis;
FlashVM renders the channel view. For Limbo, `$Fircompiler` runs the packaged
Coco/R compiler and NC64 linker on the exact editor snapshot.

Save the document with an explicit lower-case suffix first:

| Suffix | Language | Output retained in memory |
| --- | --- | --- |
| `.b` | Coco/R Limbo with the editor source path | Dis and `.sbl` |
| `.as`, `.as2` | bounded Coco/R AS2 | SWF 8 |
| `.as1` | bounded Coco/R AS1 | SWF 8 |
| `.as3` | bounded Coco/R AS3 | SWF 8 |

F7 requests optimization. In the standalone graphical editor the read-only inspector
shows the compiler status. `Build status=0 stage=0` means an admitted successful build.
A source failure reports status 5 and native stage 2 with its diagnostic. Escape
returns to source. F8 may be pressed while output is visible; it selects the
original diagnostic using UTF-8 byte-to-character conversion in the document
owner. Source edits invalidate old diagnostic selection and artifact access.
Unknown suffixes ask for Save As; an OFF build reports the unavailable capability.
AS1, AS2 and AS3 use the bounded source frontends. AS3 targets the project's
FIR/SWF 8 route.

## Portable library contract

`Idebuildpanel` is a reusable ordinary Dis channel service. `start` borrows the
actual editor document endpoint and loaded `Idecore`, `Ideworkspace` and
`Idecompiler` implementations. It creates and owns a private workspace and worker;
missing native compilation returns nil after shutting down its private owner.
The graphical editor keeps working when that capability is absent.

Each non-nil reply endpoint must be consumed exactly once. Requests carry a
nonnegative ID and an exact editor revision. Build additionally carries explicit
language, target, optimization and the logical source path. An empty path
selects the bounded in-memory Limbo profile. Invalid requests preserve results.
There is no request cancellation or idempotency guarantee.

Build captures the actual editor snapshot, opens a private workspace source,
compiles through the existing worker, and rechecks the actual editor revision
before retaining output. Every temporary document closes after the job. A
concurrent edit rejects even a successful native result with Conflict. The last
successful artifact survives a later failed build of the same revision; its
returned language/target remain those of that successful build. A newer document
revision cannot fetch those old bytes.

Artifact returns independent binary and debug arrays, with the suggested
`debugext` extension. Ordinary replies contain metadata.
Diagnostic resolves only the latest current
source span through `Idecore.Utf8Span`, with no source/history/saved-state changes.
The editor applies the resulting character selection through `Ideinput.select`.
Shutdown acknowledges private worker/workspace retirement before becoming
terminal. It never shuts down the borrowed editor document. All graphical exit
paths retire the panel before the editor and native channel registration.

## Verification and limits

`buildpanel_test.b` tests all three targets, independent array copies, invalid
options, failure preserving prior success metadata, original Unicode spans,
revision invalidation and a deterministic competing edit after native compilation.
The latter uses ordinary document channels, without timers or production hooks.
`test_graphical_build.py` drives the actual editor bytecode and FlashVM renderer
in both dispatch modes: five suffix choices, F7, F8, stale diagnostics, unchanged
source/saved state, unknown suffix and absence of automatically published files.
The installed SDK runs the panel acceptance again after relocation.

The requesting panel waits for the build. Other Dis residents can continue.
The graphical panel shows a bounded
256-character diagnostic, while the service retains its full plain text. Only the
latest attempt's selectable diagnostic and last successful artifact are retained.
The panel retains artifacts in memory for explicit export. Run/Debug controls
and live debugger attachment are separate work. Replay rendering covers
synthetic input.

See the adjacent `COMPILER-SERVICE.md`, `WORKSPACE.md` and `SYNC.md` contracts in
the source documentation or installed SDK for compiler and synchronization details.

[Service](COMPILER-SERVICE.md) · [Workspace](WORKSPACE.md) · [Sync](../disVM/SYNC.md) · [Interface](dis/bridge/idebuildpanel.m) · [Source](dis/bridge/idebuildpanel.b) · [Tutorial](dis/examples/build-panel/README.md)
