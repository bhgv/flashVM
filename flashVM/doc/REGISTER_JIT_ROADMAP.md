# FlashVM register JIT roadmap

[Русский](REGISTER_JIT_ROADMAP.ru.md) · [AVM2 roadmap](AVM2_ROADMAP.md) · [Execution modes](EXECUTION_MODES.md) · [Background GC](GC_BACKGROUND.md)

The goal is to execute hot AVM2 methods as machine code. The compiler models
ABC's operand stack during verification and lowering. A native region uses
virtual registers allocated to machine registers and spill cells. At a VM
helper call, debugger stop or region exit, the VM frame describes the state
at the corresponding bytecode instruction. The longer-term goal is to
compile a whole method through the VM dispatcher, including typed calls
and entries into ordinary handlers for dynamic operations.

The implementation order is **x64 → ARM64 → ARM32 → x86 → RISC‑V 64 → RISC‑V 32**.
Record acceptance and benchmark results separately for each port.

## Baseline at v0.2928

The register emitter runs on Linux x86‑64. In that configuration `--jit`
uses it for eligible AVM2 regions. `--legacy-jit` selects the original JIT
and `--no-jit` selects the interpreter. Ordinary dispatch executes code beyond
register regions and handles failed entry guards. [Build guard](../src/avm2/register_jit/register_loop.hpp) ·
[Player options](../src/styxrpc/player_main.c)

