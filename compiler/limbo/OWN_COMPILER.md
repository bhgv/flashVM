# Our Limbo compiler: priority and interface contract

[Русский](OWN_COMPILER.ru.md) · [Syntax/API](frontend/README.md) ·
[Dis/SWF external modules](examples/external-modules/README.md) ·
[Source debug](../../fir/v1/doc/SOURCE_DEBUG.md)

Our C99/Coco/R frontend serves the native module compiler. The FIR pipeline
compiles its own set of executable expressions.
The owner's C and Limbo compiler versions under tools/limbo-bootstrap/upstream
are reference/bootstrap sources, especially stubs.b and sbl.b. They are not
renamed and advertised as our completed compiler. Their upstream is
https://github.com/bhgv/Inferno-OS-bhgv, experiment, pinned in the tools manifest.

## Current executable steps

- The broader Coco/R grammar produces an owned concrete syntax tree and explicit
  `.m` declaration catalog with source spans. This is separate from semantic lowering.
- `limbo_bindings` consumes that catalog and emits C99/Python external scaffolds,
  external AS module adapters, AS proxies for Dis modules, or neutral JSON descriptors.
  The SAME `.m` header describes either a Dis or a non-Dis implementation and AS callers.
- The numeric Limbo→FIR adapter compiles lexical integer examples. `fir1_source -g`
  emits FIRDBG1 with the exact source snapshot, pre-optimization SSA origins,
  variable bindings and lexical scope events. It is not a final Dis/SWF PC map.
- [`limbo_dis`](dis/limbo_dis.md) compiles modules from the same Coco/R tree
  to NC64 Dis with typed imports and exports, verified frame and array layouts,
  and final-PC `.sbl` maps. The native workspace uses this path for
  `desktop-paired`, `idetabview`, `idethumbnails` and `idevectorlabels`, as well as
  `console-check`, `idedeskclip`, `idedocking`, `idepick`, `iderails` and `idetoolpalette`.
- The local bootstrap still compiles `desktop-ide`, the other larger Limbo
  modules and the native headers beyond the scalar C interface generator.
  The migration requires executable lowering for the remaining constructs,
  including tagged `pick` ADTs, `alt`, and exception handlers.

## Required direction

1. Keep all new source parsers on Coco/R, with readable attributed grammars.
2. Add full semantic/type/module resolution and target-correct layouts to our Limbo,
   using both upstream versions as references. The Limbo version is important for
   eventual self-hosted portable tooling, not just the C bootstrap.
3. Preserve/relocate debug origins through FIR optimization, object emission/linking
   and Dis/SWF/JIT publication; expose functions, lexical variables and source maps.
4. Generate external modules from `.m` for C and AS as first-class targets, with other
   languages possible through the descriptor. Generate AS callers of Dis from the
   same header. Check real signatures and marshal values/capabilities, not private frames.
5. Execute Limbo/Dis and AS/SWF complementarily with separate ownership, scheduling
   and heaps connected by checked typed channels/modules. Possible later unification
   must be designed and verified explicitly; no merged container is claimed here.

The AS bindings generate adapters and a transport contract. The native C
generator emits checked signatures and frame layouts for its scalar profile.
Complex native interfaces, the remaining executable Limbo constructs and
full AS lowering still need implementation.

[Structured function signatures / Структурированные сигнатуры](frontend/SIGNATURES.md)
