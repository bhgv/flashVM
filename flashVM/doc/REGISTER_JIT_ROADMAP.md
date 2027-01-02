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

## Remaining work after v0.3190

1. Extend combined arithmetic and calls to dynamic accesses with more general
   control flow. Extend machine resumption with live stack operands to
   multi-block loops and changing reference sources. Pass Number values
   in registers through more typed calls and cover dynamic argument and
   receiver expressions used by the tab workload.
2. Finish the common dispatcher exit route. Reuse the IR, allocator and
   leaf contract. Specify live reference maps before admitting mutable
   references held only in machine registers.
3. Implement and verify the remaining emitters in order, starting with ARM64
   Int32 branches and loops. Require actual register entry on each target.

The GC track still includes moving owner liveness checks, finalization and
reclamation to background execution. Measure owner work independently of
total application latency. [Register entry guard](../src/avm2/register_jit/register_loop.hpp#L14) · [GC and latency](#gc-and-latency-as-the-jit-expands)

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

### v0.2931. Forward scalar branches on x64

The selector can emit a conditional branch and its one or two scalar arms as
one native region. The branch and the join keep a neutral operand stack, and
both arms share the same local homes. An arm may leave a local unchanged.
The entry checks the guest budget for the longest path before running any of
it. The leaf charges only the blocks actually executed. Incompatible numeric
inputs, alternate entries into either arm, nested branches and unsupported
operations use the existing dispatch path. This series extends scalar coverage
within a method. Field access and calls in the same graph are the next step.

[Region selection](../src/avm2/register_jit/register_regions.cpp) ·
[Basic blocks](../src/avm2/register_jit/register_flow.cpp) ·
[Path tests](../tests/avm2_register_regions.cpp)

#### Long series on Linux x86‑64

Release builds v0.2930 and v0.2931 alternated on an AMD EPYC 9V74.
Each loop used 41 batches of 23 warm calls per build and mode. Each forward
branch used 21 batches of nine warm measurements of 12,000 calls per
build and mode. Each number below is the median of the batch medians
in milliseconds. The speedup columns compare modes in v0.2931.

| Scenario | Interpreter | Legacy stack JIT | Register JIT before → after | vs interpreter | vs stack |
| --- | ---: | ---: | ---: | ---: | ---: |
| Linear Int32 loop | 10.484 | 9.124 | 0.040 → 0.022 | 476.55× | 414.73× |
| Int32 loop with branches | 16.481 | 14.317 | 0.077 → 0.069 | 238.86× | 207.49× |
| Mixed Int32/Number loop | 21.103 | 19.647 | 0.133 → 0.133 | 158.67× | 147.72× |
| Linear Number loop | 7.831 | 8.761 | 0.067 → 0.067 | 116.88× | 130.76× |
| Number loop with spills | 34.047 | 33.369 | 0.433 → 0.440 | 77.38× | 75.84× |
| Forward branch taken | 10.429 | 9.538 | 9.955 → 8.859 | 1.18× | 1.08× |
| Forward branch fallthrough | 10.649 | 10.293 | 9.958 → 8.759 | 1.22× | 1.18× |

The same-binary control used 31 alternating batches of 23 warm calls on
each side. The two sides gave equal Int32 medians of 0.022 ms for the
linear loop and 0.043 ms for the branching loop. The slowest batch median
for the branching loop was 0.077 ms. The two release builds produced
byte-identical native leaves for all five loop scenarios, at 98, 162, 295,
130 and 365 bytes in table order. Differences in loop timing did not
require changes to those machine instructions.

The forward test produced a 93-byte native leaf that compares in GPRs
and charges the three possible blocks separately. The warm fixture logged
12,001 additional native entries per run including the warm-up call.
Against the v0.2930 register mode, the two forward paths improved by 1.12×
and 1.14×. The selected JIT, debugger and GC suite passed 36 tests.
[Tab timings in three modes](../../ide/as3/MEASURE.md#forward-branches-in-the-x64-register-jit)

### v0.2936. Guarded fields and indexed reads in x64 branches

An x64 forward region can read and write a verified numeric instance field.
If the predicate reads a field, adjacent branches with a single entry can
share one region and one set of field checks. A second entry at the join ends
the region. The selector bounds the combined span by the existing polling
quantum of 4,096 guest instructions. As before, admission checks the longest
path and execution charges the blocks that ran.

A numeric indexed read can reuse an entry value when its receiver and key
are invariant throughout the region. Selection now tracks locals assigned
anywhere in the candidate. This fixes an incorrect result when the branch
increments a key before indexing a Vector. Index writes and moving keys use
ordinary dispatch in these forward regions. An invalid preflight, including
an out-of-bounds index in an unexecuted arm, also returns to ordinary dispatch
before the leaf changes state.

[Selection and lookahead](../src/avm2/register_jit/register_regions.cpp) ·
[Field binding](../src/avm2/register_jit/register_members.cpp) ·
[Index lowering](../src/avm2/register_jit/register_dictionary.cpp)

#### Release timings on the v0.2934 base

The Release runs alternated v0.2934 and that base with the v0.2936 JIT
changes on an AMD EPYC 9V74 under Linux x86‑64.
Field and index scenarios used 31 batches per build and mode. A field batch
timed eight warm calls of a method with 64 forward branches. An index batch
timed seven samples of 2,048 warm calls. The loop controls used 41 batches
of 23 warm calls. The scalar branch controls used 41 batches of nine samples
of 12,000 calls. Timings are medians of batch medians in milliseconds.
The speedup columns compare modes in the build with the v0.2936 JIT changes.

| Scenario | Interpreter | Legacy stack JIT | Register JIT before → after | vs interpreter | vs stack |
| --- | ---: | ---: | ---: | ---: | ---: |
| Fields, skipped stores | 0.0139 | 0.0109 | 0.0078 → 0.0040 | 3.47× | 2.73× |
| Fields, executed stores | 0.0355 | 0.0367 | 0.0393 → 0.0037 | 9.59× | 9.92× |
| Branch with Array read | 1.7245 | 2.0113 | 0.9840 → 1.3055 | 1.32× | 1.54× |
| Branch with Vector read | 1.4948 | 1.6160 | 1.0745 → 1.0810 | 1.38× | 1.49× |
| Linear Int32 loop | 5.716 | 5.197 | 0.017 → 0.017 | 336.24× | 305.71× |
| Int32 loop with branches | 9.332 | 8.363 | 0.029 → 0.030 | 311.07× | 278.77× |
| Mixed Int32/Number loop | 11.893 | 11.518 | 0.054 → 0.054 | 220.24× | 213.30× |
| Linear Number loop | 5.285 | 4.692 | 0.053 → 0.052 | 101.63× | 90.23× |
| Number loop with spills | 20.913 | 19.431 | 0.227 → 0.298 | 70.18× | 65.20× |
| Scalar forward branch taken | 5.258 | 4.809 | 4.135 → 4.233 | 1.24× | 1.14× |
| Scalar forward branch fallthrough | 4.906 | 4.874 | 4.131 → 4.413 | 1.11× | 1.10× |

Both field cases executed one native region per timed call. v0.2934
used 64 native regions for the store path and zero for the skipped path.
The v0.2934 register mode returned 2 instead of 3 in the moving-key
regression. Both versions emitted byte-identical native code for the
invariant index reads, the scalar forward branch and all five numeric loops.
Observed timing differences on those controls therefore include effects
outside their emitted leaves. The field, index and debugger regressions passed in the integrated build.
The background GC test missed a worker completion during the parallel run
and passed on retry. Six alternating repeats passed on both builds.

[Tab timings in three modes](../../ide/as3/MEASURE.md#shared-field-checks-in-the-x64-register-jit)

### v0.2937. Moving indices and precise exits on x64

An AVM2 forward region can read a numeric Array or Vector element or an
indexed Dictionary value after updating the key in the region. The receiver
still needs a stable rooted local. If a checked read fails, the machine code
writes back the executed prefix and refunds the unexecuted suffix of its
basic block. The ordinary handler resumes at the GetLocal that starts the
read sequence. This preserves the already executed writes and charges each
guest instruction once. A successful passage skips the cold resume routes.

The restart is admitted at a neutral operand-stack boundary. For each
potential miss the compiler reserves a resume action from the same
method-wide JIT budget. Tests cover a successful first read followed by a
hole or a Vector bounds exception, and compare the result, status, and
instruction count with the interpreter at every configured budget boundary.

[Indexed lowering](../src/avm2/register_jit/register_dictionary.cpp) ·
[Machine exits](../src/avm2/register_jit/register_dictionary_x64.cpp) ·
[Resume routing](../src/avm2/native.cpp) ·
[Container fixtures](../tests/avm2_register_containers.cpp)


#### Release timings for v0.2936 and v0.2937

Alternating Release builds ran on Linux x86‑64 on an AMD EPYC 9V74.
Each container scenario used 31 batches of seven samples of 2,048 warm
calls. The successful moving-index cases performed 24 checked reads in
each call. In the miss case the second read used the precise ABC exit.
Field controls used 31 batches of eight timed warm calls. Loop controls
used 41 batches of 23 warm calls, and scalar branches used 41 batches of
nine samples of 12,000 calls. Timings are medians of batch medians in ms.

| Scenario | Interpreter | Legacy stack JIT | Register JIT before → after | vs interpreter | vs stack |
| --- | ---: | ---: | ---: | ---: | ---: |
| Moving Vector index | 10.7192 | 10.0083 | 11.4835 → 1.6296 | 6.58× | 6.14× |
| Moving Array index | 12.1516 | 11.3541 | 11.8551 → 3.0810 | 3.94× | 3.69× |
| Moving Array index with a miss | 7.8358 | 8.0362 | 8.6466 → 7.6760 | 1.02× | 1.05× |
| Invariant Array index | 1.2229 | 1.2580 | 0.8588 → 0.8755 | 1.40× | 1.44× |
| Invariant Vector index | 1.1654 | 1.2201 | 0.8729 → 0.7925 | 1.47× | 1.54× |
| Fields, executed stores | 0.0219 | 0.0210 | 0.0026 → 0.0026 | 8.42× | 8.08× |
| Fields, skipped stores | 0.0081 | 0.0077 | 0.0026 → 0.0026 | 3.12× | 2.96× |
| Linear Int32 loop | 5.611 | 5.368 | 0.017 → 0.017 | 330.06× | 315.76× |
| Int32 loop with branches | 8.957 | 8.305 | 0.033 → 0.030 | 298.57× | 276.83× |
| Mixed Int32/Number loop | 11.801 | 10.937 | 0.054 → 0.054 | 218.54× | 202.54× |
| Linear Number loop | 6.023 | 4.622 | 0.053 → 0.053 | 113.64× | 87.21× |
| Number loop with spills | 19.745 | 18.128 | 0.294 → 0.285 | 69.28× | 63.61× |
| Scalar forward branch taken | 4.952 | 4.553 | 4.121 → 4.358 | 1.14× | 1.04× |
| Scalar forward branch fallthrough | 4.808 | 4.809 | 3.897 → 4.663 | 1.03× | 1.03× |

The new register mode entered the moving-index region 2,049 times per
container sample including warmup. Scalar and invariant-index control leaves
were byte-identical across builds. A separate 21-batch run of the scalar
branches measured 4.032 → 4.043 ms on the taken path and 3.998 → 3.980 ms
on the fallthrough path in the register mode. All 37 targeted checks passed.

[Tabs in three modes](../../ide/as3/MEASURE.md#precise-index-exits-in-the-x64-register-jit)

### v0.2942. Conditional indexed stores on x64

A forward AVM2 region can store a scalar Number into an existing element of
an Array or a numeric Vector, including when a branch changes the index
before the store. The compiler accepts the receiver, key and value as
adjacent bytecode operands at a neutral operand-stack boundary. Number
vectors with a declared type share their checked base and length across
indexed sites on the same local. Each access still checks its own index.

A numeric store takes effect immediately, so later reads through another
local see the update. A missing Array element or an invalid Vector index
returns control to the ordinary handler at the first bytecode instruction of
that access. Earlier stores and local updates retain their effects. The
fixtures compare output, exceptions and instruction counts across all three
execution modes at every instruction budget. They include a read miss and a
store miss after a successful write, plus an out-of-bounds store in taken
and skipped paths.

[Indexed lowering](../src/avm2/register_jit/register_dictionary.cpp) ·
[Checked element access](../src/avm2/numeric_index.cpp) ·
[Exact native exits](../src/avm2/register_jit/register_dictionary_x64.cpp) ·
[Container fixtures](../tests/avm2_register_containers.cpp)

#### Release timings on the v0.2939 base

Alternating Release builds of v0.2939 and the same base with the v0.2942
JIT changes ran on Linux x86‑64 on an AMD EPYC 9V74.
Each container scenario used 31 batches of seven samples of 2,048 warm
calls. The repeated-access cases performed 24 checked reads or stores per
call. The tests with a gap in Array exercised the exact bytecode exits.
Field controls used 31 batches of eight timed warm calls. Loop controls
used 41 batches of 23 warm calls, and scalar branches used 41 batches of
nine samples of 12,000 calls. Timings are medians of batch medians in ms.

| Scenario | Interpreter | Legacy stack JIT | Register JIT before → after | vs interpreter | vs stack |
| --- | ---: | ---: | ---: | ---: | ---: |
| Moving Vector store | 11.0689 | 10.0747 | 11.4320 → 1.6281 | 6.80× | 6.19× |
| Moving Array store | 13.8061 | 12.8726 | 13.2906 → 2.2028 | 6.27× | 5.84× |
| Array read miss after a store | 10.8598 | 10.3517 | 11.8194 → 10.4531 | 1.04× | 0.99× |
| Moving Vector index | 12.6270 | 13.6475 | 2.2829 → 1.9661 | 6.42× | 6.94× |
| Moving Array index | 16.9563 | 16.2153 | 3.7468 → 2.7733 | 6.11× | 5.85× |
| Moving Array index with a miss | 9.4450 | 10.9816 | 11.0367 → 10.5445 | 0.90× | 1.04× |
| Invariant Array index | 2.0715 | 1.7265 | 1.4527 → 0.9430 | 2.20× | 1.83× |
| Invariant Vector index | 1.6495 | 1.8579 | 0.9578 → 0.8533 | 1.93× | 2.18× |
| Fields, executed stores | 0.0408 | 0.0379 | 0.0042 → 0.0041 | 9.95× | 9.24× |
| Fields, skipped stores | 0.0139 | 0.0128 | 0.0042 → 0.0041 | 3.39× | 3.12× |
| Linear Int32 loop | 6.033 | 5.752 | 0.017 → 0.017 | 354.88× | 338.35× |
| Int32 loop with branches | 8.863 | 8.623 | 0.033 → 0.033 | 268.58× | 261.30× |
| Mixed Int32/Number loop | 12.347 | 12.039 | 0.054 → 0.054 | 228.65× | 222.94× |
| Linear Number loop | 5.088 | 4.808 | 0.053 → 0.053 | 96.00× | 90.72× |
| Number loop with spills | 21.239 | 18.641 | 0.287 → 0.287 | 74.00× | 64.95× |
| Scalar forward branch taken | 4.925 | 4.871 | 4.105 → 4.465 | 1.10× | 1.09× |
| Scalar forward branch fallthrough | 5.060 | 4.879 | 4.120 → 4.132 | 1.22× | 1.18× |

The new register mode entered the moving-index region 2,049 times per
container sample including warmup. Disassembly of the typed Vector store
region shows 24 direct element stores in 5,720 bytes with no helper calls.
The five numeric loop controls and the scalar branch matched byte for byte
between builds. In 31 additional scalar runs without the tab replay, the
taken path measured 3.896 → 3.963 ms and the fallthrough path measured
3.927 → 3.916 ms in register mode. All 37 targeted checks passed.

After integrating upstream v0.2940, the sequential run passed all 38
checks, including paired audio. During the earlier parallel run, the
background GC fixture checked for a completed pass while its submission
was still pending. The fixture passed 10 consecutive isolated reruns.

[Tabs in three modes](../../ide/as3/MEASURE.md#conditional-indexed-stores-in-the-x64-register-jit)

### v0.2944. Computed indexed updates on x64

A forward branch can compute a numeric index and value in registers before
an indexed store. The value can read an element through another local that
points to the same container. For example, a branch can execute
`a[i + 1] = alias[i] + 2` and the next update can use the element it just wrote.
The source read uses a local receiver and an adjacent scalar key.

The compiler accepts arithmetic, numeric conversions and checked reads
between the receiver load and the store. A local assignment or a call
inside that expression requires the regular dispatcher. A failed read or
write check resumes at the beginning of the expression, with an empty
operand stack. All checks in the expression share the same cold path.
Earlier statements keep their changes and retain their charge against the
guest budget.

The fixtures check an aliased read that consumes the previous write, a read
miss and a write miss after an earlier increment, and a local change inside
an expression. They compare traces and guest work at every budget boundary.
A source-level Array example built with the native AS3 compiler produced
the same trace in all three modes. With and without FIR optimization, its
bytecode materialized the comparison and wrote temporary locals inside the
assignment. This shape runs through ordinary dispatch.

[Expression lowering](../src/avm2/register_jit/register_dictionary.cpp) ·
[Shared native exit](../src/avm2/register_jit/register_dictionary_x64.cpp) ·
[Container fixtures](../tests/avm2_register_containers.cpp)

#### Release timings on the v0.2942 base

Alternating Release builds of v0.2942 and the same base with the v0.2944
JIT changes ran on Linux x86‑64 on an AMD EPYC 9V74.
Each container scenario used 41 batches of seven samples of 2,048 warm
calls. The successful computed-update scenarios each read and update 24
aliased elements per call. The case with a gap in Array exercises exact
bytecode fallback after an earlier store.
Field controls used 41 batches of eight timed warm calls. Loop controls
used 41 batches of 23 warm calls, and scalar branches used 41 batches of
nine samples of 12,000 calls. Timings are medians of batch medians in ms.

| Scenario | Interpreter | Legacy stack JIT | Register JIT before → after | vs interpreter | vs stack |
| --- | ---: | ---: | ---: | ---: | ---: |
| Computed Vector update | 25.0230 | 25.7852 | 26.4389 → 1.9694 | 12.71× | 13.09× |
| Computed Array update | 31.8464 | 28.4409 | 30.8258 → 2.8939 | 11.00× | 9.83× |
| Computed Array update with a read miss | 11.9095 | 12.2922 | 11.9445 → 12.0391 | 0.99× | 1.02× |
| Moving Vector store | 10.9026 | 10.2772 | 1.4313 → 1.4144 | 7.71× | 7.27× |
| Moving Array store | 11.7333 | 12.1953 | 2.0973 → 2.2665 | 5.18× | 5.38× |
| Array read miss after a store | 10.4932 | 11.3148 | 9.0957 → 11.3349 | 0.93× | 1.00× |
| Moving Vector index | 15.4805 | 13.0196 | 1.6295 → 2.0356 | 7.60× | 6.40× |
| Moving Array index | 16.6747 | 14.4829 | 3.0250 → 2.9179 | 5.71× | 4.96× |
| Moving Array index with a miss | 11.0595 | 11.3934 | 10.1237 → 10.3240 | 1.07× | 1.10× |
| Invariant Array index | 1.6200 | 1.5920 | 1.1891 → 1.3522 | 1.20× | 1.18× |
| Invariant Vector index | 1.4352 | 1.5859 | 0.9246 → 1.3011 | 1.10× | 1.22× |
| Fields, executed stores | 0.0370 | 0.0354 | 0.0042 → 0.0040 | 9.25× | 8.85× |
| Fields, skipped stores | 0.0140 | 0.0134 | 0.0028 → 0.0040 | 3.50× | 3.35× |
| Linear Int32 loop | 5.809 | 5.894 | 0.017 → 0.017 | 341.71× | 346.71× |
| Int32 loop with branches | 9.634 | 8.357 | 0.033 → 0.033 | 291.94× | 253.24× |
| Mixed Int32/Number loop | 12.065 | 12.498 | 0.054 → 0.054 | 223.43× | 231.44× |
| Linear Number loop | 5.676 | 4.931 | 0.053 → 0.053 | 107.09× | 93.04× |
| Number loop with spills | 22.492 | 20.363 | 0.293 → 0.303 | 74.23× | 67.20× |
| Scalar forward branch taken | 5.887 | 5.302 | 6.302 → 4.602 | 1.28× | 1.15× |
| Scalar forward branch fallthrough | 5.750 | 5.924 | 4.304 → 4.533 | 1.27× | 1.31× |

The register mode entered the computed-update region 2,049 times per
sample including warmup. The typed Vector region contains 24 direct
element stores and no calls in 10,212 bytes. Each distinct restart position
uses one action from the method-wide code generation budget. Scalar forward
branches and five numeric loop controls emitted identical bytes. The eight
existing container scenarios also matched after masking embedded helper
addresses. In 15 additional batches without the tab replay, the register
medians changed from 0.8036 to 0.8338 ms for the invariant Vector index,
1.3739 to 1.4106 ms for the moving Vector index, and 7.5379 to 7.4700 ms for
the earlier Array miss after a store. All 38 targeted checks passed.

[Tabs in three modes](../../ide/as3/MEASURE.md#computed-indexed-updates-in-the-x64-register-jit)

### v0.2948. Indexed updates through local temporaries on x64

A straight-line region can load a checked numeric element into a local,
compute through scalar locals, and store the result through another local.
The source and destination may refer to the same container. The region
ends at the store. Its two exits preserve separate bytecode positions:
an initial read miss falls through to the original read, and a store miss
publishes the computed locals and resumes at the store expression.
The machine charges only the completed bytecode on each path.

The native AS3 compiler emits local temporaries for an Array assignment
such as `a[i + 1] = alias[i] + 2`. Replaying the same SWF with and
without FIR optimization produced the trace `4` after 191 guest
instructions in each mode. The x64 register mode executed the indexed
update as one native region. The source branch selects this region
through ordinary dispatch.

[Region selection](../src/avm2/register_jit/register_regions.cpp) ·
[Precise resume routes](../src/avm2/register_jit/register_loop_compile.cpp) ·
[Container fixtures](../tests/avm2_register_containers.cpp)

#### Release timings on the v0.2946 base

Alternating Release builds of v0.2946 and the same base with the v0.2948
JIT changes ran on Linux x86‑64 on an AMD EPYC 9V74.
Each container scenario used 41 batches of seven samples of 2,048 warm
calls. The native AS3 workload times a complete call containing one
staged Array update and the surrounding comparison and instructions.
Field controls used 41 batches of eight timed warm calls. Loop controls
used 41 batches of 23 warm calls, and scalar branches used 41 batches of
nine samples of 12,000 calls. Timings are medians of batch medians in ms.

| Scenario | Interpreter | Legacy stack JIT | Register JIT before → after | vs interpreter | vs stack |
| --- | ---: | ---: | ---: | ---: | ---: |
| Array from the native AS3 compiler | 7.0849 | 6.4180 | 5.9750 → 5.7526 | 1.23× | 1.12× |
| Vector update through locals | 3.9312 | 3.9663 | 2.7485 → 1.1816 | 3.33× | 3.36× |
| Array update through locals | 2.8300 | 2.9394 | 2.7508 → 1.4639 | 1.93× | 2.01× |
| Computed Vector update | 22.1965 | 23.2652 | 1.7270 → 1.6621 | 13.35× | 14.00× |
| Computed Array update | 28.7757 | 24.8404 | 2.3245 → 2.1869 | 13.16× | 11.36× |
| Computed Array update with a read miss | 10.5500 | 10.1548 | 9.0861 → 10.1503 | 1.04× | 1.00× |
| Moving Vector store | 9.4443 | 9.9748 | 1.4036 → 1.7946 | 5.26× | 5.56× |
| Moving Array store | 13.9314 | 10.9049 | 1.7866 → 1.5992 | 8.71× | 6.82× |
| Array read miss after a store | 8.7415 | 9.0526 | 9.1644 → 8.9973 | 0.97× | 1.01× |
| Moving Vector index | 12.1691 | 11.7774 | 1.6216 → 1.6033 | 7.59× | 7.35× |
| Moving Array index | 14.4061 | 12.9501 | 2.7807 → 2.7773 | 5.19× | 4.66× |
| Moving Array index with a miss | 8.6552 | 9.3281 | 8.5459 → 9.9699 | 0.87× | 0.94× |
| Invariant Array index | 1.2923 | 1.3386 | 1.0485 → 0.9510 | 1.36× | 1.41× |
| Invariant Vector index | 1.2519 | 1.2967 | 1.1982 → 0.8868 | 1.41× | 1.46× |
| Fields, executed stores | 0.0361 | 0.0348 | 0.0027 → 0.0038 | 9.50× | 9.16× |
| Fields, skipped stores | 0.0105 | 0.0111 | 0.0035 → 0.0026 | 4.04× | 4.27× |
| Linear Int32 loop | 5.431 | 5.058 | 0.017 → 0.017 | 319.47× | 297.53× |
| Int32 loop with branches | 8.440 | 7.749 | 0.033 → 0.033 | 255.76× | 234.82× |
| Mixed Int32/Number loop | 10.835 | 9.936 | 0.054 → 0.054 | 200.65× | 184.00× |
| Linear Number loop | 4.779 | 4.460 | 0.053 → 0.053 | 90.17× | 84.15× |
| Number loop with spills | 18.744 | 16.749 | 0.226 → 0.227 | 82.57× | 73.78× |
| Scalar forward branch taken | 4.466 | 4.339 | 3.830 → 3.870 | 1.15× | 1.12× |
| Scalar forward branch fallthrough | 4.568 | 4.410 | 3.839 → 3.876 | 1.18× | 1.14× |

The standalone container workloads entered the new region 2,049 times
per sample including warmup. The full AS3 workload logged 2,049 → 4,098
register entries, including the other existing region, and equal guest
work of 280,800 instructions across builds and modes. The full-AS3
benchmark compiles the Array example and calls the update 2,048 times
between two trace markers. All 38 targeted checks passed.

[Tabs in three modes](../../ide/as3/MEASURE.md#indexed-updates-through-locals-in-the-x64-register-jit)

### v0.2950. Stored Boolean predicates on x64

A forward branch can consume the Boolean result of a scalar comparison
after the verified bytecode stores and reloads that result in a local.
The native region loads the two operands, compares them, publishes a
Boolean in the original local, and routes directly to the chosen ABC
successor. Both paths charge the six original bytecode instructions.
Number comparisons preserve unordered NaN behavior, including inverted
branches. A nonnumeric input can take the ordinary comparison path.

The test observes the saved Boolean and the selected arm at every
instruction budget. The native AS3 Array example with a staged indexed
update executed two register regions with and without FIR optimization.
The comparison reaches the update through the normal continuation of
the compiled method. All modes produced the trace `4` after 191 guest
instructions. A String in the source element exercised indexed fallback
after a native comparison and produced `22` in 191 instructions.
Skipping the update produced `0` in 135 instructions in all modes.

[Region selection](../src/avm2/register_jit/register_regions.cpp) ·
[Boolean writeback and jump emission](../src/avm2/register_jit/register_flow_x64.cpp) ·
[Budget and branch fixtures](../tests/avm2_register_regions.cpp)

#### Release timings for v0.2949 and v0.2950

Alternating Release builds ran on Linux x86‑64 on an AMD EPYC 9V74.
Each container scenario used 41 batches of seven samples of 2,048 warm
calls. The native AS3 workload times a complete call containing one
staged Array update and the surrounding comparison and instructions.
Field controls used 41 batches of eight timed warm calls. Loop controls
used 41 batches of 23 warm calls, and scalar branches used 41 batches of
nine samples of 12,000 calls. Timings are medians of batch medians in ms.

| Scenario | Interpreter | Legacy stack JIT | Register JIT before → after | vs interpreter | vs stack |
| --- | ---: | ---: | ---: | ---: | ---: |
| Array from the native AS3 compiler | 6.6987 | 6.1447 | 5.5839 → 5.1829 | 1.29× | 1.19× |
| Stored Boolean, taken path | 8.719 | 8.265 | 8.408 → 7.586 | 1.15× | 1.09× |
| Stored Boolean, fallthrough | 8.655 | 8.293 | 8.383 → 7.627 | 1.13× | 1.09× |
| Stored Boolean, inverted NaN comparison | 8.817 | 8.652 | 8.649 → 8.012 | 1.10× | 1.08× |
| Vector update through locals | 4.4054 | 3.9212 | 1.6152 → 1.5007 | 2.94× | 2.61× |
| Array update through locals | 4.3435 | 4.2379 | 1.9705 → 2.0688 | 2.10× | 2.05× |
| Computed Vector update | 29.0520 | 27.9031 | 2.1167 → 2.0792 | 13.97× | 13.42× |
| Computed Array update | 30.7319 | 30.7430 | 3.2621 → 2.9928 | 10.27× | 10.27× |
| Computed Array update with a read miss | 13.5160 | 13.0334 | 11.6878 → 12.9817 | 1.04× | 1.00× |
| Moving Vector store | 13.2753 | 12.1117 | 1.6907 → 1.9432 | 6.83× | 6.23× |
| Moving Array store | 15.3022 | 14.4909 | 2.3158 → 2.2335 | 6.85× | 6.49× |
| Array read miss after a store | 12.1612 | 10.3502 | 10.0389 → 11.4633 | 1.06× | 0.90× |
| Moving Vector index | 16.6310 | 16.1582 | 1.9548 → 1.9372 | 8.59× | 8.34× |
| Moving Array index | 16.2875 | 15.9001 | 3.0041 → 3.2418 | 5.02× | 4.90× |
| Moving Array index with a miss | 12.0806 | 11.0951 | 11.4741 → 11.2485 | 1.07× | 0.99× |
| Invariant Array index | 2.1206 | 1.8330 | 1.1539 → 1.4156 | 1.50× | 1.29× |
| Invariant Vector index | 2.0607 | 2.0678 | 1.3927 → 1.3702 | 1.50× | 1.51× |
| Fields, executed stores | 0.0399 | 0.0378 | 0.0040 → 0.0042 | 9.50× | 9.00× |
| Fields, skipped stores | 0.0137 | 0.0131 | 0.0041 → 0.0041 | 3.34× | 3.20× |
| Linear Int32 loop | 5.471 | 5.066 | 0.017 → 0.017 | 321.82× | 298.00× |
| Int32 loop with branches | 8.634 | 7.958 | 0.030 → 0.033 | 261.64× | 241.15× |
| Mixed Int32/Number loop | 10.985 | 10.230 | 0.054 → 0.054 | 203.43× | 189.44× |
| Linear Number loop | 4.888 | 4.420 | 0.053 → 0.053 | 92.23× | 83.40× |
| Number loop with spills | 19.041 | 17.352 | 0.226 → 0.228 | 83.51× | 76.11× |
| Scalar forward branch taken | 4.611 | 4.492 | 3.829 → 3.855 | 1.20× | 1.17× |
| Scalar forward branch fallthrough | 4.700 | 4.578 | 3.783 → 3.886 | 1.21× | 1.18× |

The short predicate fixtures entered the new region 12,001 times per
sample including warmup. The complete AS3 workload logged 4,098 → 8,196
register entries, including the comparison that drives the calling loop.
All builds and execution modes performed 280,800 guest instructions in
that workload. All 40 targeted checks passed.

[Tabs in three modes](../../ide/as3/MEASURE.md#stored-boolean-predicates-in-the-x64-register-jit)

### v0.2953. Direct continuation checks in the x64 call plan

A register region with multiple continuations records the next ABC
instruction in the shared invocation. The enclosing x64 call plan
compares that field and jumps to its native label. Normal completion,
a taken materialized predicate and a partial indexed exit use the same
test within these regions. A successful edge can reach another register
gate directly.

An admission miss falls through to the original instruction. A partial
exit continues from its recorded bytecode position after publishing the
completed locals and accounting for executed work. A nonzero VM status
uses the native status epilogue ahead of continuation checks.

[Parent x64 emission](../src/jit/x64.cpp) ·
[Call-plan construction](../src/avm2/native.cpp) ·
[Published continuation](../src/avm2/register_jit/register_loop_runtime.cpp)

#### Release timings on the v0.2951 base

Alternating Release builds of v0.2951 and the same base with the v0.2953
JIT changes ran on Linux x86‑64 on an AMD EPYC 9V74.
Each container scenario used 41 batches of seven samples of 2,048 warm
calls. The native AS3 workload times a complete call containing one
staged Array update and the surrounding comparison and instructions.
Scalar and materialized branches used 41 batches of nine samples of
12,000 calls each. Timings are medians of batch medians in ms.

| Scenario | Interpreter | Legacy stack JIT | Register JIT before → after | vs interpreter | vs stack |
| --- | ---: | ---: | ---: | ---: | ---: |
| Array from the native AS3 compiler | 6.9829 | 6.1733 | 5.2801 → 5.3645 | 1.30× | 1.15× |
| Stored Boolean, taken path | 8.982 | 8.593 | 7.733 → 7.903 | 1.14× | 1.09× |
| Stored Boolean, fallthrough | 8.895 | 8.404 | 7.676 → 7.820 | 1.14× | 1.07× |
| Stored Boolean, inverted NaN comparison | 9.097 | 8.871 | 8.042 → 8.143 | 1.12× | 1.09× |
| Vector update through locals | 2.7534 | 2.6683 | 1.0477 → 1.1306 | 2.44× | 2.36× |
| Array update through locals | 3.1910 | 2.9702 | 1.3039 → 1.3819 | 2.31× | 2.15× |
| Computed Vector update | 25.5471 | 23.6215 | 1.6596 → 1.5309 | 16.69× | 15.43× |
| Computed Array update | 25.3612 | 24.5406 | 2.1999 → 2.1991 | 11.53× | 11.16× |
| Computed Array update with a read miss | 10.5939 | 10.4521 | 9.7220 → 9.1759 | 1.15× | 1.14× |
| Moving Vector store | 9.2877 | 9.3154 | 1.4622 → 1.6569 | 5.61× | 5.62× |
| Moving Array store | 12.0298 | 10.6719 | 1.6373 → 1.7046 | 7.06× | 6.26× |
| Array read miss after a store | 10.9470 | 9.0312 | 8.6334 → 8.6847 | 1.26× | 1.04× |
| Moving Vector index | 12.2841 | 11.5645 | 1.4650 → 1.5238 | 8.06× | 7.59× |
| Moving Array index | 13.8581 | 15.1337 | 2.7097 → 2.8533 | 4.86× | 5.30× |
| Moving Array index with a miss | 8.7787 | 9.8749 | 8.2756 → 8.7867 | 1.00× | 1.12× |
| Invariant Array index | 1.3141 | 1.4516 | 0.9218 → 0.8791 | 1.49× | 1.65× |
| Invariant Vector index | 1.2939 | 1.3865 | 0.8597 → 0.8932 | 1.45× | 1.55× |
| Scalar forward branch taken | 4.535 | 4.511 | 3.872 → 3.745 | 1.21× | 1.20× |
| Scalar forward branch fallthrough | 4.743 | 4.563 | 3.873 → 3.754 | 1.26× | 1.22× |

The full AS3 workload entered 8,196 register regions in both builds
and performed 280,800 guest instructions in every execution mode. In
its update method the parent code shrank from 3,028 to 2,932 bytes. The
number of call instructions was 107 → 101, with four direct continuation
checks. A skipped update and an index miss preserved traces and guest
work across modes. The initial prototype used direct checks at all
register gates and copied the continuation to a separate field. A
21-batch follow-up still showed slower short branches. The final
comparison uses the shared continuation field and direct checks at
multi-exit regions. All 42 targeted checks passed.

[Tabs in three modes](../../ide/as3/MEASURE.md#direct-continuation-checks-in-the-x64-register-jit)

### v0.2954. Branch bodies after stored Booleans on x64

A comparison that stores a Boolean and the numeric body of its branch can
run in one register region. The region requires a single entry, a common
join, and no reuse of the Boolean local inside the body. The exit publishes
the Boolean to its original slot on normal completion and on an index
miss after a store. The miss resumes at the exact ABC instruction with
the completed writes, locals and guest work preserved.

When the AS3 compiler puts a Jump between a condition and its nearby taken
target, the machine comparison can choose between the final destinations.
The Jump must have no other entry. Guest work includes the Jump on the
path that executes it. A breakpoint on the Jump falls within the region's
checked instruction range.

[Region selection](../src/avm2/register_jit/register_regions.cpp#L287) · [Graph lowering](../src/avm2/register_jit/register_flow.cpp#L279) · [Machine branch emission](../src/avm2/register_jit/register_flow_x64.cpp#L184) · [Container fixtures](../tests/avm2_register_containers.cpp#L306)

#### Long Release series

On AMD EPYC 9V74 with Linux x86‑64, each row used 61 alternating paired
batches of v0.2953 and v0.2954. Container and native AS3 compiler fixtures
used seven warm measurements of 2,048 calls. Scalar branches used nine warm
measurements of 12,000 calls. Loop controls used 23 warm calls per batch.
The table shows medians of batch medians in
milliseconds. The final column compares the interpreter and legacy stack
JIT against the final x64 build, respectively.

| Scenario | Interpreter | Legacy stack JIT | x64 before → after | x64 speedup |
| --- | ---: | ---: | ---: | ---: |
| Boolean and Vector store | 6.3399 | 6.0292 | 5.1215 → 4.9331 | 1.29× / 1.22× |
| Boolean and Array store | 6.5117 | 6.3815 | 5.3467 → 5.1014 | 1.28× / 1.25× |
| Array read miss after a store | 15.7496 | 15.8382 | 15.2505 → 14.9444 | 1.05× / 1.06× |
| NaN skips the branch body | 4.8605 | 4.8223 | 4.7443 → 4.6337 | 1.05× / 1.04× |
| Full AS3 call, body executed | 10.6197 | 9.9123 | 8.3487 → 8.8489 | 1.20× / 1.12× |
| Full AS3 call recheck | 11.4522 | 10.2000 | 8.8278 → 8.7917 | 1.30× / 1.16× |
| Full AS3 call, body skipped | 6.7582 | 6.0102 | 5.1480 → 5.2768 | 1.28× / 1.14× |
| Scalar taken branch control | 7.7590 | 7.3020 | 5.7050 → 6.4270 | 1.21× / 1.14× |
| Scalar taken branch recheck | 8.0180 | 7.6170 | 6.6600 → 6.7440 | 1.19× / 1.13× |
| Stored Boolean branch control | 14.8260 | 13.2350 | 11.5670 → 13.3810 | 1.11× / 0.99× |
| Stored Boolean branch recheck | 14.8160 | 14.1450 | 12.2570 → 13.5160 | 1.10× / 1.05× |
| Int32 loop with a branch | 12.6140 | 11.0580 | 0.0580 → 0.0570 | 221.30× / 194.00× |
| Mixed Int32/Number loop | 16.9410 | 15.1420 | 0.0930 → 0.0980 | 172.87× / 154.51× |
| Computed Vector store control | 29.2886 | 29.2671 | 1.9843 → 2.1059 | 13.91× / 13.90× |
| Computed Array store control | 33.4183 | 31.7986 | 3.1298 → 3.1790 | 10.51× / 10.00× |
| Computed Array read miss control | 14.0377 | 13.8599 | 12.8896 → 12.9462 | 1.08× / 1.07× |

The indexed Array and Vector branches made 2,049 x64 register entries
instead of 4,098 with the same guest work. The counts include warmup.
The fixtures cover exact resumption after a side effect, NaN, both sides
of the Jump, and reuse of the Boolean local. Instruction budgets are
checked at every guest instruction boundary.

The full AS3 method still has 2,932 bytes and 101 call instructions in the
outer code. Its two direct continuation checks now compare ABC positions
31 and 89, previously 30 and 31. The median paired change in x64 runtime
for the full AS3 call with the body executed was +0.83% in the first
series and +0.32% on recheck. Skipping the body gave −2.40%.
The scalar branch controls emitted byte-identical register pages.
The stored Boolean taken-branch control still recorded median paired
runtime increases of 2.62% in the first run and 2.77% on recheck.
On the source SWF the debugger stopped at the Jump at byte offset 59,
reported Boolean false, and stepped to byte offset 175. The true path
skipped that breakpoint in all three modes. All 43 selected checks passed.

[The same tab replay](../../ide/as3/MEASURE.md#stored-boolean-branches-in-the-x64-register-jit)

### v0.2956. Live locals and register saves on x64

In the outer control-flow graph, the x64 register JIT can use a local's
physical register directly. A mutable local can be borrowed through its
last use in the same basic block, up to its next write. A predicate at the
end of a block is tracked separately from the next block's first
instruction. A value that must survive a write gets its own temporary
register or spill cell.

Single-pass Int32 regions and simple Number regions save only their
allocated callee-saved registers. The short scalar branch went from
five save/restore pairs to one. Its machine code went from 93 to 73
bytes, and the stored Boolean region from 102 to 86 bytes. Regions
that can call helpers use the full System V stack alignment prologue.

[Last uses](../src/avm2/register_jit/register_x64.cpp#L234) · [Register allocation](../src/avm2/register_jit/register_x64.cpp#L294) · [Temporary saves](../src/avm2/register_jit/register_x64.cpp#L53) · [Old value fixture](../tests/avm2_register_flow.cpp#L161)

#### Long Release series

On AMD EPYC 9V74 under Linux x86‑64, each scenario used 81 alternating
paired batches of v0.2955 and v0.2956. The separately labeled rechecks
used 41 pairs. Loop batches used 23 warm calls with an input counter
of 30,001 iterations. Short branches used nine warm measurements of
12,000 calls. Container and native AS3 compiler fixtures used seven
warm measurements of 2,048 calls. The table shows medians of batch
medians in milliseconds. The last column compares the interpreter
and legacy stack JIT with the final x64 build, respectively.

| Scenario | Interpreter | Legacy stack JIT | x64 before → after | x64 speedup |
| --- | ---: | ---: | ---: | ---: |
| Int32 loop with a branch | 9.0080 | 8.7960 | 0.0330 → 0.0330 | 272.97× / 266.55× |
| Mixed Int32/Number loop | 12.0010 | 10.7720 | 0.0540 → 0.0490 | 244.92× / 219.84× |
| Old counter retained after writes on both arms | 12.4500 | 11.3040 | 0.0720 → 0.0700 | 177.86× / 161.49× |
| Short taken branch | 6.6650 | 5.5260 | 4.5260 → 4.4280 | 1.51× / 1.25× |
| Short fallthrough branch | 5.6990 | 6.9290 | 3.8830 → 4.7270 | 1.21× / 1.47× |
| Taken stored Boolean branch | 11.6970 | 11.0380 | 8.7550 → 11.9820 | 0.98× / 0.92× |
| Taken stored Boolean branch recheck | 9.5510 | 8.8110 | 8.7030 → 8.3880 | 1.14× / 1.05× |
| Full AS3 call | 11.3683 | 10.1463 | 8.6583 → 8.7289 | 1.30× / 1.16× |
| Full AS3 call recheck | 6.8553 | 6.3124 | 5.4159 → 5.2783 | 1.30× / 1.20× |
| Computed Vector store control | 21.4525 | 20.4041 | 1.5591 → 1.3463 | 15.93× / 15.16× |
| Computed Array store control | 25.1497 | 23.7785 | 2.1859 → 2.1791 | 11.54× / 10.91× |
| Computed Array read miss control | 9.4444 | 9.4804 | 8.9777 → 9.6626 | 0.98× / 0.98× |

The Int32 branch loop went from 162 to 157 bytes and the mixed loop
from 295 to 279 bytes. The old-counter scenario returned 15,001 after
345,015 guest instructions per warm call. Both arms and work-budget
exits passed. A separate machine-call probe checked all six preserved
GPRs and both results of the scalar branch.

The full AS3 method's four register regions went from 815 to 765 bytes
of machine code. A batch executed 280,800 guest instructions and
8,196 register entries. Successful writes, a checked read miss and a
skipped body all matched across the three modes. Median paired changes
in x64 runtime were −9.26% for the mixed loop, +1.26% for the
full AS3 call and −0.21% on AS3 recheck. For the taken
stored Boolean branch they were +1.72% and −1.86%.
In 36 batches with three builds the short taken branch changed by
+1.28% after register borrowing and by +2.27% after reducing the
save/restore pairs. All 43 selected checks passed.

[The same tab replay](../../ide/as3/MEASURE.md#live-locals-in-the-x64-register-jit)

### v0.2959. Int32 results in local registers on x64

An Int32 operation can write its result straight into the local's
machine register. The next IR instruction in the same block must be
the matching store and the last use of the result. A value that must
remain live after the store gets its own location. A fixture with two
successive stores distinguishes the old value from the second update.

Forward integer regions prefer edx as their first temporary. The
short branch no longer copies the local into a temporary and back
or saves a register on the machine stack. It went from 73 to 61
bytes. The Int32 branch loop went from 157 to 142 bytes and the
old-counter loop went from 165 to 143 bytes. A direct
machine-call check verified both paths, the guest work and all six
callee-saved GPRs.

[Result allocation](../src/avm2/register_jit/register_x64.cpp#L303) · [Int32 temporary register](../src/avm2/register_jit/register_loop_x64.cpp#L23) · [Result live across two writes](../tests/avm2_register_regions.cpp#L167)

#### Long Release series

On AMD EPYC 9V74 under Linux x86‑64, each scenario used 81 alternating
paired batches of v0.2957 and that same base with the v0.2959 JIT
changes. The labeled rechecks used 41
pairs. Loop batches used 23 warm calls, and short branches used nine
warm measurements of 12,000 calls. Container and native AS3 compiler
fixtures used seven warm measurements of 2,048 calls. The table shows
medians of batch medians in milliseconds. The last column compares the
interpreter and legacy stack JIT with the final x64 build, respectively.

| Scenario | Interpreter | Legacy stack JIT | x64 before → after | x64 speedup |
| --- | ---: | ---: | ---: | ---: |
| Int32 loop with a branch | 9.4350 | 9.7540 | 0.0560 → 0.0530 | 178.02× / 184.04× |
| Mixed Int32/Number loop | 14.9030 | 13.4190 | 0.0710 → 0.0490 | 304.14× / 273.86× |
| Loop preserving the old counter after a write | 9.9120 | 9.4350 | 0.0670 → 0.0530 | 187.02× / 178.02× |
| Short taken branch | 5.8560 | 5.0900 | 4.6900 → 5.4900 | 1.07× / 0.93× |
| Short fallthrough branch | 7.6110 | 6.4130 | 4.8330 → 4.6070 | 1.65× / 1.39× |
| Short taken branch recheck | 7.2750 | 5.6010 | 5.5570 → 4.0820 | 1.78× / 1.37× |
| Short fallthrough branch recheck | 5.5760 | 5.0220 | 3.9830 → 6.1400 | 0.91× / 0.82× |
| Full integer AS3 call | 5.9751 | 6.7697 | 4.1753 → 4.8676 | 1.23× / 1.39× |
| Full Array update from AS3 | 10.2782 | 9.6534 | 7.7783 → 7.2025 | 1.43× / 1.34× |
| Computed Vector store control | 21.4583 | 20.1255 | 1.3456 → 1.3344 | 16.08× / 15.08× |
| Computed Array store control | 23.2974 | 22.7562 | 2.1763 → 2.1364 | 10.90× / 10.65× |
| Computed Array read miss control | 9.3076 | 9.4563 | 8.5901 → 8.5251 | 1.09× / 1.11× |

Median paired changes in the full short branch call were −0.62% on
the taken path and −1.44% on fallthrough. The rechecks gave
−5.99% and −0.33%. The old-counter loop
changed by −23.68%, and the mixed loop by +0.00%. The integer SWF
from the AS3 compiler made 12,294 register entries and executed
220,288 guest instructions in each build per measurement. Its full
call changed by +0.84%, and the AS3 Array control by +1.22%.
After integration on top of v0.2958, all 43 selected checks and
the three-mode tab replay passed.

#### Direct call into the emitted branch

A separate harness invoked the emitted region directly. Each of 60
batches per build and path used five measurements of one million
native calls, timed by thread CPU time. Writing the result to the
local's register and using edx reduced median paired times by 14.18%
for taken branches, 15.75% for fallthrough and 18.37% for alternating
paths. The intermediate build with direct writes alone reduced times
by 9.40%, 10.83% and 12.84%, respectively.

In another 36 batches, the three builds emitted 93, 73 and 61 bytes.
Comparing the v0.2955 and v0.2957 leaves, the reduction from 93 to
73 bytes sped up direct calls by 16.24%, 18.86% and 19.57% for the
three paths. The previous full-call slowdown in v0.2956 did not
reproduce when measuring just the emitted leaf. The alternating-path
medians differ by about 0.53 ns per direct call. A full warm SWF
method call took hundreds of nanoseconds.

[The same tab replay](../../ide/as3/MEASURE.md#int32-results-in-local-registers-in-the-x64-jit)

### v0.2964. Local result registers in mixed x64 regions

The x64 allocator extends direct writes to Int32 and Number arithmetic
in mixed regions. The matching write must immediately follow the arithmetic
in the same block, end the result's lifetime, and keep the local's
representation. A write that widens Int32 to Number still goes through
the conversion path. The branch test keeps a division result alive across
another write to the same local and checks both values in all three modes.

The mixed branch loop shrank from 279 to 266 machine-code bytes. Its
counter decrement runs in the local's GPR, and each floating-point arm
copies its result from the scratch XMM register straight to the local.
The Number loop shrank from 130 to 121 bytes and the Number spill loop
from 365 to 356. The 142-byte Int32 control emitted identical bytes.
All 20 selected Release checks passed, including those that require native
register entries.

[Result allocation](../src/avm2/register_jit/register_x64.cpp#L303) · [Division result live across two writes](../tests/avm2_register_regions.cpp#L177)

#### Long Release series on Linux x86‑64

The base was v0.2960. The comparison replaced the register allocator
object in an otherwise identical Release archive. On the AMD EPYC 9V74
host, each scenario used 81 alternating paired batches, pinned to one CPU
per series. A loop batch timed 23 warm calls in each mode. The table gives
medians of batch medians in milliseconds. Speedups compare the interpreter
and legacy stack JIT with the candidate register JIT, respectively.

| Loop | Interpreter | Legacy stack JIT | x64 before → after | x64 speedup |
| --- | ---: | ---: | ---: | ---: |
| Int32 branch control | 7.918 | 7.409 | 0.029 → 0.029 | 273.03× / 255.48× |
| Mixed Int32/Number branch | 10.429 | 9.610 | 0.049 → 0.044 | 237.02× / 218.41× |
| Int32 control | 5.210 | 4.851 | 0.025 → 0.025 | 208.40× / 194.04× |
| Number | 4.573 | 4.191 | 0.052 → 0.043 | 106.35× / 97.47× |
| Number with spills | 17.966 | 16.100 | 0.226 → 0.217 | 82.79× / 74.19× |

The median of the paired before/after ratios was 1.114× for the mixed
branch, 1.209× for Number, and 1.041× for Number with spills. The new
build was faster in 78, 79 and 67 pairs out of 81, respectively. Both
builds executed the same guest work and entered the native regions the
same number of times.

The whole compiler-generated AS3 workload included four warm calls of
30,000 loop iterations per measurement. Its setup and warm calls logged
8,662,864 guest instructions and 750,015 register regions per register-mode
sample. The full workload's paired speedup was 1.004× with 45 wins out of
81. Short-branch batches used nine measurements of 12,000 calls. The AS3
and container batches used seven measurements. The container workloads
each called the tested method 2,048 times.

| Workload | Interpreter | Legacy stack JIT | x64 before → after | x64 speedup |
| --- | ---: | ---: | ---: | ---: |
| Compiler-generated mixed AS3 | 109.393 | 89.621 | 42.088 → 41.684 | 2.62× / 2.15× |
| Short taken Int32 branch | 4.605 | 4.391 | 3.719 → 3.857 | 1.19× / 1.14× |
| Short fallthrough Int32 branch | 4.750 | 4.555 | 3.722 → 3.875 | 1.23× / 1.18× |
| Computed Vector store | 19.732 | 18.708 | 1.267 → 1.282 | 15.39× / 14.60× |
| Computed Array store | 21.873 | 21.073 | 2.034 → 2.046 | 10.69× / 10.30× |
| Computed Array read miss | 8.762 | 8.720 | 8.188 → 8.140 | 1.08× / 1.07× |

The short branch's full SWF timing slowed down again in another 81 pairs
on a second CPU. Its register leaf stayed at 61 identical bytes. The two
86-byte predicate leaves were also identical. Adding 32 bytes of padding
to the baseline allocator's text section in a separate diagnostic link
matched all but three of the shared function addresses. In 41 pairs
with that baseline, the median paired ratios improved from 0.965× to
0.997× for the taken path and from 0.964× to 0.983× for fallthrough.
This isolates a substantial part of the slowdown to host code placement.

[The same tab replay](../../ide/as3/MEASURE.md#mixed-local-registers-on-x64-in-the-as3-tab-replay)

### v0.2967. Adjacent scalar branches in one x64 region

The forward scanner extends a verified branch through subsequent
single-entry branches with stack-neutral joins. This path applies to
numeric locals as well as typed fields. It uses the existing scan budget,
gate checks and work quantum. Lookahead reserves enough scan budget for
the original shorter region if the extension fails.

The test calls a method with three consecutive branches and feeds each
join into the next comparison. Two inputs take opposite edges at all
three joins. It checks trace output, status and guest work at every
instruction budget up to completion and requires actual register entry.
The three x64 regions of 61, 65 and 65 bytes became one 147-byte region.
Per measurement the full test made 48,005 native entries before the
change and 24,003 after it. Guest work stayed at 288,038 and 276,037
instructions for the two inputs, respectively.

[Adjacent branch scanner](../src/avm2/register_jit/register_regions.cpp#L152) · [Branch chain fixture](../tests/avm2_register_regions.cpp#L187)

#### Long Release series on Linux x86‑64

The two executables used the same Release archive on top of v0.2965 with
only the forward region scanner object replaced for comparison. Each
scenario ran in 101 alternating paired batches on the AMD EPYC 9V74 host.
Each batch for the branch chain used nine
measurements of 12,000 calls after one warm-up call. The table shows
medians of batch medians in milliseconds. Speedups compare the interpreter
and legacy stack JIT with the candidate register JIT, respectively.

| Workload | Interpreter | Legacy stack JIT | x64 before → after | x64 speedup |
| --- | ---: | ---: | ---: | ---: |
| Branch chain, input 10 | 7.453 | 6.983 | 4.532 → 3.689 | 2.02× / 1.89× |
| Branch chain, input 11 | 7.367 | 6.987 | 4.530 → 3.697 | 1.99× / 1.89× |
| Full compiler-generated AS3 control | 41.410 | 37.881 | 25.924 → 26.003 | 1.59× / 1.46× |

The median of the paired before/after ratios was 1.232× and 1.231×.
The new build was faster in 95 and 97 pairs out of 101, respectively.
The compiler-generated control alternated the two inputs across 12,000
calls per measurement. Its materialized Booleans and explicit jumps in
both arms kept the existing 120,015 register entries per sample.
The paired ratio was 1.001× with 51 wins out of 101.

For the standalone short branches, register-JIT times were 3.634 → 3.790 ms
on the taken path and 3.627 → 3.771 ms on fallthrough. The 61-byte register
region and two 86-byte predicate regions were byte-for-byte identical.
In a diagnostic link, padding just the scanner's text sections aligned all
but one of 13,410 shared host text symbols. Over 41 further pairs the
before/after ratios were 1.009× and 0.999× on the two paths. This localizes
the repeatable slowdown to the executable layout around the region.

[AS3 source tab replay](../../ide/as3/MEASURE.md#adjacent-x64-branches-in-the-as3-tab-replay)

### v0.2968. AS3 compiler branches with two explicit jumps

The x64 scanner recognizes a stored Boolean followed by a conditional
bypass and two numeric arms ending in jumps to the same continuation.
It rejects internal alternate entries and existing machine gates. Both
paths charge exactly the ABC operations that executed.

The two arms independently classify reads before writes. An incoming
value needed in either arm must pass the scalar entry check. A local
assigned in one arm is copied back only when that arm runs. A local
assigned in both arms is always copied back. The emitter loads only the
register homes needed at entry in this shape. Calls and guarded heap
accesses still use the existing paths.

The explicit-branch fixture covers both predicates, undefined locals,
an inverted branch and an incoming local read after the other arm
would have assigned it. It compares all three modes at every guest
budget through completion. Its three register regions of 90, 41 and 41
bytes became one of 118 bytes. Native entries per 12,000-call timing
went from 36,004 to 24,003 on both paths.

The full compiled AS3 control alternates the same two inputs through
three such branches. Its register entries fell from 120,015 to 84,009
at 1,752,267 guest instructions. The capture contained 13 distinct
machine regions totaling 2,232 bytes on the base and nine totaling
2,393 bytes in the candidate.

[Explicit joins](../src/avm2/register_jit/register_materialized_branch.inc#L58) · [Path-local reads and writes](../src/avm2/register_jit/register_flow.cpp#L202) · [Writeback](../src/avm2/register_jit/register_loop_execute.inc#L194) · [ABC fixture](../tests/avm2_register_regions.cpp#L201)

#### Long Release series on Linux x86‑64

The test compared v0.2967 with the same base plus the compiler-branch
changes on an AMD EPYC 9V74. Each scenario ran in 101 alternating
paired batches. Each explicit-branch batch made nine measurements of
12,000 calls after one warm-up. The compiler-generated batch made
seven measurements of 12,000 calls after warming both inputs.
The times are medians of batch medians in milliseconds. Speedups compare
the interpreter and legacy stack JIT with the candidate x64 register JIT.

| Workload | Interpreter | Legacy stack JIT | x64 before → after | x64 speedup |
| --- | ---: | ---: | ---: | ---: |
| Explicit branch, taken | 20.407 | 19.778 | 19.454 → 18.830 | 1.08× / 1.05× |
| Explicit branch, fallthrough | 19.782 | 19.388 | 18.921 → 18.219 | 1.09× / 1.06× |
| Full compiler-generated AS3 | 41.397 | 38.213 | 26.117 → 24.825 | 1.67× / 1.54× |
| Existing scalar chain, input 10 | 7.619 | 7.296 | 3.656 → 3.753 | 2.03× / 1.94× |
| Existing scalar chain, input 11 | 7.419 | 7.192 | 3.696 → 3.764 | 1.97× / 1.91× |

Paired x64 ratios were 1.038× and 1.034× for the explicit branch and
1.054× for the compiled AS3 program. The candidate won 77, 71 and 77
pairs, respectively. The two existing scalar chains kept the same counts
of 24,003 native entries and measured paired ratios of 0.982× and 0.985×.

[AS3 source tab replay](../../ide/as3/MEASURE.md#explicit-x64-branches-in-the-as3-tab-replay)

### v0.2970. Successive AS3 branches in one x64 region

The scanner joins successive AS3 compiler branches, each with its own
stored Boolean and two arms that jump to the same continuation. A scalar
prefix may compute values for the next predicate. An extra entry at
the join ends the region so ordinary dispatch can still resume there.

The compiler tracks the locals defined on each path. A value defined on
both paths stays in its register home across the join. A value written
on one path is copied back only if that path ran. An incoming value that
may be read before a definition still has to pass the numeric entry
check. If one local has partial definitions under different predicates
and no later unconditional definition, the compiler uses a shorter
region. The fixture checks both paths, an undefined input at a join,
an external entry to a join, and the shorter-region case. It compares all
three modes at each guest instruction budget.

On the compiler-generated SWF the count went from 84,009 to 60,005
native entries with 1,752,267 guest instructions per measurement.
The targeted ABC fixture went from 36,004 to 24,003 on both paths at
636,067 and 660,069 guest instructions, respectively.
The targeted machine code went from two distinct regions totaling 258
bytes to one of 239 bytes. The full SWF went from nine distinct regions
totaling 2,393 bytes to seven totaling 2,497 bytes.

[Scanner](../src/avm2/register_jit/register_materialized_branch.inc#L169) · [Local definitions](../src/avm2/register_jit/register_flow.cpp#L202) · [Writeback](../src/avm2/register_jit/register_loop_execute.inc#L194) · [Path tests](../tests/avm2_explicit_branch_chain.inc)

#### Long Release series on Linux x86‑64

The test ran on an AMD EPYC 9V74, alternating v0.2968 with the same base
plus the v0.2970 JIT changes for 101 paired batches per workload. The
ABC batches took nine measurements of 12,000 calls after one warm-up.
The compiler-generated batches took seven measurements of 12,000 calls
after warming both inputs. The table gives medians of batch medians in
milliseconds. Both speedups use the candidate x64 register JIT as the
denominator.

| Workload | Interpreter | Legacy stack JIT | x64 before → after | vs interpreter | vs stack |
| --- | ---: | ---: | ---: | ---: | ---: |
| Explicit chain, taken | 56.144 | 54.829 | 53.531 → 52.775 | 1.06× | 1.04× |
| Explicit chain, other path | 54.880 | 53.723 | 49.016 → 48.212 | 1.14× | 1.11× |
| Full compiler-generated AS3 | 41.628 | 37.923 | 24.621 → 23.120 | 1.80× | 1.64× |
| Existing scalar chain, input 10 | 7.625 | 7.193 | 3.815 → 3.817 | 2.00× | 1.88× |
| Existing scalar chain, input 11 | 7.539 | 7.133 | 3.827 → 3.777 | 2.00× | 1.89× |

The explicit chains yielded paired ratios of 1.009× and 1.028× with
54 and 60 wins in 101 pairs, respectively. On the full SWF the paired
x64 speedup was 1.063× with 86 wins. The existing scalar chains retained
24,003 native entries and yielded paired ratios of 0.994× and 1.007×.

[AS3 source tab replay](../../ide/as3/MEASURE.md#successive-x64-branches-in-the-as3-tab-replay)

### v0.2978. Multiple conditional writes in an x64 region

Successive AS3 branches can write the same numeric local under different
conditions in one region. The machine code updates its register home on the
executed paths. Each block that writes this local sets the same Boolean
flag. The flag starts clear for each passage. The VM's existing writeback
uses the flag to decide whether to publish the final numeric value. If
the executed path skips all the writes, the original VM value survives.
A possible read before a definition still requires a numeric input at entry.

Several branches can reuse the same Boolean local as long as their scalar
instructions leave that slot alone. Each comparison keeps a separate cell
for one-arm writeback, and the last comparison supplies the final Boolean
to the VM. The ABC fixture exercises the first write, the second, both, no
write over an existing string, and a reused Boolean local. At every guest
budget it compares the result and work counters in all three modes.

On the ABC fixture, the count fell from 36,004 to 24,003 native region
entries on both paths at 636,067 and 660,069 guest instructions. Its two
distinct regions totaling 258 bytes became one of 247 bytes. The full
compiler-generated SWF went from 108,013 to 84,009 entries at 2,142,332
guest instructions. Three different 595-byte regions became one of
1,930 bytes. The full capture went from 3,100 to 3,245 bytes.

[Guard lowering](../src/avm2/register_jit/register_flow.cpp#L202) · [Flag emission](../src/avm2/register_jit/register_flow_x64.cpp#L111) · [Frame writeback](../src/avm2/register_jit/register_loop_execute.inc#L194) · [ABC fixture](../tests/avm2_explicit_branch_chain.inc)

#### Long Release series on Linux x86‑64

The comparison used a shared v0.2974 Release build on an AMD EPYC 9V74.
The two builds differed in the two JIT objects that implement the new
lowering and emission. Each workload used 101 paired batches.
Each ABC batch took nine measurements of 12,000 calls after one warm-up.
The stock compiler's SWF took seven measurements of 12,000 calls after
warming two inputs. The table gives medians of batch medians in milliseconds.
The speedup columns compare each mode with the candidate x64 register JIT.

| Workload | Interpreter | Legacy stack JIT | x64 before → after | vs interpreter | vs stack |
| --- | ---: | ---: | ---: | ---: | ---: |
| Conditional write in the first branch | 57.044 | 54.561 | 52.171 → 49.512 | 1.15× | 1.10× |
| Conditional write in the second branch | 55.339 | 52.357 | 49.488 → 48.322 | 1.15× | 1.08× |
| Full compiler-generated AS3 | 48.498 | 44.100 | 26.312 → 24.768 | 1.96× | 1.78× |
| Existing scalar chain, input 10 | 7.496 | 7.149 | 3.872 → 3.885 | 1.93× | 1.84× |
| Existing scalar chain, input 11 | 7.382 | 7.046 | 3.893 → 3.897 | 1.89× | 1.81× |

The first and second writes gave median paired ratios of 1.044× and
1.031× with 66 and 62 wins, respectively. On the full SWF the ratio
was 1.061× with 86 wins in 101 pairs.

An earlier experiment checked several conditions during frame writeback.
Replacing just the frame runtime object with that version reproduced the
slowdown on both existing scalar paths, with paired ratios of 0.927×
and 0.932× over 31 batches. The release measures 0.996× on both paths
over 101 pairs. The 147-byte leaf and frame runtime object are identical
in the release comparison.

[AS3 source tab replay](../../ide/as3/MEASURE.md#multiple-conditional-writes-in-the-as3-tab-replay)

### v0.2982. Nested AS3 branches in one x64 region

The scanner admits the compiler's nested forward scalar branches with a
conditional bypass and a common outer continuation. It counts internal
jumps and checks them against method entries, which also include exception
handlers and switch targets. Inputs that enter the region in the middle,
existing machine gates, backward edges and saturated internal join counts
end the attempt. The forward scan budget and guest-work quantum apply.

The compiler intersects definite register definitions at a join. An
incoming local still needs a numeric type check if any reachable block
can read it before a write. Numeric locals written only by one common
block share its execution flag. The emitter sets that flag once in
the block. Each Boolean cell encodes skipped, false and true, so frame
writeback preserves the original value on a skipped path. If comparisons
share a Boolean local, the last one executed supplies its value. Calls
and checked heap accesses use ordinary dispatch or separate regions.

The ABC fixture checks both nested paths, the outer bypass, an undefined
local read at the inner join, reuse of a Boolean slot, two locals
sharing a write flag, and an external edge to the inner join. It
compares all three modes at every guest
budget and requires native region entry for the supported paths.
At 12,000 calls the number of native entries fell from 36,004 to
24,003 on both measured paths. Guest work stayed at 564,061 and 456,052
instructions, respectively. Three distinct machine regions totaling
249 bytes became one of 216 bytes in the taken-path capture.

On the full SWF generated by the stock AS3 compiler, x64 entries fell
from 108,013 to 84,009 at 1,638,248 guest instructions. The capture
went from 13 distinct regions totaling 2,883 bytes to nine totaling
2,859 bytes. Sharing flags reduced the merged leaf from 78 to 48
transfer cells. The inline transfer buffer holds 64 cells.

[Entry checks](../src/avm2/register_jit/register_materialized_branch.inc#L92) · [Register definitions](../src/avm2/register_jit/register_nested_flow.inc#L38) · [Conditional Boolean writeback](../src/avm2/register_jit/register_loop_execute.inc#L239) · [Transfer buffer](../src/avm2/register_jit/register_loop_runtime.cpp#L34) · [ABC fixture](../tests/avm2_nested_branch.inc)

In 101 alternating pairs of fresh processes, the sum of thread CPU
time spent in the two calls to the forward region compiler was
0.128340 → 0.110364 ms in the median. This cold timing covers region
selection, lowering and emission on the same SWF.

#### Long Release series on Linux x86‑64

The comparison alternated v0.2979 and a build on the same base with the
nested region changes on an AMD EPYC 9V74. Each scenario ran in
101 paired batches. The ABC batches took nine measurements of
12,000 calls after one warm-up. The stock compiler's SWF took seven
measurements of 12,000 calls after warming both inputs. The table gives
medians of batch medians in milliseconds.

| Workload | Interpreter | Legacy stack JIT | x64 before → after | vs interpreter | vs stack |
| --- | ---: | ---: | ---: | ---: | ---: |
| Full compiler-generated AS3 | 40.216 | 36.777 | 23.320 → 23.198 | 1.73× | 1.59× |
| Nested branch taken (ABC) | 42.858 | 40.563 | 40.930 → 38.510 | 1.11× | 1.05× |
| Outer bypass (ABC) | 38.538 | 37.225 | 37.680 → 35.918 | 1.07× | 1.04× |
| Existing scalar chain, input 10 | 7.464 | 7.191 | 3.842 → 3.928 | 1.90× | 1.83× |
| Existing scalar chain, input 11 | 7.372 | 7.190 | 3.830 → 3.939 | 1.87× | 1.83× |

On the full SWF, the median paired ratio was 1.004× with 59 wins in
101 pairs. An intermediate build with one flag per numeric local gave
a ratio of 0.957×. Sharing the flags removed 30 transfer cells from the
merged leaf. The taken and bypass paths both gave a paired ratio of
1.055×, with 74 and 71 wins respectively.

The existing scalar chain's 147-byte leaf was byte-for-byte identical.
The paired ratio was 0.976× for both inputs. In a separate 41-pair
replay, the ratios were 0.979× and 0.971×.

[AS3 source tab replay](../../ide/as3/MEASURE.md#nested-x64-branches-in-the-as3-tab-replay)

### v0.2985. Typed calls and returns inside x64 forward regions

Explicit forward branches can inline same-domain public methods on verified
ordinary object receivers. The region can carry a numeric result through the callee's
return join and use it in the caller's next block. The compiler reserves work
for the longest path through the caller and its callees within the 4,096-work
quantum. The emitter charges only the ABC instructions on the executed path.

The inlined frame keeps fresh single-assignment locals as virtual registers.
It folds the compiler's compare, store and reload of a single-use Boolean
temporary into a machine branch. The emitter also omits a jump when the last
return falls through to the continuation and skips redundant signed coercion
of a known Int32 word.

For callback-free scalar regions the machine code writes only to the transfer
buffer. If it executed an inlined call, the runner checks the virtual method
bindings before publishing locals or work. If the check fails it discards the
scratch results and starts ordinary dispatch at the original PC. Paths that
bypass every call skip binding checks. Source debugging still enters the
callee through the VM and can inspect coerced arguments there.

The ABC checks cover both return paths, signed inputs, an unsigned result
past `INT32_MAX`, skipped and invalid receivers, every guest work cutoff and
a source breakpoint inside the callee. The stock compiler fixture exercises
both caller branches and the outer bypass in one movie.

[Admission](../src/avm2/register_jit/register_flow.cpp#L110) · [Inline predicates](../src/avm2/register_jit/register_inline_flow.cpp) · [Dispatch checks](../src/avm2/register_jit/register_loop_runtime.cpp) · [ABC tests](../tests/avm2_register_forward_calls.inc) · [AS3 source](../tests/fixtures/avm2/register_forward_calls/ForwardCalls.as3)

#### Long Release series on Linux x86‑64

Each workload used 101 alternating pairs against v0.2982 on an AMD EPYC
9V74. Each batch took seven timings per mode. The three call workloads used
12,000 calls after a setup call. The table gives medians of batch medians
in milliseconds. Guest results and work counts matched in every pair.

| Workload | Interpreter | Legacy stack JIT | x64 before → after | vs interpreter | vs stack |
| --- | ---: | ---: | ---: | ---: | ---: |
| Full compiler-generated AS3 with calls | 38.476 | 35.287 | 28.645 → 21.246 | 1.81× | 1.66× |
| Branch with an inlined call (ABC) | 21.738 | 20.870 | 18.104 → 12.502 | 1.74× | 1.67× |
| Bypass with no call (ABC) | 11.177 | 10.750 | 9.885 → 10.131 | 1.10× | 1.06× |
| Compiler-generated scalar control | 40.820 | 37.547 | 24.045 → 23.681 | 1.72× | 1.59× |

On the full SWF, register-region entries dropped from 81,008 to 48,004
with the same 1,623,205 guest work count. The median paired ratio was
1.353× with 97 wins. The native caller region spans both calls in 1,000
bytes of AMD64 code without a machine `call` instruction. On the ABC
call path the paired ratio was 1.446× with 98 wins and register entries
fell from 48,004 to 12,001. In the bypass-only case the paired ratio was
0.971×. The first implementation, which bound both calls at entry on
every path, measured 9.443 → 12.348 ms on that workload.
The paired ratios for the two existing scalar-chain inputs were 0.997×
and 0.996× with unchanged native entry counts.

Cold timings used 101 pairs of fresh processes. The total thread CPU
time in forward-region compilation was 0.121 → 0.092 ms in the median,
with four invocations of the compiler before and two after. A second
101-pair check measured 0.117 → 0.091 ms.

To reproduce the compiler-generated workload, use the built
`disvm_native_as3_movie` and `flashvm_tests_avm2_register_callee_bounds`
executables from the repository root.

```sh
fixture=flashVM/tests/fixtures/avm2/register_forward_calls
mkdir -p out
disvm_native_as3_movie out/ForwardCalls.swf "$fixture/ForwardCalls.as3" "$fixture/ScalarWorker.as3"
flashvm_tests_avm2_register_callee_bounds --benchmark-forward-swf out/ForwardCalls.swf
```

[AS3 source tab replay](../../ide/as3/MEASURE.md#typed-x64-calls-in-the-as3-tab-replay)

### v0.2989. Direct returns from x64 register methods

One bounded native region can cover the forward body of a callback-free
AVM2 method through its numeric or bare returns. The receiver scope prologue
still has its own ABC entry. Reachable numeric returns share one result
cell. The lowering applies the declared `int` or `uint` conversion on each
return path and preserves Number values including signed zero.

A completed region publishes the result directly to the invocation and
jumps to the native epilogue. Its numeric locals and comparison temporaries
need no frame writeback. Entry guards preserve the ordinary instruction
path for failed dispatch, insufficient work or source debugging. Worker
control retains the checkpoint at method exit.

The ABC fixture exercises both early returns, signed and unsigned result
coercions, bare returns, exact work limits and a source breakpoint at
`return` with the updated local visible. Indexed reads keep their ordinary
entry and resume rules. The container fixture covers the case where a key
changes before the lookup in a return arm.

The x64 change was measured against v0.2985 in 121 alternating pairs per
workload. Each timing for the SWFs and forward-call fixtures covers 12,000
calls. Times are medians in milliseconds. Speedup columns show the new
register JIT against the new interpreter and stack JIT, and the median of
the paired register JIT ratios against v0.2985.

| Workload | Interpreter, ms | Stack JIT, ms | x64 before → after, ms | Against interpreter / stack | Paired x64 speedup | Faster pairs |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Compiled `ForwardCalls.swf` | 37.390 | 34.460 | 20.918 → 17.621 | 2.12× / 1.96× | 1.192× | 118 / 121 |
| Compiled nested branches | 39.564 | 36.340 | 23.223 → 19.080 | 2.07× / 1.90× | 1.217× | 117 / 121 |
| ABC forward call taken | 21.606 | 21.544 | 12.370 → 11.378 | 1.90× / 1.89× | 1.082× | 110 / 121 |
| ABC forward call skipped | 10.646 | 10.538 | 9.789 → 8.773 | 1.21× / 1.20× | 1.111× | 115 / 121 |

Native entries on the compiled nested-branch workload fell from 84,009
to 60,005. The compiled `ForwardCalls.swf` kept 48,004 native entries. A
representative method region had two guarded inline callees and 1,003 bytes
of x64 code without a machine `call` instruction. Across 121 pairs of
fresh processes, median thread CPU time for the two forward compilation
passes was 0.092537 → 0.089292 ms.

[Selection](../src/avm2/register_jit/register_return_body.inc) · [Flow](../src/avm2/register_jit/register_flow.cpp) · [Exit routing](../src/avm2/native.cpp) · [Result publication](../src/avm2/register_jit/register_loop_runtime.cpp) · [Method return fixture](../tests/avm2_register_method_returns.inc)

[AS3 source tab replay](../../ide/as3/MEASURE.md#direct-x64-returns-in-the-as3-tab-replay)

### v0.2994. Counted loops inside returning x64 methods

One numeric region can now execute a method from its entry to its result,
including disjoint counted loops. The compiler shares the induction proof
with the existing inliner. It recognizes ascending tests at the top or
bottom of a loop and positive counters that decrement to zero. A count can
depend on exact signed integer inputs that the body leaves unchanged.
It also recognizes the AS3 compiler's forward test with an unconditional
back edge. It follows temporary copies in the scalar IR to find the original
counter, upper bound and unit step. A proved bytecode step can lower to
Int32 and the allocator gives repeatedly tested input limits register homes
before it assigns homes to one-time entry locals.

Before machine entry, the runtime evaluates any input-dependent bound and
reserves at most 4096 guest instructions to finish the return. The machine
back edge needs no call or separate per-iteration budget test. The method
charges the instructions of the blocks it actually visits, including the
final test and return. A failed count or insufficient budget reaches the
existing loop gates, which can suspend at a loop checkpoint, and ABC
dispatch. A source breakpoint reaches the real activation with its loop
locals visible.

[Count proof](../src/avm2/register_jit/register_inline_counted.cpp) · [Header tests in scalar IR](../src/avm2/register_jit/register_header_count.inc) · [Path work](../src/avm2/register_jit/register_counted_flow.inc) · [Runtime entry](../src/avm2/register_jit/register_loop_runtime.cpp) · [Regression tests](../tests/avm2_register_counted_returns.inc)

Run the same workload with the built AS3 compiler and VM regression runner.
The runner warms the method and checks its guest work and trace result in
all three modes. Run from the repository root.

```sh
fixture=flashVM/tests/fixtures/avm2/register_counted_returns
mkdir -p out
disvm_native_as3_movie out/CountedReturns.swf "$fixture/CountedReturns.as3"
flashvm_tests_avm2_register_callee_bounds --benchmark-counted-swf out/CountedReturns.swf
flashvm_tests_avm2_register_callee_bounds --benchmark-counted-return fixed
flashvm_tests_avm2_register_callee_bounds --benchmark-counted-return input
```

The Release series on Linux x86‑64 isolated the JIT changes against
v0.2990. Each timing covers the same 6,000 calls per mode. Each pair
alternated build order and used the median of seven warm timings. The
runner checked the result and work count for every timing.

| Workload | Pairs | Interpreter, ms | Stack JIT, ms | x64 before → after, ms | x64 vs interpreter / stack | Paired x64 speedup | Faster pairs |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| ABC, fixed bound | 161 | 26.960 | 24.857 | 5.867 → 4.476 | 6.02× / 5.55× | 1.327× | 133/161 |
| ABC, argument bound | 161 | 34.337 | 32.143 | 7.811 → 5.651 | 6.08× / 5.69× | 1.383× | 140/161 |
| Compiler-generated `CountedReturns.swf` | 121 | 141.361 | 125.092 | 58.431 → 19.042 | 7.42× / 6.57× | 3.059× | 121/121 |

In the compiled SWF the count of register-region entries fell from
237,029 to 24,004. A checked native loop took 83 bytes. The counter,
accumulator, and upper bound stayed in GPRs across the loop body and
back edge. Across 161 pairs of fresh processes, median thread CPU for
register-region compilation of the test method was 0.011671 → 0.132429 ms.

[AS3 source tab replay](../../ide/as3/MEASURE.md#x64-counted-loops-in-the-as3-tab-replay)

### v0.2998. Early exits from x64 counted loops

The register compiler can emit one returning region for a scalar counted
loop with a test before its body and forward branches for `break`,
`continue` and `return`. It proves that the upper bound stays invariant
and that each path to the single back edge advances the counter by one.
The branch graph accounts for the longest path that repeats the loop and
the longest path that leaves it separately. The entry guard sums the
repeating visits and allows one exit. A loop with zero iterations reserves
the failed test and its suffix.

The native code charges only the ABC blocks it visits. If the bound exceeds
the budget or the 4096-instruction quantum, dispatch can still enter
eligible smaller regions. An armed source stop can reach the original
activation with the counter and accumulator at that instruction. Tests
compare all work cutoffs of a branched method, both quantum boundaries and
the case where an expensive exit is unreachable because the trip count is
zero.

[Count proof](../src/avm2/register_jit/register_header_count.inc) · [Path work](../src/avm2/register_jit/register_counted_paths.inc) · [Budget evaluation](../src/avm2/register_jit/register_budget.cpp) · [Regression tests](../tests/avm2_register_counted_returns.inc)

From the repository root, use the built AS3 compiler and regression runner.

```sh
fixture=flashVM/tests/fixtures/avm2/register_counted_returns
mkdir -p out
disvm_native_as3_movie out/CountedLoopExits.swf "$fixture/CountedLoopExits.as3"
disvm_native_as3_movie out/CountedReturns.swf "$fixture/CountedReturns.as3"
flashvm_tests_avm2_register_callee_bounds --benchmark-counted-exits-swf out/CountedLoopExits.swf
flashvm_tests_avm2_register_callee_bounds --benchmark-counted-swf out/CountedReturns.swf
```

The Release series on Linux x86‑64 compared the JIT changes with v0.2994.
Build order alternated within each pair. A sample is the median of seven
warmed timings in each mode. Every timing checks the trace and the same
guest work count for its workload.

| Workload | Pairs | Interpreter, ms | Stack JIT, ms | x64 before → after, ms | x64 vs interpreter / stack | Paired x64 speedup | Faster pairs |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `CountedLoopExits.swf`, 3,000 calls | 161 | 57.901 | 54.852 | 28.679 → 11.451 | 5.06× / 4.79× | 2.429× | 161/161 |
| `CountedReturns.swf`, 6,000 calls | 121 | 142.543 | 120.837 | 18.615 → 18.902 | 7.54× / 6.39× | 0.992× | 58/121 |

The compiler emits one entry for the `count` method in `CountedLoopExits.swf`
through both returns. Register-region entries across that workload fell
from 118,525 to 12,004. The control recorded 24,004 entries on both builds.
In 161 fresh-process pairs for a smaller branched ABC method, median thread
CPU for register-region compilation was 0.362 → 0.187 ms. The returning
machine region of that smaller method occupied 300 bytes.

[AS3 source tab replay](../../ide/as3/MEASURE.md#early-x64-loop-exits-in-the-as3-tab-replay)

### v0.3000. General scalar loops in returning x64 methods

The x64 compiler can emit one returning region for a scalar method whose
trip counts depend on values computed inside the body. The compiler walks
the reachable control flow, including destinations reachable only by
backwards edges. It intersects executed local definitions at joins to
find the inputs that require guards. Each backward destination reserves
the longest forward passage until the next backward edge or return.
The machine code charges only the ABC blocks it executes.

The leaf uses the existing 4096-instruction checkpoint quantum. If it
cannot reserve the next passage, it reports its original ABC instruction
and publishes the locals that were actually written. Numeric stores track
whether they executed. Materialized Booleans retain their last executed
value. The dispatcher can use smaller native regions from that position.
Source breakpoints execute in the original activation. Proved-count
methods keep their single reservation before native entry.

The strict test covers every budget cutoff in a short backwards-entry
loop. Two long variants suspend after 4086 or 4088 guest instructions
and check that the continuation sees either the updated local or the
original argument. Both variants match the interpreter's result and
total work.

[Graph verification](../src/avm2/register_jit/register_sliced_flow.inc) · [Native checks](../src/avm2/register_jit/register_flow_x64.cpp) · [Frame transfer](../src/avm2/register_jit/register_loop_execute.inc)

From the repository root, build the SWF with the AS3 compiler and pass it
to the regression runner.

```sh
mkdir -p out
disvm_native_as3_movie out/GeneralLoopReturns.swf flashVM/tests/fixtures/avm2/register_general_loops/GeneralLoopReturns.as3
flashvm_tests_avm2_register_callee_bounds --benchmark-general-loops-swf out/GeneralLoopReturns.swf
```

The compiled `fold` method has a 1767-byte x64 leaf covering instructions
2 through 111 and one continuation at the loop header. The benchmark
checks the trace result and 2,560,748 guest instructions across 3000 calls.
Register-region entries fell from 98,656 to 13,001.

The Release series on Linux x86‑64 compared against v0.2998. Build order
alternated in each pair. The runner took the median of seven warm
measurements for each build and mode and checked the trace and guest work
on each run. Both builds recorded 24,004 register-region entries in the control.

| Workload | Pairs | Interpreter, ms | Stack JIT, ms | x64 before → after, ms | x64 vs interpreter / stack | Paired x64 ratio | Faster pairs |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `GeneralLoopReturns.swf`, 3000 calls | 181 | 92.573 | 86.848 | 35.101 → 11.719 | 7.90× / 7.41× | 2.954× | 181/181 |
| `CountedReturns.swf`, 6000 calls | 141 | 141.463 | 124.066 | 19.023 → 19.402 | 7.29× / 6.40× | 0.981× | 61/141 |

Across 121 pairs of fresh processes, median thread CPU for compiling
register regions of `fold` rose from 0.211 to 0.310 ms.

[AS3 source tab replay](../../ide/as3/MEASURE.md#general-x64-loops-in-the-as3-tab-replay)

### v0.3003. Native re-entry after x64 loop checkpoints

The register compiler adds an entry route from the native prologue to
each backward destination. One invocation keeps its scalar transfer
cells across all native passages. The first entry validates its inputs.
Subsequent entries reload the live local homes and enter the block
identified by the previous passage. Each block charges the original ABC
work. The passage remains bounded by 4096 guest instructions.

On suspension the leaf synchronizes executed writes to the original
activation before polling the worker, collector and debugger. When the
next passage fails admission or an observer requests ordinary execution,
dispatch resumes before the saved ABC instruction. A failed admission
charges no guest work. The original source-debug path can inspect the
real activation.

The strict tests cover two different backward destinations, a retained
Boolean, exact cutoff after a full passage, cancellation at the second
native checkpoint, and a pause followed by an ABC step. The longer
compiler test checks a trace result of 154525 and 2,028,104 guest
instructions. A gate probe saw all 33 calls including warmup return
through their initial native gate, with up to 62,510 guest instructions
executed during one gate call.

[Entry routes](../src/avm2/register_jit/register_flow_x64.cpp) · [Passage runtime](../src/avm2/register_jit/register_loop_resume.inc) · [Continuation tests](../tests/avm2_register_general_returns.inc)

The AS3 workload repeatedly calls a scalar method long enough to execute
several native passages per call. Build and run it from the repository root.

```sh
mkdir -p out
disvm_native_as3_movie out/LongGeneralLoopReturns.swf flashVM/tests/fixtures/avm2/register_general_loops/LongGeneralLoopReturns.as3
disvm_native_as3_movie out/GeneralLoopReturns.swf flashVM/tests/fixtures/avm2/register_general_loops/GeneralLoopReturns.as3
flashvm_tests_avm2_register_callee_bounds --benchmark-long-general-loops-swf out/LongGeneralLoopReturns.swf
flashvm_tests_avm2_register_callee_bounds --benchmark-general-loops-swf out/GeneralLoopReturns.swf
```

The Release series on Linux x86‑64 compared against v0.3000. The order
of the two builds alternated. Each build and mode provided a median of
seven warm runs checked for trace and guest work.

| Workload | Pairs | Interpreter, ms | Stack JIT, ms | x64 before → after, ms | x64 vs interpreter / stack | Paired x64 ratio | Faster pairs |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `LongGeneralLoopReturns.swf`, 32 calls | 181 | 74.294 | 66.283 | 21.727 → 2.100 | 35.39× / 31.57× | 9.662× | 181/181 |
| `GeneralLoopReturns.swf`, 3000 calls | 141 | 92.383 | 88.054 | 12.238 → 11.979 | 7.71× / 7.35× | 1.003× | 71/141 |

Register-region entries including warmup fell from 72,393 to 614 in
the long workload and from 13,001 to 12,011 in the control.

Across 121 pairs of fresh processes, median thread CPU for building
the long workload's `fold` regions was 0.506 → 0.503 ms. The median
of the paired before/after ratios was 0.973×.

[AS3 source tab replay](../../ide/as3/MEASURE.md#native-loop-re-entry-in-the-as3-tab-replay)

### v0.3008. Numeric field updates in x64 methods

A returning region can cover a forward method or a general loop that
reads and writes numeric instance slots. A fixed slot or a resolved
public property can come from `this` or a typed argument. The compiler
can inline a checked method with forward branches, including branches
that skip a write. It reserves the longest caller and callee path at
each backward destination. The 4096-instruction budget pays only for
blocks actually executed.

The allocator prefers changed fields over temporary locals in GPRs and
XMM registers. An executed store sets a flag at the write site, including
inside an inlined branch. The VM commits these fields before each
checkpoint and on return. Locals written exclusively by the same outer
block share one execution flag. If two receivers could name the same
slot, machine loads and stores access the slot in program order.

After a checkpoint the VM resolves receivers, slots and virtual targets
again. It reloads the field values before re-entry. A failed guard resumes
ABC at the saved destination. A test changes a Number to a fractional
value while the native loop expects Int32. The original handler performs
the conversion and the final total is 1110. Another passes a null receiver
and checks that the caller's catch sees a single prior increment.
Methods containing their own exception handlers, dynamic properties,
unmaterialized writable slots and cyclic inline callees still use the
ordinary dispatcher or smaller eligible regions.

[Admission and work](../src/avm2/register_jit/register_sliced_flow.inc) · [Register allocation](../src/avm2/register_jit/register_mixed_locations.inc) · [Machine guards](../src/avm2/register_jit/register_flow_x64.cpp) · [Writeback](../src/avm2/register_jit/register_loop_execute.inc) · [Re-entry](../src/avm2/register_jit/register_loop_resume.inc) · [Slot tests](../tests/avm2_register_sliced_fields.inc) · [Budget and catch tests](../tests/avm2_register_field_exits.inc)

Build the two AS3 workloads and the scalar control from the repository
root with the AS3 compiler and the [test runner](../tests/avm2_register_callee_bounds.cpp)
on PATH. The [worker](../tests/fixtures/avm2/register_general_loops/FieldLoopWorker.as3)
runs 512–540 iterations per call. Each script warms the method once
before the timed calls and checks its result together with the final field.

```sh
fixture=flashVM/tests/fixtures/avm2/register_general_loops
mkdir -p out
disvm_native_as3_movie out/FieldLoopReturns.swf "$fixture/FieldLoopReturns.as3" "$fixture/FieldLoopWorker.as3"
disvm_native_as3_movie out/FieldCallLoopReturns.swf "$fixture/FieldCallLoopReturns.as3" "$fixture/FieldLoopWorker.as3"
disvm_native_as3_movie out/LongGeneralLoopReturns.swf "$fixture/LongGeneralLoopReturns.as3"
flashvm_tests_avm2_register_callee_bounds --benchmark-field-loops-swf out/FieldLoopReturns.swf
flashvm_tests_avm2_register_callee_bounds --benchmark-field-call-loops-swf out/FieldCallLoopReturns.swf
flashvm_tests_avm2_register_callee_bounds --benchmark-long-general-loops-swf out/LongGeneralLoopReturns.swf
```

The paired Linux x86‑64 Release series isolated the JIT changes on
v0.3004. Build order alternated. Each sample is the median of seven
warm timings with matching trace and guest work. The paired ratio
is the median of the previous x64 time divided by the new time in
each pair.

| Workload | Pairs | Interpreter, ms | Stack JIT, ms | x64 before → after, ms | x64 vs interpreter / stack | Paired x64 ratio | Faster pairs |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `FieldLoopReturns.swf`, 16 calls | 181 | 47.7997 | 45.4296 | 15.8223 → 0.9602 | 49.78× / 47.31× | 16.181× | 181/181 |
| `FieldCallLoopReturns.swf`, 8 calls | 181 | 43.4435 | 43.6225 | 19.2770 → 0.5535 | 78.49× / 78.81× | 34.573× | 181/181 |
| `LongGeneralLoopReturns.swf`, 32 calls | 81 | 60.5871 | 54.0187 | 1.7771 → 1.8167 | 33.35× / 29.73× | 0.983× | 32/81 |

Including warmup, the two new workloads executed 818,974 and 618,406
guest instructions, returning trace values 56690 and 10550. Register
region entries fell from 26,887 to 264 and from 36,767 to 187.
A separate entry probe confirmed 17/17 and 9/9 returns through the
original gate. A single gate invocation covered up to 49,438 and
74,008 guest instructions across repeated checkpoints.

The scalar control retained 614 entries. Sharing write flags reduced
its method code from 1846 to 1678 bytes and transfer cells from 70 to
46. The slowdown recurred in a separate x64-only series. Over 181 pairs
the median rose from 1.812 to 1.870 ms with a paired ratio of 0.986×.
A third check rotated all six orderings of three builds. Across 180
triples, medians were 2.065 ms initially, 2.109 ms before flag sharing
and field prioritization and 2.077 ms after. The cause of the slowdown
relative to the baseline remains open.

The timing harness suspended GC. A separate full-GC run preserved
trace, guest work and register entries for both new programs. It also
checked cancellation and re-entry refusal.

Across 121 pairs of fresh processes per scenario, median thread CPU
for register-region compilation rose from 0.371 to 0.462 ms for direct
writes and from 0.398 to 0.513 ms for writes through a call.

[AS3 tab replay](../../ide/as3/MEASURE.md#numeric-field-updates-in-the-as3-tab-replay)

### v0.3013. Indexed returns and integer copies on x64

A returning region can cover a forward method or an entire general loop
with numeric reads and writes through Array and numeric Vector. Numeric
Dictionary reads are supported. A declared `Vector.<Number>` uses the
element buffer directly. Other supported containers use checked numeric
helpers. The VM renews the views after a host checkpoint. Rooted parameter
copies from the entry block or the same block can supply a receiver.
For these copies the generated code records a parameter ordinal. The VM
publishes the actual reference with the local write barrier.

An index guard can fail after a local store, an object update or a typed
call. The VM publishes only executed writes. The cold exit refunds the
remaining ABC instructions and unexecuted straight-line call work in
the block. It resumes ordinary execution at the start of the pure key or
store expression with the operand stack empty. The outcome distinguishes
this exit from a budget stop at the very same PC. A hole, an invalid
element or a change to the vector length can therefore reach the usual
dynamic handler without repeating a preceding effect.

The compiler follows dependencies between local copies. A possible
non-word definition on any incoming path removes the word representation
from dependent copies, including cycles. Inside a straight block each
read after a write can use its defining virtual value. A Number sum or
difference of two signed words fits in 33 signed bits. Its conversion can
use the low word of a direct 64-bit truncation while other uses retain
the full Number. This reduces the long scalar method from 1678 to 665
machine bytes. Its number of register entries stays at 614.

[Key expressions and aliases](../src/avm2/register_jit/register_dictionary.cpp) ·
[Exit accounting](../src/avm2/register_jit/register_dictionary_x64.cpp) ·
[Resume](../src/avm2/register_jit/register_loop_resume.inc) ·
[Copy analysis](../src/avm2/register_jit/register_sliced_values.inc) ·
[Value lanes](../src/avm2/register_jit/register_mixed_locations.inc)

The [indexed tests](../tests/avm2_register_sliced_indices.inc) force a
Vector relocation, shrink it to zero, request cancellation and check
calls on both sides of a failed access. The [word tests](../tests/avm2_register_sliced_words.inc)
keep the original Number and the wrapping Int32 alive together. The
[container](../tests/avm2_register_containers.cpp) and [Dictionary](../tests/avm2_register_dictionary.cpp)
checks compare the original error, output and work at every short cutoff.

#### Reproduce the Array and Vector series

Build the [Array program](../tests/fixtures/avm2/register_general_loops/IndexedLoopReturns.as3)
from the repository root with the same AS3 compiler as the preceding
series. The program updates eight elements, alternates between two
branches and checks the final sum and two stored elements. The Vector
case assembles a SWF in memory. Each of its twelve timed calls performs
1536 updates through two aliases. Both tests warm the method once.

```sh
fixture=flashVM/tests/fixtures/avm2/register_general_loops
mkdir -p out
disvm_native_as3_movie out/IndexedLoopReturns.swf "$fixture/IndexedLoopReturns.as3"
flashvm_tests_avm2_register_callee_bounds --benchmark-indexed-loops-swf out/IndexedLoopReturns.swf
flashvm_tests_avm2_register_callee_bounds --benchmark-indexed-vector
flashvm_tests_avm2_register_callee_bounds --require-register-callee-bounds
```

The Linux x86‑64 Release comparison isolated the JIT changes on v0.3008.
Each test used 201 alternating pairs of builds, with seven checked warm
runs per mode and build in each pair. The table gives medians of the
seven-run medians. Paired x64 speedup is the median of the 201 ratios
before/after. The five tests total 42,210 timed runs with GC suspended.

| Test | Interpreter, ms | Stack JIT, ms | Register x64 before → after, ms | Speedup over interpreter / stack | Paired x64 | Pairs won |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Array | 22.2808 | 19.3581 | 13.2191 → 0.5450 | 40.88× / 35.52× | 24.149× | 201 |
| `Vector.<Number>` | 18.2365 | 16.3431 | 6.0561 → 0.1418 | 128.61× / 115.25× | 40.879× | 201 |
| Long scalar loop | 61.3877 | 53.6022 | 1.8153 → 0.7602 | 80.75× / 70.51× | 2.364× | 201 |
| Field | 48.4900 | 45.7909 | 0.9512 → 0.5390 | 89.96× / 84.96× | 1.787× | 194 |
| Field through a call | 44.6049 | 44.0867 | 0.5494 → 0.3799 | 117.41× / 116.05× | 1.453× | 186 |

Including warmup, the Array and Vector cases respectively returned
5800425 and 39936 with 724,904 and 329,689 guest instructions.
Region entries dropped from 27,220 to 224 and 19,968 to 91.
All 13 Array invocations returned through their original machine entry,
up to 57,553 guest instructions per invocation across several checkpoints.
A separate full GC run preserved output and guest work in all three modes
for all four AS3 programs. It also checked buffer relocation, cancellation
and index failures.

For each AS3 case 121 fresh process pairs measured thread CPU time
in region compilation. Medians in milliseconds were 0.443 → 0.147 for
Array, 0.419 → 0.412 for the scalar loop, 0.483 → 0.495 for the direct
field and 0.517 → 0.534 for the inlined call.

[AS3 tab replay](../../ide/as3/MEASURE.md#indexed-methods-in-the-as3-tab-replay)

### v0.3020. Direct pane calls and local transfers on x64

The [method plan](../src/avm2/register_jit/register_direct_plan.inc) recognizes a
public call whose receiver and arguments come from locals. [Four pane
operations](../src/styxrpc/player_view_avm2_panes.inc) share a
[typed entry](../src/avm2/pane_call.h). The `repaintCameraPane` and
`repaintRetainedPanes` methods take an object pointer. The `stampProjectRows`
and `stampSourceGutter` methods also take a numeric revision. The interpreter
and stack JIT supply tagged values through the [adapter](../src/avm2/pane_call.inc).

The [register JIT helper](../src/avm2/register_jit/register_direct_runtime.inc#L177)
borrows the rooted locals. On Linux x86‑64 the request travels in RDX,
the revision in XMM0 and the status and decision return together in RAX.
This avoids ABC argument pushes, the argument vector snapshot and a stack
result. A forward branch or discard consumes the raw reply. A visible
local receives a tagged value through the write barrier. The AS3 request
itself remains a managed object. Arbitrary AS3 methods and Graphics
primitives are outside this calling convention.

Every entry checks the terminal, visible method, adapter identity, types
and budget. A replacement, an attached debugger, a VM poll or a different
call shape keeps the original labels available. Crash diagnostics see
the call position. An error after entry never retries the drawing operation.
The consumer pays its own work charge after the native operation.
[Local transfers](../src/avm2/register_jit/register_direct_runtime.inc#L30)
combine two to eight load/store pairs even in methods without drawing.
They preserve dependent writes and never cross a 64-instruction VM poll.

#### Reproduce the series

Run these commands in a Release build with the register JIT enabled.
The [fixture](../tests/avm2_register_draw.inc) builds the SWF in memory.
After warmup it times 2048 request/stamp pairs without scene capture or
rasterization. The first variant stores the reply and the second branches
on it. The third command requires actual x64 entries. It checks rebinding,
late failure, nested work charges, a source stop with local inspection and
every short instruction cutoff.

```sh
flashvm_tests_avm2_register_callee_bounds --benchmark-pane-local
flashvm_tests_avm2_register_callee_bounds --benchmark-pane-branch
flashvm_tests_avm2_register_callee_bounds --require-register-callee-bounds
```

The numeric baseline is v0.3016 with the same adapter linked into the
test terminal for the older VM. Each workload alternated builds across 201
pairs with seven warm measurements per mode and build, totaling 59,094
measurements with GC suspended. The table uses the median of each group of
seven, then the median across pairs. Paired x64 is the median of the
within-pair before/after ratios. Other checks shared the host during part
of the run. Compare variants within each row.

| Workload | Interpreter, ms | Stack JIT, ms | Register x64 before → after, ms | Over interpreter / stack | Paired x64 | Pairs won |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Pane local | 15.8380 | 15.7102 | 15.7466 → 2.0281 | 7.81× / 7.75× | 6.039× | 201 |
| Pane branch | 23.9871 | 23.6827 | 23.9512 → 2.2450 | 10.68× / 10.55× | 4.630× | 201 |
| General loop | 66.8990 | 59.6002 | 0.8496 → 0.8349 | 80.13× / 71.39× | 0.992× | 92 |
| Fields | 45.3476 | 42.7235 | 0.5370 → 0.5204 | 87.14× / 82.10× | 1.024× | 143 |
| Fields with call | 42.5433 | 43.0742 | 0.3814 → 0.3799 | 111.99× / 113.38× | 1.022× | 117 |
| Array | 50.6627 | 45.4092 | 0.6152 → 0.6513 | 77.79× / 69.72× | 0.953× | 81 |
| Vector | 27.6380 | 25.0052 | 0.1776 → 0.1765 | 156.59× / 141.67× | 0.999× | 94 |

The pane variants charged 40,984 and 45,080 work units. Each executed
3,841 direct calls including warmup. Poll boundaries kept 256 calls on the
ordinary path. A separate single-core control for the local result rotated
all six orders of three builds 34 times each. The x64 medians for baseline,
transfers only and both changes were 6.7332, 6.4885 and 1.4299 ms. Adding the direct
call to transfers gave a paired speedup of 4.4608×.
[Tab timings](../../ide/as3/MEASURE.md#direct-pane-calls-in-the-as3-tab-replay)
include the UI and raster work.

A single-core repeat of Array in register JIT mode alone gave medians
of 0.5304 → 0.5358 ms across 201 pairs. The median paired ratio was
0.993×. All runs preserved 724,904 work units, 224 register entries
and the checksum. The small slowdown persisted. Its cause is still open.

### v0.3026. Numeric Graphics calls on x64

The [planner](../src/avm2/register_jit/register_direct_plan.inc) groups
a local receiver, numeric locals or literals and a public call. `callpropvoid`
continues immediately. A `callproperty` result may be discarded, stored in a
local or consumed by a forward conditional.
The [x64 entry](../src/avm2/register_jit/register_direct_runtime.inc#L177)
borrows the existing frame values without copying operands through the AVM2
stack or building an [`FVM_Value`](../include/flashvm/value.h#L26) array. On Linux x86‑64 System V the
[shared function](../src/avm2/graphics_shapes.cpp#L324) receives up to eight
`double` arguments in XMM0–XMM7. Validation still uses a temporary array of
numbers on the CPU stack. These operations return `void`, so only a visible
local store needs an `undefined` value.

The [ordinary adapter](../src/avm2/graphics_numeric.inc) uses the same
implementation for exact numbers. The [table](../src/avm2/graphics_methods.inc)
covers 13 names. They are `clear`, `beginFill`, `endFill`, `lineStyle` with
0–3 arguments, `moveTo`, `lineTo`, `curveTo`, `cubicCurveTo` from SWF 13,
`drawRect`, `drawCircle`, `drawEllipse`, `drawRoundRect` and `drawRoundRectComplex`.
The [binding guard](../src/standard/movieclip_pen_entry.inc#L23) covers all
methods required by the shape. A primitive validates the complete plan before
mutation and sends its points to the [MovieClip pen](../src/standard/movieclip_pen_commands.inc#L11)
without boxing each command. Failure restores the cursor, path lengths and
bounds. A call that has already started is never retried.

Conversions, version and argument mismatches, prototype changes, debugging
and crossing a VM poll retain ordinary dispatch. The
[test](../tests/avm2_register_graphics.inc) checks ten scenarios at every
instruction cutoff, errors 1063, 1069 and 2004, entry counts and replacement
callbacks. With AGG it compares pixels for a mixed contour and each of five
primitives separately. A separate check of eight scenes produced the same
RGBA bytes across both builds and all three modes.

All 24 JIT and FRE checks passed. Of 222 additional tests, 210 passed and
ten skipped without external SWF fixtures. Both failures also reproduced
on v0.3020. After [rendering a snapshot](../tests/movieclip_render_snapshot.cpp#L193)
the work counter was 0 instead of 71. The [hairline test](../tests/movieclip_round_bounds_hairline.cpp#L23)
observed a left bound of 2 instead of 1.5.

#### Measurements

Linux x86‑64 Release against v0.3020. Each of seven workloads alternated
builds over 201 pairs with seven warm measurements per build and mode,
59,094 measurements with GC suspended. Times are medians of the groups
of seven followed by the median across pairs. Paired x64 is the median
of the within-pair old/new time ratios. Work counts matched. Drawing
includes retained path allocation and excludes rasterization. Other checks
ran on separate cores of the same host.

| Workload | Interpreter, ms | Stack JIT, ms | Register x64 before → after, ms | Over interpreter / stack | Paired x64 | Pairs won |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 128 contours | 2.1802 | 2.1181 | 2.4447 → 1.0343 | 2.11× / 2.05× | 2.404× | 201/201 |
| 16 sets of 5 shapes | 0.9839 | 0.9171 | 1.1085 → 0.7552 | 1.30× / 1.21× | 1.450× | 181/201 |
| Pane local | 7.5115 | 7.3129 | 1.6882 → 1.7393 | 4.32× / 4.20× | 0.981× | 92/201 |
| Pane branch | 7.4104 | 7.0760 | 1.6202 → 1.6351 | 4.53× / 4.33× | 0.997× | 97/201 |
| Vector | 17.1978 | 15.7879 | 0.1408 → 0.1407 | 122.23× / 112.21× | 1.002× | 112/201 |
| Array | 22.8920 | 19.5716 | 0.5606 → 0.5535 | 41.36× / 35.36× | 0.993× | 92/201 |
| General loops | 63.0303 | 55.6065 | 0.8022 → 0.8179 | 77.06× / 67.99× | 0.991× | 99/201 |

Contours entered 835 direct regions for 4,512 work units. Shapes entered
119 for 768 units. The five control workloads retained their entry counts.
Storing a pane reply in a local was slightly slower. A separate run disabled
only Graphics site selection in the same binary while retaining the new pen.
Another 16,884 measurements with the same protocol gave
1.9127 → 0.9104 ms for contours (paired 2.091×)
and 0.8291 → 0.6720 ms for shapes (1.232×).
[Warm tabs](../../ide/as3/MEASURE.md#numeric-graphics-calls-in-the-as3-tab-replay)
reuse the retained image.

```sh
flashvm_tests_avm2_register_callee_bounds --benchmark-graphics-lines
flashvm_tests_avm2_register_callee_bounds --benchmark-graphics-shapes
flashvm_tests_avm2_register_callee_bounds --require-register-callee-bounds
```

### v0.3030 · Arithmetic in x64 Graphics arguments

The [planner](../src/avm2/register_jit/register_direct_plan.inc) groups coordinate arithmetic with the call. Each of up to eight arguments can include one `+`, `-`, `*` or `/` on two locals or constants. The receiver must be a local. The [native helper](../src/avm2/register_jit/register_direct_runtime.inc) guards numeric inputs and evaluates the expressions without intermediate AVM2 stack values. Strings and dynamic operations retain ordinary execution. Entry boundaries, debugger stops and work accounting still apply.

The [expression test](../tests/avm2_register_graphics.inc) with `--benchmark-graphics-expressions` ran 201 alternating pairs on Linux x64 Release. Median milliseconds were 2.3815 / 2.2590 / 1.1278 for interpreter, stack and register JIT. The previous register median was 1.8211 ms. The paired median speedup was 1.625× with 183 wins. Direct regions rose from 369 to 807 at the same 6304 work units. See the separate [tab measurements](../../ide/as3/MEASURE.md).

### v0.3039 · Graphics expressions in XMM registers

The [planner](../src/avm2/register_jit/register_direct_plan.inc) identifies numeric argument trees for a local receiver. The [x64 emitter](../src/avm2/register_jit/register_draw_x64.inc) loads constants and guarded Numbers, evaluating nested `+`, `-`, `*` and `/` in XMM0–7 in source order without intermediate AVM2 stack values. Leaves of one method share an executable mapping. The [call handler](../src/avm2/register_jit/register_direct_runtime.inc) takes the final doubles through a private array. Direct transfer from a preceding numeric region remains open.

Register pressure, rebindings, metatables, other types, debugger stops and poll boundaries retain ordinary execution. [Tests](../tests/avm2_register_graphics.inc) check pixels and outcomes at every work cutoff.

Linux x64 Release ran 301 alternating pairs for each of eight workloads, 14,448 measurements across all modes. For `flashvm_tests_avm2_register_callee_bounds --benchmark-graphics-chains` (128 contours), interpreter, stack and register JIT medians were 2.4183 / 2.2920 / 1.2106 ms. The previous register version took 1.8742 ms. Median paired speedup was 1.566× with 271 wins. Direct entries rose from 369 to 775 at the same 8352 work units. Simple pairs yielded 0.995×. [Tabs](../../ide/as3/MEASURE.md) were measured separately.

### v0.3050 · Forwarding coordinates and reusing a display pen

The [planner](../src/avm2/register_jit/register_direct_plan.inc) joins adjacent numeric assignments to a Graphics call. For example, in `x = w / 2; y = x - 4; shape.graphics.lineTo(x, y)` the division and subtraction each run once. The [emitter](../src/avm2/register_jit/register_draw_x64.inc) passes x and y from XMM8–15 through a private double array. It preserves operand order, skips Number conversion on guarded Numbers, flips the sign bit for unary minus and reuses checked inputs. No intermediate value enters the AVM2 operand stack.

The [receiver](../src/avm2/display_types.cpp) can be a local pen or the public graphics property of a native Shape, Sprite or MovieClip. First use, authored instances, type mismatches, rebinding, debugger stops and poll crossings preserve ordinary execution. The [call handler](../src/avm2/register_jit/register_direct_runtime.inc) validates all arguments before any write. After charging ABC work it publishes only the last values through the local write barrier, then calls Graphics exactly once. An independent entry remains at the receiver.

[Tests](../tests/avm2_register_graphics.inc) compare pixels, results, exceptions and work at every instruction cutoff. Two [Contour.as breakpoints](../tests/avm2_register_callee_bounds.cpp) check the frame between assignments and before the getter. A [local handler](../tests/avm2_register_graphics_body.inc) covers just the call with an infinite coordinate and reads both results after the exception. In PenDeopt an early write would divide twice after a late guard failure. In a separate instrumented run, the combined entry handled 88 of 128 contours for a local pen and 84 through graphics. All other candidates crossed a VM poll.

Linux x64 Release, 501 pairs per workload, 18,036 measurements. Builds alternated within each mode with a common driver and rotating mode order. Both builds used v0.3044 to isolate the change. The IDE build ran concurrently. Times are medians in ms. The final column is the median paired ratio of previous to current register JIT.

| Workload | Interpreter | Stack | Register | Previous register | Paired |
|---|---:|---:|---:|---:|---:|
| forward | 2.2239 | 2.1706 | 1.1417 | 1.1886 | 1.039× |
| display | 3.9402 | 3.8684 | 1.4349 | 3.5570 | 2.486× |
| chains | 2.3060 | 2.2403 | 1.2166 | 1.2045 | 0.991× |
| expressions | 2.2171 | 2.1606 | 1.1437 | 1.1288 | 0.983× |
| lines | 2.1057 | 2.0702 | 1.0774 | 1.0811 | 0.994× |
| shapes | 0.9484 | 0.9198 | 0.7949 | 0.7927 | 0.997× |

From the build directory run `./flashvm_tests_avm2_register_callee_bounds --benchmark-graphics-display` for 128 contours through the property or `--benchmark-graphics-forward` for a local pen. The [test](../tests/avm2_register_callee_bounds.cpp) prints the median of seven runs per mode. Through the property, entries increased from 369 to 817 at the same 7456 work units, winning 489 of 501 pairs. The four control cases show no gain. One shapes run covers 16 sets of five primitives.

A further 151 pairs per new case after integration with v0.3048 used the same SWF. Interpreter, stack and register medians were 2.2303 / 2.1711 / 1.1370 ms for forward and 3.9985 / 3.9094 / 1.4399 ms for display. Paired speedups against v0.3044 register JIT were 1.049× and 2.488× respectively.

### v0.3057 · Passing loop outputs to Graphics

The [planner](../src/avm2/register_jit/register_draw_successor.inc) links the normal exit of a separately compiled loop to the start of a numeric Graphics site. The [x64 leaf](../src/avm2/register_jit/register_draw_loop.inc) loads a Number from the loop buffer into XMM with `movsd` or converts a signed Int32 with `cvtsi2sd`. Mixed cells have an eight-byte stride. Those reads bypass the AVM2 operand stack and redundant local type checks.

The [runtime](../src/avm2/register_jit/register_loop_runtime.cpp) still commits visible locals to the frame. Only a complete exit without an intervening poll can use the link. Conditional writes, flags and aliases use frame values. A receiver or argument guard miss resumes at the original site after the loop. Other branches retain their own entry.

[Checks](../tests/avm2_register_graphics.inc) compare pixels, results and work cutoffs. Run `flashvm_tests_avm2_register_callee_bounds --benchmark-graphics-loop` for the first three workloads. A separate instrumented run counted 116 linked entries per 128 contours for Int32, 116 for mixed lanes and 100 for shape.graphics with a post-loop assignment.

Linux x64 Release, 128 contours per measurement, 501 pairs per case and mode, 18,036 measurements. A common driver alternated the v0.3050 JIT and this change, rotating mode order. Tab tests ran concurrently. Times are medians in ms. The last column gives the median paired ratio of previous to current register JIT time.

| Workload | Interpreter | Stack | Register | Interp. / reg. | Stack / reg. | Previous / current |
|---|---:|---:|---:|---:|---:|---:|
| Int32 | 2.5413 | 2.4649 | 1.1400 | 2.229× | 2.162× | 1.0035× |
| Number + Int32 | 2.6954 | 2.5778 | 1.1476 | 2.349× | 2.246× | 0.9977× |
| shape.graphics | 3.1007 | 3.0371 | 1.2913 | 2.401× | 2.352× | 1.0194× |
| String fallback | 2.6657 | 2.5671 | 1.3495 | 1.975× | 1.902× | 0.9974× |
| Assignments | 2.2371 | 2.2004 | 1.1359 | 1.969× | 1.937× | 0.9884× |
| No loop, shape.graphics | 4.1643 | 4.1445 | 1.4427 | 2.886× | 2.873× | 1.0248× |

The first three workloads run 2.23–2.40 times faster than the interpreter. This run shows no consistent speedup over the previous register JIT.

### v0.3062 · Local tests in the x64 plan

The [plan](../src/avm2/register_jit/register_test_plan.inc) combines local loads, equality, negation or Boolean conversion, a copy and a forward branch. A [native helper](../src/avm2/register_jit/register_test_runtime.inc) passes the flag directly without pushing intermediate operands onto the ABC stack. Visible locals are written in order with root barriers. Interior bytecodes retain their entry points. Ordinary execution handles budget and poll boundaries. Loose equality requiring numeric conversion across types, XML handling and metatables retains the existing fallback. The generated region makes one C++ call. Whole-method code generation remains open.

The [test](../tests/avm2_register_predicates.inc) checks both edges, aliased copies, four outputs and every work cutoff in one pass. Run `flashvm_tests_avm2_register_flow --benchmark-predicates` for three medians per case. The paired experiment compared the previous and current JIT on the same Linux x64 Release build. Each combination of two builds, three modes and three cases contributed 501 observations, 9,018 in all. Each SWF runs 1,001 iterations with 22,056 charged actions. Times are medians in ms. The final column is the median of paired old/current register ratios.

| Test | Interpreter | Stack | Register | Interp. / reg. | Stack / reg. | Old reg. / new |
|---|---:|---:|---:|---:|---:|---:|
| `null == undefined` | 0.7288 | 0.6213 | 0.3303 | 2.207× | 1.881× | 2.072× |
| `null === undefined` | 0.7847 | 0.6734 | 0.3867 | 2.029× | 1.741× | 1.898× |
| `"1" == 1` | 0.8599 | 0.7300 | 0.6504 | 1.322× | 1.122× | 1.245× |

The [IDE tab replay](../../ide/as3/MEASURE.md) measures input and rendering separately.

### v0.3066 · From arithmetic to the x64 branch

The [emitter](../src/avm2/register_jit/register_compare_x64.inc) combines numeric assignments, two expressions and their predicate. Operands stay in XMM0 and XMM1. Reused assignments can use XMM8–XMM15. UCOMISD and SETcc handle unordered values and reversed conditions. The null and undefined path tests a tag. EAX carries both original and final flags. The [exit](../src/avm2/register_jit/register_compare_runtime.inc) publishes observable locals, charges the work and selects the next label. Failed type or budget checks allow the VM to resume at the original instruction.

[Property reads](../src/avm2/register_jit/register_read_runtime.inc) pass the receiver and key from rooted local slots to the shared implementation. Reads into a local and an optional copy skip intermediate operand stack handlers. A dynamic getter remains a call. On a subsequent exit the VM places the result on the stack before the first store without replaying the getter. References stay visible to GC.

The [test](../tests/avm2_register_comparisons.inc) checks 18 comparison and branch opcodes including NaN, partial budgets and a getter with an observable side effect. Run `./flashvm_tests_avm2_register_flow --benchmark-comparisons` in the build directory. Each sample covers 1,001 loop iterations. Four warm-ups precede 501 samples per case and mode. The table uses two alternating builds on one pinned CPU for 12,024 samples. Times are medians in ms. The final column is the median paired ratio of the v0.3062 register JIT to this build.

| Case | Interpreter | Stack | Register | Interp. / reg. | Stack / reg. | Previous reg. / new |
|---|---:|---:|---:|---:|---:|---:|
| `null` | 0.6120 | 0.5193 | 0.3045 | 2.010× | 1.706× | 1.064× |
| `indexed` | 0.5831 | 0.5216 | 0.0166 | 35.226× | 31.509× | 1.099× |
| `ordered` | 0.8684 | 0.7429 | 0.4197 | 2.069× | 1.770× | 1.422× |
| `unordered` | 0.6111 | 0.5302 | 0.0152 | 40.092× | 34.785× | 1.121× |

Both `indexed` and `unordered` already used whole-loop native code in the previous release. Their speedup over the interpreter includes earlier optimizations. See also [tab measurements](../../ide/as3/MEASURE.md).

### v0.3070 · Arithmetic between calls and branches after reads

The [x64 planner](../src/avm2/register_jit/register_assign_x64.inc) finds complete assignments between previously selected sites. Addition, subtraction, multiplication, division, negation, increment and decrement use SSE2. Intermediate numbers stay in XMM registers. Repeated assignments to one local produce a single output. The [exit](../src/avm2/register_jit/register_compare_runtime.inc) publishes the last value of each destination through the existing barriers. A failed type or budget check resumes at the first load.

A [named or indexed read](../src/avm2/register_jit/register_read_runtime.inc) can store a local, convert to Boolean or invert it, copy the result and select a forward branch. A getter still runs once. An exit after the getter restores the value on the operand stack at the first store. The [tests](../tests/avm2_register_comparisons.inc) compare traces, work and every budget cutoff on representative paths.

Run `./flashvm_tests_avm2_register_flow --benchmark-comparisons` from the build directory. Each sample covers 1,001 iterations. Four warm-ups precede 501 samples per mode and program. For the table two JIT builds alternated on one pinned CPU for 18,036 samples. Times are medians in ms. The final column shows the median paired ratio of the v0.3066 register JIT to this version.

| Program | Interpreter | Stack | Register | Interp. / reg. | Stack / reg. | Previous reg. / new |
|---|---:|---:|---:|---:|---:|---:|
| `null` | 0.6179 | 0.5270 | 0.3178 | 1.944× | 1.658× | 0.975× |
| `indexed` | 0.5907 | 0.5255 | 0.0193 | 30.606× | 27.228× | 0.825× |
| `ordered` | 0.9585 | 0.7736 | 0.4338 | 2.210× | 1.783× | 0.998× |
| `unordered` | 0.6173 | 0.5387 | 0.0155 | 39.869× | 34.791× | 1.140× |
| `assignments` | 0.9465 | 0.7990 | 0.0237 | 40.011× | 33.777× | 1.163× |
| `mixed_stores` | 1.0313 | 0.9024 | 0.6408 | 1.609× | 1.408× | 1.487× |

In `mixed_stores` a string store separates numeric regions. A repeat with 12 fresh process pairs and 101 samples per variant gave 1.476× over the previous register JIT. The first `indexed` run showed a slowdown. On repeat, medians were 0.01803 and 0.01826 ms and the paired ratio was 0.995×. The `assignments` repeat gave 1.015×. Both of these loops already had whole-loop support. These results do not establish a clear gain for either. [Tab measurements](../../ide/as3/MEASURE.md).

### v0.3072 · Numeric method results in XMM0

The [planner](../src/avm2/register_jit/register_invoke_plan.inc) links calls to a store, discard, branch or Graphics consumer. The [runtime](../src/avm2/register_jit/register_invoke_runtime.inc) borrows consecutive arguments directly from rooted locals. Mixed literals and scattered slots use a temporary array for up to eight values. Longer scattered lists keep their normal AVM2 path.

For a [pure numeric callstatic](../src/avm2/register_jit/register_invoke_scalar.inc) in the same script, x64 substitutes caller loads into the expression. XMM0 can feed the rest of a Graphics argument directly, skipping a separate activation and intermediate [FVM_Value](../include/flashvm/value.h#L26). Work includes both methods. This requires a straight-line expression, valid input types and sufficient budget. Debugging keeps the original entries.

Dynamic calls keep normal dispatch and a tagged return value. A later type miss restores evaluated operands and resumes after the call. [Tests](../tests/avm2_register_invoke.inc) compare output, errors and work at every cutoff. A local catch protects only the call instruction. Use `--require-register-callee-bounds` for the strict x64 checks.

Run `./flashvm_tests_avm2_register_callee_bounds --benchmark-register-invoke` in the build directory. The Linux x64 Release comparison interleaved two builds on one CPU, rotating modes and alternating build order against v0.3070. Four warmups and 501 retained samples per combination gave 24,048 measurements. Each drawing sample runs 128 iterations, the others 1,001. Times are medians in ms. The last column is the median of paired old/new register JIT ratios.

| Case | Interpreter | Stack | Register | I / R | S / R | R v0.3070 / R |
|---|---:|---:|---:|---:|---:|---:|
| Method → width × 2 | 2.0229 | 2.1021 | 1.3960 | 1.45× | 1.51× | 1.15× |
| Method → pen | 2.1176 | 2.0009 | 1.3437 | 1.58× | 1.49× | 1.10× |
| Field → pen | 2.5038 | 2.5007 | 1.8420 | 1.36× | 1.36× | 1.08× |
| Key → pen | 2.2604 | 2.1739 | 1.4367 | 1.57× | 1.51× | 1.11× |
| Method → local | 1.0272 | 1.0161 | 0.3488 | 2.95× | 2.91× | 2.39× |
| Method → branch | 1.1767 | 1.1512 | 0.4167 | 2.82× | 2.76× | 2.27× |
| Fixed name | 0.5392 | 0.5155 | 0.0123 | 43.70× | 41.78× | 0.97× |
| Runtime name | 0.6650 | 0.6464 | 0.4695 | 1.42× | 1.38× | 1.30× |

The fixed-name case already executed as a whole native loop in v0.3070 and shows no further speedup. [Tab measurements](../../ide/as3/MEASURE.md) also include input, drawing and image checks.

### v0.3078 · Loops and multiple returns inside numeric calls

The [planner](../src/avm2/register_jit/register_invoke_bounded.inc) inlines exact same-script `callstatic` targets whose scalar operations and nested calls can return a number. Inputs come from rooted locals and literals. [Control flow lowering](../src/avm2/register_jit/register_inline_flow.cpp) joins early and ordinary returns and checks the local state at back edges. Runtime instruction accounting bounds work on those edges.

The [machine leaf](../src/avm2/register_jit/register_number_emit.inc) returns a Number in XMM0 and exact callee work in RAX. The result feeds Graphics arithmetic, a store, a discard or a conditional. A nested call can consume a result inside that same machine leaf. Depth, memory, type and budget guards precede publishing results. A debit at each basic block enforces the available budget. On exhaustion only temporary scalars have changed, so execution resumes at the original call. Longer loops still use the ordinary entries with checkpoints.

[Tests](../tests/avm2_register_invoke_verify.inc) cover both exits, NaN, nested calls, budget exhaustion and a source breakpoint with the original locals. Short cases compare output, errors and work at every cutoff. The strict `./flashvm_tests_avm2_register_callee_bounds --require-register-callee-bounds` run checks that the machine path elides the callee activation.

The `--benchmark-register-invoke` command repeats the short cases in the table. The Linux x64 comparison alternated two builds with matching flags on one CPU and rotated all three modes. Five warmups and 601 samples per combination gave 25,242 measurements. Each sample has 128 calls, except the budget miss with one call. Times are medians in ms. The last column is the median paired ratio of previous and current register JIT times.

| Case | Interpreter | Stack | Register | I / R | S / R | Previous R / current R |
|---|---:|---:|---:|---:|---:|---:|
| Loop return to Graphics | 3.1758 | 3.0424 | 1.7464 | 1.82× | 1.74× | 1.02× |
| Loop return to local | 0.4554 | 0.4315 | 0.1474 | 3.09× | 2.93× | 1.45× |
| Loop and nested call | 3.3745 | 3.1138 | 1.7034 | 1.98× | 1.83× | 1.21× |
| Loop with NaN | 3.2047 | 2.9426 | 1.5847 | 2.02× | 1.86× | 1.04× |
| Short method to Graphics | 2.4320 | 2.2956 | 1.6021 | 1.52× | 1.43× | 0.97× |
| Short method to local | 0.1273 | 0.1360 | 0.0975 | 1.31× | 1.40× | 1.03× |
| Budget exhaustion | 0.3073 | 0.2850 | 0.1099 | 2.80× | 2.59× | 1.09× |

### v0.3086 · Dependent calls and Graphics arguments

The [planner](../src/avm2/register_jit/register_invoke_chain.inc) selects numeric expressions with multiple calls at a store, branch, discard or Graphics consumer. The x64 block evaluates operands in guest order. The first call's result becomes a numeric operand of the next. Graphics receives the prepared numbers together.

The pass handles exact script methods and [guarded virtual methods](../src/avm2/register_jit/register_members.cpp) on ordinary classes. Eligible bodies use scalar operations and checked calls. The activation roots the original receivers. Type, dispatch and budget guards precede observable effects. A miss resumes at the first instruction with the original operands. [Chain tests](../tests/avm2_register_invoke_verify.inc) cover observable calls, a string in a later argument and precise instruction limits. [Virtual-call tests](../tests/avm2_register_forward_calls.inc) cover drawing and null-receiver fallback.

The Linux x64 comparison alternated matching Release builds and rotated modes on one CPU. It retained 601 samples per combination after five warmups. There were 21,636 samples with 128 passes each. Times in ms. The last column is the median paired previous/current register JIT ratio.

| Case | Interpreter | Stack | Register | I / R | S / R | Previous R / current R |
|---|---:|---:|---:|---:|---:|---:|
| Chain to Graphics | 2.5639 | 2.3693 | 1.7137 | 1.50× | 1.38× | 1.13× |
| Chain to local | 0.2710 | 0.2742 | 0.1364 | 1.99× | 2.01× | 1.98× |
| Type guard miss | 0.2956 | 0.3018 | 0.3518 | 0.84× | 0.86× | 1.00× |
| Virtual calls to Graphics | 7.1246 | 6.1239 | 5.2426 | 1.36× | 1.17× | 1.13× |
| Single loop method to Graphics | 2.8023 | 2.8286 | 1.4788 | 1.90× | 1.91× | 1.07× |
| Single loop method to local | 0.4727 | 0.4408 | 0.1522 | 3.11× | 2.90× | 1.04× |

### v0.3093 · Calls across local assignments

The [planner](../src/avm2/register_jit/register_invoke_chain.inc) joins numeric calls across several stores. The final consumer can store the result, pass it to Graphics, or compare numbers and branch. The x64 region holds the written locals as scalars and publishes their final values at exit. Type, binding and budget guards precede publication. Comparisons follow AVM2 Number ordering, including NaN.

The [dispatcher](../src/avm2/native.cpp) tries the longer region first. When the poll interval or an entry guard rejects it, the original short sites retain their own checks. [Tests](../tests/avm2_register_invoke_verify.inc) check visible stores, drawing, both comparison forms, late type rejection and every work cutoff. A traced helper checks for duplicate effects.

Two Linux x64 Release builds and three modes alternated on one CPU. There were 501 samples per combination and 128 repetitions per sample, for 18,036 measurements. Times in ms. The last column is the median paired previous/current register JIT ratio.

| Case | Interpreter | Stack | Register | I / R | S / R | Previous R / current R |
|---|---:|---:|---:|---:|---:|---:|
| Local stores | 0.3832 | 0.3726 | 0.1571 | 2.44× | 2.37× | 1.48× |
| Local stores and Graphics | 2.6892 | 2.7157 | 1.7605 | 1.53× | 1.54× | 1.05× |
| Ordered comparison | 0.3983 | 0.3954 | 0.1561 | 2.55× | 2.53× | 1.46× |
| NaN branch | 0.4042 | 0.3942 | 0.1506 | 2.68× | 2.62× | 1.54× |
| Type guard miss | 0.4426 | 0.4319 | 0.3183 | 1.39× | 1.36× | 0.99× |
| Nested control | 0.2562 | 0.2544 | 0.1305 | 1.96× | 1.95× | 0.99× |

### v0.3103 · Numeric calls after a branch join

The [forward selector](../src/avm2/register_jit/register_forward_calls.inc) finds closed regions with a conditional branch and multiple scalar calls. It uses the existing [register graph](../src/avm2/register_jit/register_cfg_lowering.inc), so the executed path determines both local values and work charged. A call after the join reads the numeric value from the shared home. A local written on only one arm retains its previous value when that arm is skipped.

The region admits exact script calls and guarded virtual calls. The region must fit the current ABC poll interval. If a guard fails, the ordinary dispatcher receives the original frame and work budget. [Tests](../tests/avm2_register_invoke_verify.inc) require one register entry across the numeric diamond and its continuation. They compare traces at every work cutoff, on both arms, with NaN, and on a type guard miss.

Two Linux x64 Release builds and three modes alternated on one CPU. There were 1,001 samples per combination and 128 repetitions per sample, for 30,030 measurements. Times in ms. The last column is the median paired previous/current register JIT ratio.

| Case | Interpreter | Stack | Register | I / R | S / R | Previous R / current R |
|---|---:|---:|---:|---:|---:|---:|
| Fallthrough arm | 0.2803 | 0.2775 | 0.1284 | 2.18× | 2.16× | 1.08× |
| Taken arm | 0.2779 | 0.2758 | 0.1280 | 2.17× | 2.15× | 1.09× |
| NaN arm | 0.2676 | 0.2733 | 0.1163 | 2.30× | 2.35× | 1.02× |
| Type guard miss | 0.3069 | 0.3134 | 0.3040 | 1.01× | 1.03× | 1.01× |
| Control without an internal branch | 0.4029 | 0.3826 | 0.1516 | 2.66× | 2.52× | 1.02× |

A separate series ran 8,192 iterations per sample. There were 121 pairs per scenario and mode, for 2,178 measurements.

| Case | Interpreter, ms | Stack, ms | Register, ms | Previous R / current R |
|---|---:|---:|---:|---:|
| Fallthrough arm | 24.049 | 24.567 | 6.407 | 1.19× |
| NaN arm | 24.845 | 27.651 | 5.887 | 0.88× |
| Control without an internal branch | 33.988 | 31.519 | 8.207 | 1.00× |

### v0.3110 · Long x64 call graphs

[Selection](../src/avm2/register_jit/register_forward_calls.inc) finds regions with branches and scalar calls. A back-edge destination bounds selection, so later iterations can use the native loop body entry. Short graphs use the original ABC poll interval.

[Lowering](../src/avm2/register_jit/register_sliced_flow.inc) computes live inputs from all predecessors and splits a long graph into passages of at most 4096 guest instructions, including inlined calls. At a checkpoint the [runner](../src/avm2/register_jit/register_loop_resume.inc) publishes executed assignments and the next PC, retains numeric cells and rechecks call bindings before resuming. Debugger activation or insufficient work transfers control to ordinary dispatch at that position.

The test graph contains 136 successive diamonds. It checks fractional sums, skipped stores on NaN, fallback after debugger activation and work cutoffs around the checkpoint. Across eight repetitions, register region entries fell from 2184 to 17 for alternating branches and from 2425 to 25 on NaN. [Tests](../tests/avm2_register_resume_paths.inc).

Two Linux x64 Release builds and three modes alternated on one CPU. The series with 8 and 64 repetitions used 601 and 181 pairs per scenario and mode, for 14,076 measurements. Medians are in ms. The last column gives the median of paired register JIT v0.3103/current ratios.

| Repeats | Case | Interpreter | Stack | Register | I / R | S / R | Previous R / current R |
|---:|---|---:|---:|---:|---:|---:|---:|
| 8 | Alternating arms | 2.8878 | 2.9974 | 0.0831 | 34.77× | 36.09× | 14.63× |
| 8 | Unordered NaN arm | 2.7542 | 2.8525 | 0.0876 | 31.44× | 32.57× | 10.48× |
| 8 | Short control | 0.0337 | 0.0459 | 0.0631 | 0.53× | 0.73× | 0.99× |
| 64 | Alternating arms | 22.7902 | 22.2378 | 0.4511 | 50.52× | 49.30× | 16.37× |
| 64 | Unordered NaN arm | 22.0581 | 22.5091 | 0.5169 | 42.67× | 43.55× | 10.97× |
| 64 | Short control | 0.2056 | 0.2102 | 0.1119 | 1.84× | 1.88× | 0.95× |

### v0.3116 · x64 Array index followed by comparison

For a native Array and a plain integral Number key, AVM2 can read an own visible cell directly. Holes, prototypes and live bindings use the table's numeric access path. Fractional, negative and adorned keys use ordinary property resolution. [Array indices](../src/avm2/array_instance.cpp) · [Dispatch](../src/avm2/data_literals.cpp).

The x64 generator joins the read with an optional copy of the other operand, equality and a Boolean store. If the poll interval or operand types admit only the read, the runner publishes its value and resumes ordinary ABC after the store. A getter that changes admission can instead leave its value for the ordinary store. A getter or live binding is evaluated once. [Selection](../src/avm2/register_jit/register_test_plan.inc) · [Execution](../src/avm2/register_jit/register_read_runtime.inc).

The [differential checks](../tests/avm2_register_comparisons.inc) cover output, aliases, ABC work and every budget cutoff on an own element, a hole, loose equality with a string and a named property.

Two Linux x64 Release builds and three modes alternated on one CPU. Each sample executed 1,001 comparisons. There were 501 pairs per case and mode, for 9,018 measurements. Times are medians in ms. The final column is the median paired previous/current register JIT ratio.

| Case | Interpreter | Stack | Register | I / R | S / R | Previous R / current R |
|---|---:|---:|---:|---:|---:|---:|
| Own element | 0.7263 | 0.6191 | 0.3978 | 1.83× | 1.56× | 1.02× |
| Hole | 1.8079 | 1.7352 | 1.5702 | 1.15× | 1.11× | 3.64× |
| String comparison | 0.8800 | 0.7938 | 0.8106 | 1.09× | 0.98× | 1.02× |

### v0.3125 · Computed receivers and call setup on x64

One native entry can read a property or call a method and then use the computed receiver. An optional local copy is published before reading the remaining arguments. Ordinary calls can include preceding load/store pairs for compiler temporaries. Consecutive actuals borrow their live frame slots. [Plan](../src/avm2/register_jit/register_receiver_plan.inc) · [Runtime](../src/avm2/register_jit/register_receiver_runtime.inc).

Short paths and existing numeric entries remain available. A getter that enables observation, spends the available work, or returns a value for generic dispatch leaves its result and resumes immediately after the getter. A side exit after the second call goes to its original consumer. [Checks](../tests/avm2_register_receivers.inc) cover every work cutoff, call order, transient receivers, local aliases and an exception handler covering only the second call.

Two Linux x64 Release builds based on v0.3120 alternated on one CPU. Each sample executed 1,001 iterations. There were 601 pairs per case and mode, for 18,030 measurements. Times are warm execution medians in ms. The final column is the median paired previous/current register JIT ratio.

| Case | Interpreter | Stack | Register | I / R | S / R | Previous R / current R |
|---|---:|---:|---:|---:|---:|---:|
| Getter and method | 3.3299 | 3.3726 | 3.2952 | 1.01× | 1.02× | 1.01× |
| Method result and runtime call | 3.9255 | 3.7649 | 3.5072 | 1.12× | 1.07× | 1.04× |
| Runtime property and method | 2.8620 | 2.5986 | 2.5065 | 1.14× | 1.04× | 1.07× |
| Transfers and method | 1.1138 | 1.1245 | 1.0398 | 1.07× | 1.08× | 0.96× |
| String fallback | 3.0706 | 3.1337 | 3.1947 | 0.96× | 0.98× | 0.97× |

First compilation of the single ABC method was measured separately from plan selection through caching. SWF loading and script execution are outside this time. Medians in ms.

| Case | Stack before → after | Register before → after |
|---|---:|---:|
| Getter and method | 0.0275 → 0.0285 | 0.0554 → 0.0607 |
| Method result and runtime call | 0.0275 → 0.0289 | 0.0587 → 0.0620 |
| Runtime property and method | 0.0279 → 0.0293 | 0.0554 → 0.0601 |
| Transfers and method | 0.0268 → 0.0281 | 0.0574 → 0.0605 |
| String fallback | 0.0271 → 0.0279 | 0.0555 → 0.0616 |

[IDE tab replay](../../ide/as3/MEASURE.md).

### v0.3134 · Return values and cached display order

An x64 property call or computed receiver can deliver its terminal result directly to the caller. Untyped results and already typed Boolean or Number results can use this path. If a call consumes the budget, enables observation, or requires another conversion, execution resumes at the original return with its operand rooted. A call including temporary local copies admits the whole interval once. [Return path](../src/avm2/register_jit/register_call_control.inc#L36) · [Call setup](../src/avm2/register_jit/register_invoke_runtime.inc#L385) · [Work limits and conversion](../tests/avm2_register_receivers.inc).

A direct child-index query can borrow the live order and index from pointer picking. The VM checks the child against the live slot, charges the original work budget, and reads the order afresh after a structural edit until the cached layer is rebuilt. [Lookup](../src/avm2/display_index.inc#L35) · [Order cache](../src/avm2/pointer_changes.inc#L30) · [Tab replay measurements](../../ide/as3/MEASURE.md).

### v0.3138 · Window input and register entry scopes

The x64 method entry can publish the receiver directly to its scope during native window input. The first two verified operations share one entry and preserve the original work budget. Debugging and worker checkpoints use the original operations. A terminal call can also consume an explicit conversion of an already Boolean result. [Scope entry](../src/avm2/register_jit/register_direct_runtime.inc) · [Return](../src/avm2/register_jit/register_call_control.inc).

Window input defers automatic collection throughout guest dispatch. The tracing worker materializes published heap handles and identities. The owner still publishes or reads roots and edges between input turns. [GC scheduling and publication](GC_BACKGROUND.md) · [Tab replay](../../ide/as3/MEASURE.md).

### v0.3147 · Nested x64 loops inside ordinary methods

A loop reached through a verified backward target can use the general
bounded-passage lowering even when ordinary ABC follows it. Multiple internal
headers, branches and typed numeric fields can share one machine region.
Existing linear loops still use their single-reservation entry. Each bounded
passage accounts for the executed blocks and publishes the completed writes
before a checkpoint. Admission at an internal header rechecks guarded
receivers and reloads changed fields. A failed admission or exhausted budget
resumes at the recorded ABC position. The enclosing JIT uses one action
budget for ordinary entry gates and all internal continuation routes.

The [leaf contract](../src/avm2/register_jit/register_leaf_abi.hpp) defines the
transfer cells, work argument and continuation markers independently of x64
instruction encoding. The [allocator](../src/avm2/register_jit/register_allocate.cpp)
accepts a register bank from its caller. The x64 emitters use both. ARM64 still
needs the guarded dispatcher route, AAPCS64 emitter and native execution
acceptance. [Loop selection](../src/avm2/register_jit/register_loop_selection.inc)
· [Control-flow lowering](../src/avm2/register_jit/register_cfg_lowering.inc)
· [Nested field and cutoff checks](../tests/avm2_register_nested_fields.inc)
· [IDE tabs](../../ide/as3/MEASURE.md).

The Linux x86-64 Release comparison used two builds based on v0.3145 and 31 alternating pairs per mode.
Each process measured 23 warm calls after one warm-up, 30,001 outer
iterations and 75,002 inner iterations per call. Every mode produced
1125090002 and charged 795,026 guest commands through the first trace.
The register JIT needed 195 native entries per call, down from 30,001
entries into only the inner loop.

| Mode | v0.3145, ms | v0.3147, ms | Relative to v0.3147 register JIT |
| --- | ---: | ---: | ---: |
| Interpreter | 32.345 | 31.758 | 186.81× |
| Stack JIT | 29.165 | 28.129 | 165.46× |
| Register JIT | 10.327 | 0.170 | 1.00× |

Use `flashvm_tests_avm2_register_flow --benchmark-nested` to repeat the
workload. The speedup over the preceding register JIT was 60.75× for this
loop. The field checks compare normal exits and use a checkpoint to change a
guarded field before execution resumes.

A separate instrumented series of 13 alternating pairs measured cold compilation of the 32-instruction loop method from plan selection to insertion in the native cache. The register median was 0.0779 → 0.0854 ms. This measurement excludes execution.

The source-tab replay alternated the 1-line and 151-line AS3 tabs with
the same SWF, DisVM and software SDL. Two runs of 1,200 warm switches per
build and mode produced 14,400 measurements. Both builds used v0.3145
as the base so the comparison isolated the JIT changes.

| Mode | Previous median, ms | Updated median, ms | Previous p95, ms | Updated p95, ms | Interpreter / updated mode |
| --- | ---: | ---: | ---: | ---: | ---: |
| Interpreter | 10.518 | 9.630 | 23.650 | 27.860 | 1.000× |
| Stack JIT | 9.092 | 9.455 | 20.161 | 23.578 | 1.019× |
| Register JIT | 10.226 | 12.479 | 22.132 | 34.878 | 0.772× |

The register JIT tab median rose by 22%. A separate instrumented replay
of 200 warm switches recorded zero entries into the new non-returning
nested passages. The tab result and the nested-loop result measure
different workloads. The cause of the tab change remains open.

### v0.3149 · Dependent property operands and native x64 branches

A property operation can supply a receiver, dynamic key or argument to a
following call or property read. The call planner traces local copies from
the consumer back to the producer, including copies made before a temporary
slot is overwritten. The shared entry executes the producer once and checks
the remaining interval again. If a getter installed an observer, the entry
leaves the result on the operand stack and resumes at the original store.
The admitted path charges the result store and temporary copies together,
publishes them in order and borrows contiguous arguments from rooted slots.
Dynamic property resolution keeps its original VM semantics.

The Linux x64 backend reads the published branch flag and continuation PC
directly from the invocation. Conditional branches save a helper call.
Register-mode exceptions and switches route directly to the saved ABC
position. When the method has room for an extra entry check, a fresh call
can bypass the table of resume positions.

[Operand selection](../src/avm2/register_jit/register_receiver_plan.inc) ·
[Runtime and fallback](../src/avm2/register_jit/register_receiver_runtime.inc) ·
[Branch encoding](../src/jit/x64.cpp) ·
[Method entry and continuation](../src/avm2/native.cpp) ·
[Budget, observer and exception fixture](../tests/avm2_register_receivers.inc)

#### Release measurements on Linux x86-64

Both measured builds use v0.3147 as their base, with these JIT changes
applied to one build. The v0.3149 release applies the changes on top of
the v0.3148 garbage collection and message lane update.

The dependent argument fixture ran 8,192 getter and call pairs per sample.
Each build and mode contributed 100 samples after an initial run. The two
builds alternated on an AMD EPYC 9V74. All samples returned 42 and charged
131,091 guest instructions, including the setup. The CPU columns come from
a separate series with a clock on the executing thread.

| Mode | v0.3147 elapsed, ms | JIT patch elapsed, ms | v0.3147 CPU, ms | JIT patch CPU, ms |
| --- | ---: | ---: | ---: | ---: |
| Interpreter | 28.332 | 29.030 | 28.596 | 26.283 |
| Stack JIT | 24.434 | 26.181 | 27.609 | 25.537 |
| Register JIT | 24.081 | 26.396 | 25.616 | 25.113 |

With the patch, the register JIT ran 1.047× as fast as the interpreter and
1.017× as fast as stack mode by thread CPU time. The elapsed median rose between builds.
The interpreter also shifted between measurements. Repeat the fixture
with `flashvm_tests_avm2_register_callee_bounds --benchmark-property-argument`.

The source-tab replay alternated 1-line and 151-line AS3 sources with the
same IDE SWF, DisVM and software SDL. Two runs of 800 warm switches per
build and mode produced 9,600 switches.

| Mode | v0.3147 median, ms | JIT patch median, ms | v0.3147 p95, ms | JIT patch p95, ms | Mode time / patched register JIT time |
| --- | ---: | ---: | ---: | ---: | ---: |
| Interpreter | 11.484 | 11.692 | 29.204 | 40.386 | 1.111× |
| Stack JIT | 12.148 | 11.329 | 35.323 | 35.995 | 1.076× |
| Register JIT | 12.266 | 10.527 | 53.031 | 30.232 | 1.000× |

In the instrumented run, the main native body of `beginDrag` went from
27,052 to 26,375 bytes and `pressTab` went from 10,794 to 10,513 bytes.
Tab latency includes input delivery, capture and presentation. Control
modes also varied between runs. In register mode, input delivery p95
went from 22.811 to 13.370 ms, and the longest displayed switch went from
1,255.063 to 342.579 ms. These timings cover the complete replay.

Three short, alternating instrumented replays per build measured the first
compilation of these methods. Median CPU time was 0.591 → 0.452 ms for
`beginDrag` and 0.218 → 0.545 ms for `pressTab`. The probe counted zero
entries into the new dependent chains in these two methods during those
replays.

The Release suite passed 18 JIT and debugger tests. The dedicated native
callee test also compared side effects and charged work at every cutoff.

### v0.3151 · Numeric arguments to ordinary x64 calls

The x64 call plan evaluates ordered Number expressions in an SSE2 leaf
for property calls with a local or computed receiver. Simple operands keep
their original types, including a runtime key and arguments shared with
non-numeric code. The leaf handles guarded numeric loads, arithmetic,
negation and Number coercion. It packs results when the dynamic VM call
requires the ordinary argument ABI.

A guard miss enters the original method at the first unpublished
operation. When the property producer already ran, execution resumes
with its saved result or at the receiver reload after committed local
copies. A scalar region wholly inside the arguments can be folded into
the call leaf. Its independent entry remains available for jumps and
guard exits. User conversions and the consuming call execute in the original
order. Tests run branch, throw and observation paths with a guest work
limit at each instruction boundary.

[Argument selection and SSE2 leaf](../src/avm2/register_jit/register_receiver_plan.inc) ·
[Precise continuations](../src/avm2/register_jit/register_direct_plan.inc) ·
[Runtime argument handling](../src/avm2/register_jit/register_receiver_runtime.inc) ·
[AVM2 fixtures](../tests/avm2_register_receivers.inc)

#### Release measurements on Linux x86-64

The fixture runs 8,192 getter and dynamic call pairs with Boolean and
numeric arguments. Each build and mode provided 100 alternating samples
after a warm-up. Both builds use v0.3149, with these JIT changes on one
side. All runs returned 42 and charged 172,051 guest instructions
including setup.

| Mode | v0.3149 median, ms | JIT changes median, ms |
| --- | ---: | ---: |
| Interpreter | 64.258 | 63.904 |
| Stack JIT | 49.799 | 51.923 |
| Register JIT | 49.918 | 44.379 |

During a separate replay of 96 warm tab switches, the probe counted
zero entries into the new numeric argument leaves. The release places
the JIT changes on top of the v0.3150 Dis debugger update.

### v0.3156 · Property chains and numeric call temporaries on x64

A call can share one native entry with several preceding property reads
or calls that save their results in locals. The plan applies temporary
copies in ABC order and borrows call operands from the rooted frame. Each
effectful operation receives its original PC and work charge. If a
getter changes the debugger or work admission, its result is restored
at the original store. Exception handling receives the PC of the
operation that raised.

A separate SSE2 path keeps closed numeric assignments in XMM registers
through argument evaluation, then publishes the final locals before the
dynamic call. A failed numeric guard resumes before the assignments.
The longer call region can include an already generated scalar region
that ends before the consumer. Its original entry is still available for
jumps and guard exits.

[Property and temporary selection](../src/avm2/register_jit/register_receiver_plan.inc) ·
[Precise resume routes](../src/avm2/register_jit/register_direct_plan.inc) ·
[Native entry order](../src/avm2/native.cpp) ·
[Call execution](../src/avm2/register_jit/register_receiver_runtime.inc) ·
[Cutoff fixtures](../tests/avm2_register_receivers.inc)

On the v0.3154 base, the instrumented AS3 tab replay counted 768 property
chain entries and 192 numeric temporary entries during 96 warm switches.
The former included `beginDrag`, `endDrag` and `selectPane`.
The latter included `boundPointer` and `selectPane`.

The Release microbenchmarks alternated the original and updated JIT on
the v0.3154 base. Each sample executed 8,192 calls. Each combination of
build, benchmark and mode used 60 timed samples after an initial run.

| Scenario | Interpreter, ms | Stack JIT, ms | Register JIT before → after, ms |
| --- | ---: | ---: | ---: |
| Two property producers and a call | 83.443 | 61.709 | 62.159 → 60.443 |
| Arithmetic through temporary locals | 61.693 | 55.984 | 53.940 → 49.865 |

Separate thread-CPU series gave register-mode medians of 70.546 →
71.256 ms and 53.651 → 55.182 ms respectively. The release includes the
v0.3155 stopped-worker notification update.

The AS3 replay used the same IDE movie and DisVM for both builds on the
v0.3154 base. Two runs of 800 warm switches per build and mode provided
9,600 measurements.

| Mode | Median before → after, ms | p95 before → after, ms |
| --- | ---: | ---: |
| Interpreter | 10.724 → 10.320 | 36.604 → 30.223 |
| Stack JIT | 18.162 → 11.718 | 62.809 → 30.556 |
| Register JIT | 11.695 → 13.345 | 48.046 → 45.129 |

The register-mode median rose while its p95 fell. Its input-handling
CPU median also rose from 4.467 to 4.989 ms. Control-mode times varied
between replays.

### v0.3163 · Arithmetic between x64 getters and calls

A property chain accepts complete numeric assignments before the next receiver
load and numeric expressions in its arguments. SSE2 evaluates each pure interval
in ABC order. Intermediate Number values live in XMM within the interval. The
interval publishes final locals and the ordinary dynamic call receives AVM2 values.

The frame holds preceding stores before each effectful operation. Getters and
calls publish reference results in rooted frame locals. A stop immediately after
a getter hands its value to the original operand stack. A failed numeric guard
resumes at the start of that computation, with earlier getters already complete.
Exception positions and charged work match the original ABC.

[Chain planner](../src/avm2/register_jit/register_property_chain.inc) ·
[Argument evaluation](../src/avm2/register_jit/register_receiver_arguments.inc) ·
[Roots and continuations](../src/avm2/register_jit/register_receiver_runtime.inc) ·
[Tests](../tests/avm2_register_receivers.inc)

Run `flashvm_tests_avm2_register_callee_bounds --require-register-callee-bounds`
to require native entry and check guards before and after the second getter,
a getter exception, and charged work at every cutoff of the short case. The
repeated case changes receivers on each of 129 iterations and crosses normal poll
points. The method's call plan executes the loop backedge.

#### x64 property chains across input poll boundaries

During native input the GC already defers activation polls. A property chain
with rooted locals can cross such a boundary without sending intermediate
operands to the ordinary handlers. The instruction counter retains the ABC
poll phase. After each getter or call the chain checks the input state, budget
and observers again. When a callback ends deferral or enables a debugger,
the chain hands its result to the original continuation. Tests include a
getter changing the input state before the next numeric interval.

[Admission](../src/avm2/register_jit/register_direct_runtime.inc) ·
[Call exits](../src/avm2/register_jit/register_receiver_runtime.inc) ·
[Poll boundary tests](../tests/avm2_register_receivers.inc)

### v0.3177 · Resume inside a long x64 call

A sliced machine region can combine a `callpropvoid` with arithmetic and
field writes inside the callee loop. When the remaining work cannot cover
the next iteration and return, the leaf exports scalar locals and caller
root ordinals. The dispatcher publishes completed writes, refunds the
unexecuted caller block suffix and recreates the active AVM2 frame at the
callee loop header. The checkpoint sees that frame. The caller resumes
after the call once the callee returns.

The exit handles one active inline frame with a `getlocal0; pushscope`
prologue, a proved constant bound and a single loop block entered with an
empty operand stack. `--require-register-nested-suspend` checks fixed and
alternating receivers, 132 budget cutoffs per scenario, cancellation, GC
and a host field write during the partial call. The test observes the first
machine exit before a standalone callee plan compiles.
[Lowering](../src/avm2/register_jit/register_nested_lowering.inc) ·
[Frame restoration](../src/avm2/register_jit/register_nested_resume.inc) ·
[Fixture](../tests/avm2_register_nested_suspend.inc)

### v0.3182 · Resume two inlined frames on x64

Checkpoints inside a call cover counted loops with input-dependent bounds,
top or bottom tests and conditional bodies. Induction uses the original
ABC arithmetic. Each checkpoint reserves work through the next check or
return, including short inlined helpers. Successor blocks recheck the
remaining guest budget after a call that can spend this reserve.

The exit map captures locals and operands beneath the call. A suspension
through one straight wrapper restores two active inline frames. The VM
publishes Numbers and rooted references before the GC poll. It puts returned
values back on the caller's stack and refunds unexecuted instruction suffixes.
The inner frame resumes at the loop header. The wrapper continues at the ABC
instruction following the call when the inner frame returns.

`--require-register-nested-suspend` checks fractional Number bounds, zero
visits on a top test, getters, partial stores, exact work limits, cancellation
and GC. The two-frame scenario preserves live operands in the original
caller and the getter. [Exit map](../src/avm2/register_jit/register_nested_lowering.inc) ·
[Frame restoration](../src/avm2/register_jit/register_nested_resume.inc) ·
[x64 tests](../tests/avm2_register_nested_suspend.inc)

### v0.3185 · Restore deeper x64 call chains and trace local copies across jumps

The register JIT can suspend inside a counted callee with Numbers and already
rooted references on its operand stack. At joins, incoming Numbers share
transfer slots and references must keep the same rooted source. The exit map
reconstructs the active frame chain within the existing scan, frame memory
and call depth limits. Straight wrappers and acyclic branching wrappers
each have one possible guest call. The branch path charges its own original
instructions, refunds the unfinished suffix on exit and rechecks work before
the next block after the call. A live-stack exit resumes at its original ABC
instruction with its operand stack restored.

The x64 main method plan combines local copies and unconditional ABC jumps
in a single entry of up to 16 guest instructions. The trace preserves existing
branch targets, the operand stack and local root updates. Tight budgets,
polls and active debugging still enter the original instructions.
[Call exit maps](../src/avm2/register_jit/register_nested_lowering.inc) ·
[Three-frame tests with alternating receivers](../tests/avm2_register_nested_suspend.inc) ·
[Move trace tests](../tests/avm2_register_move_trace.inc)

A separate instrumented AS3 tabs replay recorded 36,478 accepted traces
covering 187,031 ABC instructions over 128 warm switches. The tab replay
did not use the deep inline exits. The three-frame fixture exercises them
with collection, cancellation and exact work cutoffs.

### v0.3190 · Re-enter x64 loops with live stack operands

A restored activation can enter a register loop directly at its conditional
back-edge destination. The entry validates up to eight live stack slots.
Numbers become read-write transfer cells and reference operands borrow the
unchanged receiver in local zero. Each method caches up to four layouts
or rejected attempts. A linear body executes in passages of up to 4096
guest instructions, publishes its locals, fields and Number operands,
and polls before the next passage. A failed guard resumes ordinary ABC
from the published frame.

Acyclic inline wrappers with several potential guest calls split into
blocks at each call's successor. A suspension restores only the active
call. A completed call's effects and result remain available at the next
checkpoint. The compiler verifies that the caller roots used by the
reconstructed frames remain invariant.

The x64 call plan can move a dynamic return or property result through a
checked coercion directly into a local. When the coercion may run guest
code, rejects the type, or needs a poll, the result is rooted on the stack
and dispatch resumes at the original coercion. Local copies with a checked
coercion use the same path.
[Stack compiler](../src/avm2/register_jit/register_stack_compile.inc) ·
[Stack dispatcher](../src/avm2/register_jit/register_stack_runtime.inc) ·
[Resumption tests](../tests/avm2_register_live_stack.inc) ·
[Typed store tests](../tests/avm2_register_typed_store.inc)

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
cmake --build build --target flashvm_tests_avm2_register_flow flashvm_tests_avm2_register_number flashvm_tests_avm2_register_regions flashvm_tests_avm2_register_objects flashvm_tests_avm2_register_containers
ctest --test-dir build --output-on-failure --no-tests=error -R 'flashvm_tests_avm2_register_(flow|number|regions|objects|containers)_native$'
./build/flashvm_tests_avm2_register_flow --benchmark
./build/flashvm_tests_avm2_register_flow --benchmark-live-locals
./build/flashvm_tests_avm2_register_number --benchmark
./build/flashvm_tests_avm2_register_regions --benchmark-branches
./build/flashvm_tests_avm2_register_regions --benchmark-explicit-branches
./build/flashvm_tests_avm2_register_regions --benchmark-explicit-chain
./build/flashvm_tests_avm2_register_regions --benchmark-conditional-writes first
./build/flashvm_tests_avm2_register_regions --benchmark-conditional-writes second
./build/flashvm_tests_avm2_register_regions --benchmark-nested taken
./build/flashvm_tests_avm2_register_regions --benchmark-nested skipped
./build/flashvm_tests_avm2_register_objects --benchmark-field-branches
./build/flashvm_tests_avm2_register_containers --benchmark-index-branches
./build/flashvm_tests_avm2_register_containers --benchmark-stored-branches
```

The small fixtures compare results and check budget boundaries. The `--benchmark`
commands print times and native entry counts for the three modes. Alternate
builds using identical inputs. The v0.2931 comparison uses 41 batches of 23 warm calls
per scenario and mode for loops and 12 batches of 32 warm tab switches per build and mode. The `--measure-tabs` test uses a built Desktop IDE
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
| `FVM_EXPERIMENTAL_AVM2_REGISTER_LOOPS` | build define | [CMakeLists.txt:91](../CMakeLists.txt#L91) |
| `FVM_Value` | struct | [include/flashvm/value.h:26](../include/flashvm/value.h#L26) |
<!-- source-links:end -->