| Working on x64 | Implementation |
| --- | --- |
| Int32 and Number loops with branches, straight-line regions, selected conversions and Math calls | [Lowering](../src/avm2/register_jit/register_loop_compile.cpp) · [Mixed emitter](../src/avm2/register_jit/register_number_x64.cpp) |
| Guarded instance fields and selected inlined methods, plus numeric container, Dictionary and ASCII string paths | [Fields and calls](../src/avm2/register_jit/register_objects.cpp) · [Containers and strings](AVM2_ROADMAP.md#numeric-loops-in-the-register-jit) |
| Allocation of Int32 to GPRs and Number to XMM, with memory spill cells under register pressure. A transfer buffer carries scalars at entry and exit | [Allocation](../src/avm2/register_jit/register_x64.cpp) · [Transfer buffer and exit](../src/avm2/register_jit/register_loop_runtime.cpp) |
| Budget checks, pause, step and cancellation, plus ordinary dispatch for breakpoints inside a region | [Checkpoints](../src/avm2/register_jit/register_checkpoint.cpp) · [Stop tests](../tests/avm2_register_checkpoints.cpp) |

The original machine-block emitters have sources for [ARM64](../src/jit/arm64.cpp),
[ARM32](../src/jit/arm.cpp), [x86](../src/jit/x86.cpp) and
[RISC‑V](../src/jit/riscv.cpp). These architectures still need register IR
emitters for AVM2 and acceptance of their native execution paths.

## 1. Complete x64

1. **Isolate the Int32 slowdown.** Record emitted bytes, code size, hot loop
   placement, and register-to-memory transfers. Compare repeated runs of the
   same binary before varying one emission decision at a time. In v0.2928
   both Int32 medians rose, while Number under register pressure went from
   0.466 to 0.454 ms. The register JIT tab median rose from 6.638 to 7.706 ms.
   [Scalar series](AVM2_ROADMAP.md#mixed-word-and-number-operands-on-x64) ·
   [Tab replay](../../ide/as3/MEASURE.md#background-disposal-of-string-index-entries-and-gc-snapshots)
2. **Grow regions inside hot methods.** Start with several basic blocks in
   one method. Merge live values in virtual registers at joins and reuse
   allocations across blocks. Connect numeric operations to guarded field and
   index accesses. For each extension, measure the share of guest work executed
   by register code and the cost of entry, spills, frame synchronization and VM calls.
3. **Make exits precise.** Record the ABC position and live frame values for
   every guard. Before a side effect, ordinary dispatch can retry its original
   instruction. After a store or call, resume at the exact next position. Check
   exceptions, guest work, pause, breakpoints and cancellation after partial execution.

**x64 acceptance.** Require actual native register entry in the targeted tests,
compare all three modes on the same SWFs and rerun the long series. New coverage
requires native execution and matching VM state at exit. Check reproducible
slowdowns on hot workloads separately from benchmark variance.

## 2. Establish the shared porting contract

- Separate verified ABC lowering, control flow, value types and exit descriptions
  from machine registers, ABI and instruction encoding. Share allocation rules
  where applicable. Represent host pointer width, Int32 width and Number independently.
- Define the interface between dispatch and a machine region. Verify register
  preservation, frame alignment, guest work, resume positions and exactly-once
  effects across that interface.
- Use the platform's executable code publisher and check instruction visibility
  after page permission changes. A port passes acceptance by executing machine
  code on its target architecture. Cross-builds and emulation give preliminary
  results. Measure time on the target device.

## 3. Port the register emitters in order

| Stage | First machine region | Coverage before moving to the next architecture |
| --- | --- | --- |
| **ARM64 / AArch64** | Linux AArch64, Int32, local registers, comparison and branch | Number FP registers, spills, index guards, calls and exit frame synchronization |
| **ARM32** | Linux ARMv7, A32 Int32 operations and basic branches | Verify 32-bit pointers, alignment and the ABI profile. Enable Number after checking the available FP features and calling convention |
| **x86 / IA‑32** | 32-bit Linux, Int32 with fewer GPRs and spills | Verify register preservation and ABI. Check SSE2, conversions and FP mode for the first Number path |
| **RISC‑V 64 / RV64** | Linux RV64, Int32 and conditional branches | Check sign extension of 32-bit results, branch ranges and constant loads. Accept Number on a verified hardware double-precision FP profile |
| **RISC‑V 32 / RV32** | Int32 and branches on the selected Linux RV32 profile | Verify pointer and work counter widths, spills, ABI and the chosen Number profile |

For each port, compare a straight-line region and a loop with the interpreter
first. Cover branches, Int32 overflow, NaN, signed zero, register pressure
and failed entry guards next. Then verify calls, debugger stops, precise resumption and GC. Add a
test that requires machine entry into the register region on that architecture.

## 4. Compile whole hot methods as coverage grows

Extend numeric regions to the method's full control-flow graph. Cover parameters
and locals, branches and loops, typed properties and calls, then dynamic
operations and exception handlers. Compile stable types to native code and
route dynamic operations through ordinary VM handlers with precise state maps.
Trigger compilation within the VM on entry or through hotness counters. Keep
code cache limits and invalidation compatible with the debugger.

Whole-method acceptance covers calls and returns, exceptions before and after
side effects, matching output and VM state, source breakpoints and precise
stepping. Measure cold execution with compilation separately from warm calls.

## GC and latency as the JIT expands

Today numeric values can reside in machine registers and retained references
are visible to GC through the owner's frame. Before allowing mutable references
to remain live exclusively in machine registers, record their locations at
safepoints. Publish references when handing control to GC or ordinary handlers.
Apply write barriers to managed stores, including machine writes to fields and
containers.

In parallel, move liveness checks and reclamation through the GC candidate queue.
Check reachability again after newly published links and finalizers when required
before reclaiming memory. The owner should publish changes and apply ready
results without a heap walk or a wait for GC. A regular acceptance can still
validate liveness and compact tables on the owner today. [Current protocol](GC_BACKGROUND.md)

Measure JIT, owner GC, input handling before capture, rasterization and
presentation separately. In v0.2928 a 265.933 ms tab click spent at least 238 ms
before pane capture. The log recorded zero owner acceptances during that interval.
[Measurement](../../ide/as3/MEASURE.md#background-disposal-of-string-index-entries-and-gc-snapshots)

## Acceptance and reporting

From the FlashVM component directory on Linux x86‑64, use an existing `build`
directory configured with JIT, tests and [`FVM_EXPERIMENTAL_AVM2_REGISTER_LOOPS`](../CMakeLists.txt#L90)
enabled.

```sh
cmake --build build --target flashvm_tests_avm2_register_flow flashvm_tests_avm2_register_number
ctest --test-dir build --output-on-failure --no-tests=error -R 'flashvm_tests_avm2_register_(flow|number)_native$'
./build/flashvm_tests_avm2_register_flow --benchmark
./build/flashvm_tests_avm2_register_number --benchmark
```

The small fixtures compare results and check budget boundaries. The `--benchmark`
commands print times and native entry counts for the three modes. Alternate
builds using identical inputs. The current reference series uses 21 batches of
23 warm calls per scenario and mode for loops, and 6 batches of 32 warm tab
switches per build and mode. The `--measure-tabs` test uses a built Desktop IDE
package and an SDL probe. Swap only the player binary between compared builds.
Report platform, builds, sample counts, median,
tab p95 and register JIT speedups over both other modes. Include regressions,
maximum delays and actual register execution coverage.
[Flow fixture](../tests/avm2_register_flow.cpp) · [Number fixture](../tests/avm2_register_number.cpp) · [Tab replay](../../ide/tests/check_as3_source_tabs.py)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_EXPERIMENTAL_AVM2_REGISTER_LOOPS` | build define | [CMakeLists.txt:90](../CMakeLists.txt#L90) |
<!-- source-links:end -->
