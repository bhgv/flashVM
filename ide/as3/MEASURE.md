# Compare installed DesktopIDE packages

**0.3059.** Run [check_as3_bound_debug.py](../tests/check_as3_bound_debug.py) with `--timeline` to edit and debug frame 2 of Scene.svg in AS1 and AS3. The [SDL replay](../tests/paired-sdl-as3-bound-debug.c) selects Save between SVG and Save As. The test reads the saved file and checks the exact source on frames 2, 3 and 4 in both VM modes. Selecting SVG here creates a blank document and leaves Scene.svg unchanged.

**0.3052.** Run the [SDL scenarios](../tests/check_as3_desktop_camera.py) `text-scroll` and `text-scroll-mdi` against the same installed AS3 desktop. The [wheel and drag test](../tests/paired-sdl-as3-text-scroll.c) uses the rails inside the source viewport, above Run and Debug. Keep Dis paused while checking both axes. The [source-gutter replay](../tests/paired-sdl-as3-source-gutter.c) checks the copied text and visible number ink in the same frame before selecting a line. An idle editor can stop presenting immediately after Copy.

[Русский](MEASURE.ru.md) · [Roadmap](ROADMAP.md)

Run AS2, AS3 and AS2 again on one device in the same VM mode. The second
AS2 run helps reveal changes in host load. Rebuild both packages and the
SDL2 probe after updating the sources. From the repository root on Linux
x86-64, arm64 or riscv64, run

```sh
bash ide/tests/check_desktop_packages.sh "$(uname -m)"
python3 ide/tests/check_installed_svg_startup.py --launcher --measure --repeats 1 \
    --disvm out/disvm-runtime/disvm --player out/flashvm/flashvm_styx_player \
    --as2 out/desktop-ide --as3 out/desktop-ide-as3 \
    --native-events build/desktop-matrix/installed-svg.so
```

The first command also checks wheel and touch input with SDL dummy. The
second runs the installed launchers with the same SVG. Set `SDL_VIDEODRIVER`
to a supported backend for a graphical session. The default is dummy.
Record the backend used. This test always generates input in software.
Keep QEMU timing separate from native results.

Starting with v0.2415, `--gestures` also sends three consecutive wheel
steps to AS3. After the window reaches 130%, the test zooms the desktop
in and out with a pinch and checks the fill area against the preview.
It then sends three reverse steps before testing individual gestures.
On an active grid-sized vector window, `--measure` records the first
visible AS3 response. The Dis layout receipt can arrive later. Shutdown
waits for the pending exchange.

## Options and output

`--measure` requires `--launcher` and excludes `--gestures`. Use `--repeats`
for the number of triples per engine (default 3) and `--timeout` for the
seconds per launch including shutdown (180 for timing, otherwise 20).
Both take positive integers. The probe needs access to both processes
in `/proc`. A nonzero exit indicates a build or replay failure, including
an incomplete series, changed file or missing shutdown acknowledgement.

| Field | Measurement |
| --- | --- |
| `startup_ms` | Launch to the first presented SVG fill |
| `input_median_ms`, `input_p95_ms` | Median and 95th percentile from posting Ctrl+wheel to the visible response over 32 alternating zoom and return steps |
| `frame_p95_ms`, `frames` | 95th percentile from capture preparation to SDL present returning, and the number of successful frames during the series. Includes queueing, rasterization and the probe's pixel readback |
| `flashvm_peak_KiB`, `disvm_peak_KiB` | VmHWM peak resident memory per process in KiB at the final response |

Times are in milliseconds. The p95 rank in sorted samples is ⌈0.95 × N⌉.
The script sets `FVM_PAIRED_FRAME_TIMING=1` only for measurements. The
player writes monotonic capture start and elapsed time to stderr. Discarded
raster jobs are excluded. The series covers synchronous frames, complete
snapshots, camera translations and pane updates. Physical display latency
is outside this measurement.

## Native CI reference series

On 26 December 2026 the installed matrix for `80fe1686` ran one
**AS2 → AS3 → AS2** sequence per VM mode on each native Linux runner.
Each launch opened the same SVG and used 32 alternating Ctrl+wheel events
with SDL dummy. Compare the three launches within each runner and mode.

[x86-64 job log](https://github.com/bhgv/flashVM/actions/runs/51910177764/job/160493412329) ·
[arm64 job log](https://github.com/bhgv/flashVM/actions/runs/51910177764/job/160493412014)

| Runner | VM flag | View | Startup, ms | Input p95, ms | Frame p95, ms | FlashVM peak, KiB | DisVM peak, KiB |
| --- | --- | --- | ---: | ---: | ---: | ---: | ---: |
| x86‑64 | `--no-jit` | AS2 | 1308.5 | 606.6 | 119.92 | 173528 | 33828 |
| x86‑64 | `--no-jit` | AS3 | 1175.8 | 212.9 | 55.01 | 739940 | 26512 |
| x86‑64 | `--no-jit` | AS2 return | 1250.3 | 608.4 | 118.49 | 174136 | 32944 |
| x86‑64 | `--jit` | AS2 | 1342.9 | 619.3 | 122.48 | 200096 | 33044 |
| x86‑64 | `--jit` | AS3 | 1241.8 | 202.0 | 52.17 | 743604 | 27152 |
| x86‑64 | `--jit` | AS2 return | 1354.9 | 613.1 | 125.48 | 198012 | 32556 |
| arm64 | `--no-jit` | AS2 | 932.3 | 498.1 | 95.01 | 172692 | 32456 |
| arm64 | `--no-jit` | AS3 | 765.0 | 163.2 | 35.90 | 738116 | 25548 |
| arm64 | `--no-jit` | AS2 return | 912.9 | 477.5 | 92.77 | 172672 | 32272 |
| arm64 | `--jit` | AS2 | 998.3 | 484.1 | 93.84 | 200256 | 32332 |
| arm64 | `--jit` | AS3 | 805.7 | 157.9 | 33.73 | 739656 | 25328 |
| arm64 | `--jit` | AS2 return | 959.3 | 501.6 | 92.77 | 200052 | 33024 |

In all four sequences AS3 had a lower wheel-response p95 and a higher
FlashVM peak resident memory than either AS2 launch in the same sequence.
Use these series as a baseline for investigating the AS3 memory high-water mark.

## RISC-V package acceptance

The [riscv64 QEMU job](https://github.com/bhgv/flashVM/actions/runs/51907833220/job/160485971260)
for `ddb6b01` completed successfully on 26 December 2026. Its ELF64 check
confirmed machine 243 for DisVM, the FlashVM player and the SDL probe.
All six AS2 → AS3 → AS2 launches passed the wheel and pinch checks and
acknowledged shutdown, with one sequence in the interpreter and one in JIT.
The timing series above comes from the native jobs.

## Bézier Pen

Run `python3 ide/tests/check_as3_desktop_camera.py out --scenario pen` against
an installed package on native Linux. A scripted SDL gesture adds 96 anchors,
then measures 12 changes of the active handle in each VM mode. A sample ends
when the new handle appears and the previous tip disappears. Dis stays paused
until the drag has finished. The scenario then saves the open cubic path and
a second closed path and checks their SVG commands.

The AS3 Pen retains the accepted prefix of the path in FlashVM. A motion
updates one candidate span and its handle. The pane damage includes the old
and new footprints, so the part of the drawing uncovered by a moved handle
can be repainted. Only the completed path is passed to the document owner.

## Nested MovieClip brush

On native Linux with SDL2 development tools, run
`python3 ide/tests/check_as3_nested_brush.py out --measure` against the
installed AS3 package. Each iteration draws a stroke in **Holder → Pulse**,
attaches an AS2 frame script, saves as a new SVG, reopens it and runs Test
Movie. The test checks the exact script and SVG contents and requires
acknowledged shutdown for both launches.

| Field | Interval in milliseconds |
| --- | --- |
| `brush_contour_ms` | From queuing the drag to the first visible blue contour in the child artwork |
| `save_svg_ms` | From submitting the Save As dialog to its dismissal with the new SVG present |
| `test_movie_frame_ms` | From scheduling the Test Movie menu click to the first visible guest raster. Includes the SDL probe's 100 ms delay before sending the click |

The report gives the median and nearest-rank p95 for each VM mode. Use
`--repeats N` to change the number of separate save/reopen pairs per mode
(default 3 with measurement, 1 for the functional replay). With three
samples, p95 is the slowest sample. SDL dummy measures software response
without a physical display. The test requires every timing marker without
applying latency thresholds.

## Memory across repeated SVG opens in one session

The December 26, 2026 run used Linux x86-64, FlashVM 0.2537 and SDL dummy.
Each configuration and VM mode used one FlashVM process for 12 cycles with
the same SVG. Each cycle opened the scene, applied 32 alternating Ctrl+wheel
events and closed the document. The SDL replay waited for visible confirmation
at each step and reopened the document from recent files. The AS2 control
requested SDL repaint events while observing each close. Every series
checked the original SVG bytes and ended with acknowledged shutdown.

The AS3 series compare the [baseline](https://github.com/bhgv/flashVM/commit/a064818a21a71af007f8eea578aa75d8b937d4f6) with the
[lazy Tags index](https://github.com/bhgv/flashVM/commit/92d67ce0462497553b7895912e2bc51c740d9a0f). Both used identical FlashVM and DisVM binaries.
AS2 used the same binaries as a control. The `VmRSS` columns are medians
over cycles 7–12 and the final column is the highest sampled `VmHWM`
over all 12 cycles. All values are in MiB.

| View | VM mode | `VmRSS` after open | `VmRSS` after 32 events | `VmRSS` after close | Max `VmHWM` |
| --- | --- | ---: | ---: | ---: | ---: |
| AS3 baseline | Interpreter | 480.1 | 480.2 | 371.1 | 480.9 |
| AS3 baseline | JIT | 481.5 | 481.5 | 349.4 | 482.0 |
| AS3 lazy Tags index | Interpreter | 397.2 | 397.2 | 240.0 | 397.3 |
| AS3 lazy Tags index | JIT | 400.0 | 399.9 | 242.8 | 400.1 |
| AS2 control | Interpreter | 184.9 | 184.9 | 169.9 | 185.8 |
| AS2 control | JIT | 202.6 | 203.0 | 188.4 | 204.6 |

## Source tabs and first debugger stop

On 29 December 2026, the native Linux x86-64 SDL dummy replays used the same
player binary in both builds. DisVM used JIT for all three FlashVM modes.
The [source tabs replay](../tests/check_as3_source_tabs.py) measured two
consecutive clicks. The [nested debug replay](../tests/check_as3_bound_debug.py)
measured F5 to the first visible stop after Test Movie. Each cell gives the
median in milliseconds before and after the IDE change, from two and three
runs per mode respectively.

| FlashVM mode | First tab switch | Return tab switch | F5 to first stop |
| --- | ---: | ---: | ---: |
| Interpreter | 20.9 → 17.9 | 42.3 → 35.1 | 756 → 515 |
| Legacy JIT | 21.8 → 20.1 | 37.3 → 35.7 | 644 → 517 |
| Register JIT | 24.3 → 20.6 | 41.2 → 38.0 | 772 → 528 |

Monotonic probes put F5 to the document owner's request at 204–283 ms before
the change and 40–53 ms after it. Compilation of the linked scene took
16–22 ms. The remaining time includes scene planning, returning and publishing
the artifact, and presenting the stopped guest. A tab's retained pane patch
took 6–9 ms by the mode medians. Most of the return click's time preceded
selection of the tab body.

### Tab input after a retained pane is presented

The same native Linux x86-64 SDL dummy replay issued a return click as soon
as it observed the first editor patch. Both builds used the same DesktopView
and DisVM JIT. Each cell is the median of three runs in milliseconds from
posting the click to observing the selected editor.

| FlashVM mode | First switch, before → after | Immediate return, before → after |
| --- | ---: | ---: |
| Interpreter | 19.9 → 20.5 | 37.4 → 21.0 |
| Legacy JIT | 19.1 → 20.4 | 36.1 → 17.0 |
| Register JIT | 19.2 → 19.3 | 40.4 → 16.3 |

On the early pane-completion path, the player used to run a terminal owner
turn before polling SDL. The AS turn advanced source exchanges and analysis,
then visited the visible panes to update text layout, diagnostics, completion,
breakpoint marks and scrollbars. This occupied about 12–17 ms during traced
return clicks. The player now polls SDL immediately after presenting that pane
when the current turn has no new input or movie advancement to publish.

Press and release still independently pick a target in the live display tree.
One register-JIT trace visited 100–116 display nodes and tested 62–63 shapes
or text bounds per pick. Each pick took 3.0–4.4 ms, mostly in geometry
queries. Child ordering and mask admission took at most 0.21 ms per pick
in that trace. After click dispatch, the view selects the retained pane,
reattaches its source and focus, and presents the affected rectangle. The
file service receives the selection and the shelf publishes its own update
separately.

### Rejecting curve misses before subdivision

The picker visits siblings from front to back and stops at the first target.
The expensive part of the trace was inside the native shape checks. Each
pick rebuilt 113–125 paths from managed drawing commands. With tracing
enabled, path construction took 0.6–1.0 ms per pick, and testing their fills
and strokes took 2.3–2.9 ms. The fill test now uses Bézier control bounds
before subdivision. If the whole curve is to the right of the query point,
the endpoints determine its net ray crossings.

The same instrumented replay spent 1.3–1.4 ms per pick testing fills and
strokes after this change. The number of visited display nodes was unchanged.
In three uninstrumented runs per mode, the medians moved from the SDL
scheduling fix alone to the combined changes as follows, in milliseconds.

| FlashVM mode | First switch | Immediate return |
| --- | ---: | ---: |
| Interpreter | 20.5 → 17.6 | 21.0 → 13.2 |
| Legacy JIT | 20.4 → 17.8 | 17.0 → 15.3 |
| Register JIT | 19.3 → 17.7 | 16.3 → 14.7 |

A separate differential test matched all 57,600 results across both fill
rules, including open contours, endpoint probes and translated curves.

### Bézier crossings and stroke rejection

The hit test evaluates each curve's control-point box before subdividing.
For a fill it also tests the band parallel to the endpoint chord. This
bounds the X coordinates at the query Y. A curve wholly ahead of the ray
origin contributes the signed half-open endpoint crossing. For strokes,
the test expands the box and band by the reach of the caps and joins.
Subdivision is needed only for unresolved branches. The native tests
include remote curves adjoining visible square and butt caps.

Three paired Linux x86-64 runs tested 75 paths with quadratic and cubic
curves, open and closed contours, and endpoint and near-edge queries.
Results matched for all 57,600 comparisons. The table gives median CPU
milliseconds for each batch of geometry queries.

| Geometry | Queries | Before → after (ms) |
| --- | ---: | ---: |
| Fill, both winding rules | 28,800 | 6.70 → 5.83 |
| Round-distance stroke | 14,400 | 1,285.27 → 5.44 |
| Stroke with selected caps and joins | 14,400 | 1,730.05 → 163.02 |

The installed SDL dummy replay gives the following medians from event posting
to the visible editor update, across three interleaved runs with DisVM in JIT.

| FlashVM mode | First switch, before → after (ms) | Immediate return, before → after (ms) |
| --- | ---: | ---: |
| Interpreter | 11.8 → 9.3 | 8.7 → 8.1 |
| Legacy JIT | 9.3 → 8.9 | 8.4 → 7.5 |
| Register JIT | 10.0 → 9.0 | 8.3 → 7.7 |

### Rejecting paint before decoding its commands

Native pen commands, `drawPath` and decoded SWF shapes retain a local
control-point rectangle with each command table. The pointer query projects
that rectangle by the current affine and expands it for the selected stroke.
Only relevant contours are decoded. Decoding native records reads numeric
fields in order and applies that same affine as it copies the commands.
Pixel-hinted and projected screen-width strokes keep their exact admission
paths. A drawing restored from a graph keeps ordinary decoding until it
creates native paths of its own.

In three paired Linux x86-64 runs, each batch made 4,000 native queries
against one painted clip with a fixed affine. The mixed batch hit 2,181
points in both variants. A separate native regression matched hits at all
1,024 probe coordinates and compared the pixels with a restored drawing.

| Paint and query placement | Before → after, CPU ms |
| --- | ---: |
| 5 commands, outside the paint bounds | 6.40 → 2.73 |
| 200 commands, outside the paint bounds | 135.15 → 2.63 |
| 200 commands, mixed hits and misses | 138.36 → 48.83 |

The installed SDL dummy replay measured event posting to visible tab update
with DisVM in JIT. Each row gives the medians of three interleaved runs.

| FlashVM mode | First switch, before → after (ms) | Immediate return, before → after (ms) |
| --- | ---: | ---: |
| Interpreter | 9.6 → 9.4 | 9.2 → 6.8 |
| Legacy JIT | 9.4 → 9.2 | 8.4 → 6.9 |
| Register JIT | 9.4 → 9.6 | 8.0 → 11.0 |

Five further interleaved register-JIT runs with native presentation timestamps
gave 11.4 → 8.6 ms for the first switch and 7.7 → 7.3 ms for the return. In that
replay, median return capture-through-presentation time was 4.85 → 4.94 ms.

### Bounds for pointer targeting

The view supplies local pointer bounds for source panes, tab groups with
contained editors, both left-shelf card strips, and the minimap. The native
picker transforms the point to the pane's current coordinates. A miss skips
the subtree before mask, child-order and shape checks. An open tab popup or
source context menu temporarily removes the affected bounds.

In the instrumented Linux x86-64 register-JIT replay, one press or release
visited 84–86 nodes with bounds versus 100–116 without them. The number of
shape and text checks fell from 62–63 to 46–48. The measured native pick took
0.9–1.3 ms with bounds versus 2.5–3.4 ms without them.

The two installed views used the same player and DisVM JIT. Each row gives
the medians of three interleaved runs, in milliseconds from SDL event
posting to the first visible editor update.

| FlashVM mode | First switch, before → after | Immediate return, before → after |
| --- | ---: | ---: |
| Interpreter | 18.4 → 16.5 | 17.6 → 13.6 |
| Legacy JIT | 18.7 → 16.0 | 14.3 → 12.7 |
| Register JIT | 19.4 → 14.7 | 19.3 → 12.1 |

### One AS3 pointer route for the IDE

Before opting the desktop into Stage-owned mouse delivery, SDL followed each
AS3 press and release with a compatibility broadcast. Across two profiled
project-tab runs that pass visited 435–454 nodes and captured 226–231
potential recipients per event. Its capture, control and delivery work took
0.8–2.0 ms per event. With the opt-in the same two-click replay made zero
compatibility broadcasts, down from four. The native caret and selection
use the Stage target.

The table gives medians of three interleaved SDL dummy runs per view, with
the same native Linux x86-64 player and DisVM JIT.

| FlashVM mode | First switch, before → after (ms) | Immediate return, before → after (ms) |
| --- | ---: | ---: |
| Interpreter | 14.9 → 11.2 | 11.5 → 10.3 |
| Legacy JIT | 14.3 → 11.3 | 12.6 → 9.3 |
| Register JIT | 13.6 → 10.8 | 11.9 → 9.0 |

### Reusing the solid paints behind tabs

For a complete pane replacement the raster worker can copy the saved pixels
of its leading solid paints. The key covers the ordered commands, tile extent
and position. Later paints run in their original order on those pixels, with
the same alpha rounding as direct replay. Clipped damage and overlays with
an existing base use direct replay. The feature shares the existing context
bitmap cache and its admission budget. [Bitmap cache](../../flashVM/doc/AVM1_DISPLAY_FILTERS.md#reuse-a-rendered-layer)

On Linux x86-64, three instrumented register-JIT runs reused 19 solid
paints per switch. The median for worker rasterization and composition fell
from 3.83 to 2.37 ms across six updates of the 392 × 324 pane. Before reuse,
capturing the changed pane took 1.22–1.72 ms and SDL presentation took
0.30–0.63 ms. The latter timings cover the updated rectangle.

The table gives medians of three interleaved runs with SDL dummy and DisVM in
JIT. Timing starts at SDL event posting and ends at the first visible editor
update. The interpreter's immediate return was slower in this sample.

| FlashVM mode | First switch, before → after (ms) | Immediate return, before → after (ms) |
| --- | ---: | ---: |
| Interpreter | 12.2 → 11.5 | 9.7 → 10.9 |
| Legacy JIT | 12.9 → 10.8 | 11.2 → 7.9 |
| Register JIT | 12.6 → 9.7 | 9.6 → 8.0 |

### Register JIT and project tab selection

On native Linux x86-64 with SDL dummy, the project tabs replay posts each
click and observes the selected editor. DisVM used JIT for all samples.
An instrumented build measured four runs per mode on each side of the change.
The register JIT made zero attempts to enter a register loop during these
switches, even after it started compiling more than 256 methods. General
AVM2 methods use the original machine-code call plan. The optimized loop
bodies only run when control reaches an admitted backward branch's loop header.

| Register JIT phase | First switch, before → after | Return, before → after |
| --- | ---: | ---: |
| Native picker, press and release combined, ms | 0.87 → 0.43 | 0.52 → 0.26 |
| Display nodes visited per pick | 84 → 38 | 86 → 40 |
| AS3 selection and focus, ms | 1.67 → 2.13 | 0.72 → 0.85 |
| Capture, worker raster and SDL update, ms | 4.89 → 4.84 | 4.92 → 4.93 |

Both JITs had reached the former 256-method ceiling before the first
timed click. After removing the count limit, each attempted 648 compilations
by the first pick and 651 by presentation. The three compilations during
the first register-JIT switch took a median 0.10 ms. The return used the
cached code. The paint interval above includes queueing and the delay before
the owner resumes. The published rectangle is 392 × 324 pixels.

With instrumentation removed, three interleaved runs per build gave these
end-to-end medians from `0c146079` to the new picker and admission policy.

| FlashVM mode | First switch, ms | Return, ms |
| --- | ---: | ---: |
| Interpreter | 8.1 → 8.8 | 8.1 → 6.9 |
| Legacy JIT | 8.8 → 10.6 | 8.9 → 6.7 |
| Register JIT | 9.5 → 12.4 | 7.3 → 11.4 |

A second comparison held the new picker and IDE constant and used a
diagnostic 256-compilation guard per context. In four interleaved runs,
removing the guard changed legacy JIT from 9.35/7.40 to 8.60/7.05 ms
and register JIT from 9.25/6.75 to 8.65/7.90 ms. The two small series
show different first-switch results. Both show a slower register JIT
return with the unrestricted method count.

On the same host, the `avm2_register_flow --benchmark` mixed Number/Int32
loop took 7.212 ms in the interpreter, 8.234 ms in the legacy JIT and
0.061 ms in the register JIT. Each mode executed 532,481 guest instructions.

### Forward register regions

A controlled native x86-64 comparison used the same DesktopView, DisVM JIT,
and player sources. The control build disabled forward region admission in
the default AVM2 JIT. Each cell gives the median of three interleaved runs
in milliseconds from posting the click to observing the selected editor.

| FlashVM mode | First switch, disabled → enabled | Return, disabled → enabled |
| --- | ---: | ---: |
| Interpreter | 8.6 → 9.2 | 6.2 → 7.4 |
| Legacy JIT | 8.5 → 8.5 | 6.7 → 6.6 |
| Register JIT | 8.4 → 8.2 | 6.2 → 6.1 |

Forward regions are selected only by the default JIT. The changes in the
two control modes show the run-to-run variation at this scale. The
standalone [arithmetic and Math benchmarks](../../flashVM/doc/AVM2_ROADMAP.md#forward-register-regions-and-typed-math-calls)
time the guest computation separately.

### String indexing

The installed AS3 tab replay used the same DesktopView and SDL dummy on
native x86-64 before and after the String changes. DisVM used JIT for both
builds. Times are medians of three interleaved runs in milliseconds.

| FlashVM mode | First switch, before → after | Return, before → after |
| --- | ---: | ---: |
| Interpreter | 8.9 → 9.8 | 6.2 → 7.6 |
| Legacy JIT | 8.8 → 8.8 | 6.6 → 7.5 |
| Register JIT | 9.0 → 8.5 | 7.1 → 7.1 |

The string optimization targets text scans. The tab replay shows a much
smaller change than the [standalone scan benchmark](../../flashVM/doc/AVM2_ROADMAP.md#string-length-and-character-scans).

<a id="complete-source-tab-bitmaps"></a>
### Complete source tab bitmaps

A source tab group opts into the context's existing bitmap cache. The worker
compares its copied paint list, clipping, position and viewport dimensions
to the cached inputs. A hit supplies immutable RGBA pixels for the whole
pane. The worker composites the affected rectangle in painter order and the
window owner presents it. A paint change follows the same regional path with
a new pane raster. Clipped damage retains the pixels outside that damage.
[Pane cache](../../flashVM/src/render/movie_raster_pane_bitmap.inc) ·
[Pixel parity test](../../flashVM/tests/raster_desktop_retained_probe.inc)

The [installed replay](../tests/check_as3_source_tabs.py) can use
`--require-tab-bitmaps` to alternate between two open files for six selections
and require a bitmap hit after the first pair. It also checks the persistent
project rows, original draft and saved file through the normal editor path.

The interleaved comparison used one native Linux x86-64 player with SDL dummy
and DisVM JIT. Each mode had three runs per view. The first pair contains
six clicks across the three runs. The warm series contains twelve. Time is
the median in milliseconds from posting the click to observing the chosen
editor.

| FlashVM mode | First pair, before → after | Warm switches, before → after | Warm bitmap hits |
| --- | ---: | ---: | ---: |
| Interpreter | 7.20 → 8.25 | 5.20 → 3.45 | 12 / 12 |
| Legacy JIT | 8.25 → 8.40 | 5.70 → 4.00 | 12 / 12 |
| Register JIT | 6.95 → 8.15 | 5.35 → 3.35 | 12 / 12 |

### Retained editor gutters

The source gutter publishes its revision after painting line numbers, the
execution line, breakpoints and bookmarks. The desktop capture checks that
revision, clip identity, position, scale and quality before visiting any
of the gutter's children. A matching opaque tile is copied one row at a
time into the affected region. On a miss, the raster worker draws the
clipped branch and verifies full opacity before admitting its pixels.
The existing text raster cache supplies the memory budget.

The [detached replay](../../flashVM/tests/raster_opaque_crop.cpp) compares
all pixels across an initial capture, a cached capture, a changed revision
and a translucent crop. The [installed project replay](../tests/check_as3_source_tabs.py)
accepts `--require-gutter-bitmaps` and checks reuse before capture on repeated
tab switches. The source-gutter replay checks bookmarks, saved marks,
breakpoints and the shelf divider in both execution modes.

The interleaved Linux x86-64 comparison uses the same installed view and
the same player build with gutter stamps disabled or enabled. The native
SDL dummy replay uses DisVM JIT. Each column gives warm medians in
milliseconds, with three runs per mode and variant. The 151-line return
samples selections four and six. All six of those selections per mode
used the complete pane bitmap and skipped capture of the clean gutter.

| FlashVM mode | Short tabs, click to present | 151 lines, capture | 151 lines, click to present |
| --- | ---: | ---: | ---: |
| Interpreter | 2.95 → 2.75 | 1.008 → 0.887 | 4.20 → 3.35 |
| Legacy JIT | 3.50 → 3.15 | 1.260 → 0.844 | 5.15 → 3.95 |
| Register JIT | 3.40 → 3.45 | 1.155 → 1.008 | 3.70 → 4.90 |

The register JIT capture shortened on the 151-line tab. Time from the
click to capture and time from capture to presentation both grew in
that run. The new reuse path is scoped to the gutter.

### Extended tab switching series

Use `--measure-tabs` in the [installed replay](../tests/check_as3_source_tabs.py).
DisVM stays in JIT mode while FlashVM runs in each of three modes. A session
selects 1-line and 151-line files 34 times, excluding the first two clicks.
These Linux x86-64 SDL dummy medians in ms pool two sessions per mode and
variant. Run order was baseline, changed, changed, baseline. The v0.2888
baseline had the same phase instrumentation. The changed build retains
tab and card backgrounds, appends paths into reserved storage and composites
uniform RGBA blocks.

| FlashVM | Short tab | 151 lines | Worker, 151 lines | p95, 151 lines |
| --- | ---: | ---: | ---: | ---: |
| Interpreter | 2.797 → 2.550 | 3.084 → 3.026 | 0.453 → 0.338 | 16.595 → 22.518 |
| Legacy JIT | 3.341 → 2.752 | 3.915 → 3.101 | 0.532 → 0.369 | 10.441 → 5.654 |
| Register JIT | 3.569 → 2.251 | 4.139 → 2.987 | 0.532 → 0.354 | 8.091 → 4.168 |

Each cell compares 32 samples per side. All 384 warm selections reused
the pane bitmap. The pixel probe runs inside SDL presentation. `outside_ms`
includes input, work before capture and time inside SDL up to the probe.
Adding `sdl_ms` would count part of the interval twice. Outliers remain.
Interpreter p95 rose and one legacy JIT selection took 60.238 ms. This
local run excludes physical display latency.

### GC and input latency

The same installed test compared automatic GC scheduling before and after
[deferring work during input](../../flashVM/doc/GC_BACKGROUND.md).
The baseline was v0.2891. Run order was baseline, changed, changed, baseline
on Linux x86-64, CPUs 3–6, SDL dummy. These figures in ms pool both tab
directions, 64 warm selections per mode and variant.

| FlashVM | Median | p95 | Maximum |
| --- | ---: | ---: | ---: |
| Interpreter | 2.592 → 2.520 | 4.152 → 3.570 | 10.301 → 4.233 |
| Legacy JIT | 2.672 → 2.690 | 6.059 → 3.921 | 22.225 → 8.294 |
| Register JIT | 2.632 → 2.587 | 4.400 → 3.895 | 13.609 → 4.683 |

On the changed build, all six sessions reported GC acceptance elsewhere
and zero acceptance samples between presentations 2 and 34. This interval
includes idle turns between selections. The replay prints `unobserved` if
the player supplies no acceptance samples anywhere. The largest dispatch
sample outside the interval was 17.038 ms. Input arriving during validation
can still wait. The legacy JIT median increased slightly. The replay does
not isolate other causes of latency or establish a worst-case bound.

### Certified GC on the source-tabs replay

Ran the same `check_as3_source_tabs.py --measure-tabs` replay on Linux x86-64,
CPUs 0–3, SDL dummy, with DisVM in JIT mode. The comparison uses `8601ef223`
and the certified collector build. Three interleaved sessions per build and
mode yielded 96 warm switches per cell. Optional media, SQLite and STEPcode
were disabled in both builds. Times are in milliseconds.

| Player mode | Tab median | Tab p95 | GC acceptance p95, whole session | Longest acceptance sample |
| --- | ---: | ---: | ---: | ---: |
| Interpreter | 7.543 → 8.061 | 10.476 → 13.794 | 47.880 → 31.708 | 50.158 → 42.908 |
| Legacy JIT | 7.014 → 8.176 | 19.585 → 15.750 | 39.828 → 36.533 | 42.820 → 99.605 |
| Register JIT | 6.724 → 7.294 | 8.801 → 11.745 | 38.783 → 25.809 | 42.481 → 43.851 |

There were zero acceptance samples during the warm switches in either build.
The GC columns use the 39–42 positive dispatch samples per cell across the
whole session. A sample can include several acceptances since the last dispatch
sample and includes scheduling delays. Warm tab medians rose in all three
modes. This replay still exercises owner validation and does not establish a
pause-free IDE.

### String descriptor pages on the source-tabs replay

The same `check_as3_source_tabs.py --measure-tabs` compared v0.2905 and
v0.2906 on Linux x86-64 Release, logical CPUs 0–3, SDL dummy and DisVM in
JIT. Each build and player mode had three interleaved sessions and 96 warm
switches between 1- and 151-line files. Both builds used identical GC timing
instrumentation and disabled Media, SQLite and STEPcode. Times are in ms.

| Player mode | Tab median | Tab p95 | GC capture p95 / max | GC acceptance p95 / max |
| --- | ---: | ---: | ---: | ---: |
| Interpreter | 4.758 → 4.417 | 6.677 → 6.795 | 0.155 / 4.900 → 0.175 / 11.001 | 15.285 / 18.089 → 16.418 / 19.958 |
| Legacy stack JIT | 4.579 → 4.723 | 6.974 → 7.644 | 0.210 / 21.566 → 0.153 / 4.189 | 20.511 / 90.668 → 15.106 / 19.202 |
| Register JIT | 4.463 → 4.790 | 6.490 → 7.769 | 0.187 / 25.113 → 0.168 / 7.850 | 19.207 / 129.997 → 19.666 / 21.242 |

The warm interval had zero GC capture and acceptance samples for every
mode and build. The GC columns include roughly 4,800–5,000 capture samples
and 40–42 acceptance samples per cell over each complete session group.
A sample can include several owner turns and scheduler delay. The
interpreter's tab median improved by 7.2%. The legacy and register JIT
medians rose by 3.1% and 7.3%. The reduced JIT GC maxima did not translate
to faster warm tab switching in this run.

### Published reference versions on the source-tabs replay

The same `check_as3_source_tabs.py --measure-tabs` compared v0.2906 and
v0.2910 on Linux x86-64 Release, logical CPUs 0–3, SDL dummy and DisVM in JIT.
Three interleaved sessions per build and mode provided 96 warm switches
between the 1- and 151-line files. Media, SQLite and STEPcode were disabled
in both players. Times are in ms.

| Player mode | Tab median | Tab p95 | GC capture p95 / max | GC acceptance p95 / max |
| --- | ---: | ---: | ---: | ---: |
| Interpreter | 5.934 → 5.779 | 9.483 → 8.584 | 0.221 / 17.068 → 0.247 / 22.611 | 20.688 / 23.507 → 30.910 / 44.729 |
| Legacy stack JIT | 5.710 → 7.345 | 7.527 → 10.399 | 0.186 / 12.451 → 0.233 / 6.046 | 23.363 / 36.979 → 27.870 / 48.451 |
| Register JIT | 7.373 → 6.362 | 14.184 → 9.197 | 0.198 / 5.279 → 0.231 / 7.369 | 24.380 / 34.202 → 33.965 / 153.873 |

Both builds recorded zero GC capture and acceptance samples during the warm
switches. GC columns pool roughly 4,800–5,100 capture samples and 41–43
acceptance samples per cell across the complete sessions. A sample is elapsed
wall time for the owner and can include multiple turns and scheduler delay.
The tab median improved by 2.6% in the interpreter and 13.7% in register mode.
Legacy tabs took 28.6% longer. Acceptance p95 rose in all modes, with a large
register-mode acceptance outside the warm interval. The replay still
exercises owner validation of mutable, unversioned parts of the graph.

### Property and native root publication in the tab replay

The same `check_as3_source_tabs.py --measure-tabs` replay alternated five
sessions of each build and mode on Linux x86-64 Release, logical CPUs 0–3,
SDL dummy, DisVM in JIT mode. The control already had independent guest
clocks and published C stack roots. The published build adds property and
lease versions, audited release and reuse during resource remark. Both
players used the same desktop assets. Each cell has 160 warm clicks across
1- and 151-line sources. Owner times are for individual ordinary acceptances
across the whole session, including startup and shutdown. Times are in ms.

| FlashVM mode | Click median | Click p95 | Click median speed ratio | Owner GC p95 / max |
| --- | ---: | ---: | ---: | ---: |
| Interpreter | 6.978 → 5.864 | 10.168 → 8.936 | 1.19× | 33.918 / 62.240 → 25.344 / 46.112 |
| Legacy stack JIT | 7.986 → 6.886 | 10.958 → 9.733 | 1.16× | 25.704 / 33.762 → 25.853 / 44.389 |
| Register JIT | 7.208 → 7.074 | 11.720 → 11.905 | 1.02× | 31.409 / 246.552 → 25.612 / 161.240 |

Both builds reported zero capture and acceptance samples during the warm
switch interval in all modes. The earlier 153.873 ms dispatch sample was
outside that interval and did not time individual phases. In an intermediate
control run an individual 126.410 ms acceptance spent 52.029 ms in release
and remark and 52.885 ms in sweep. The intermediate candidate also produced
401.394 ms before the additional reuse during resource remark. The largest
final acceptance was 161.240 ms wall time and 133.726 ms owner CPU time. Its
validation, finalization, release and sweep took 112.749, 25.384,
18.651 and 4.456 ms. Ordinary validation and owner callbacks can still
stall the display outside the warm interval. The longest warm register-JIT
click took 273.927 ms with zero recorded GC capture or acceptance in that
interval.

### Checked native captures and mixed resource retirement

The same Linux x86-64 Release replay alternated five sessions of each
player and mode on logical CPUs 0–3, with SDL dummy and DisVM in JIT mode.
Each cell has 160 warm clicks. This series compared v0.2917 and the GC,
register JIT and preview changes before integrating the v0.2918 external
model viewer. Both players used the same desktop assets. Times are in ms.

| FlashVM mode | Click median | Click p95 | Median speed ratio | Owner GC p95 / max |
| --- | ---: | ---: | ---: | ---: |
| Interpreter | 8.720 → 8.256 | 10.662 → 12.683 | 1.06× | 50.317 / 96.016 → 29.154 / 76.480 |
| Legacy stack JIT | 7.693 → 9.021 | 17.754 → 20.782 | 0.85× | 45.447 / 94.918 → 34.267 / 47.777 |
| Register JIT | 8.255 → 7.890 | 10.836 → 15.644 | 1.05× | 37.785 / 108.124 → 29.360 / 103.904 |

Both builds recorded zero GC capture and acceptance samples during the
warm clicks. The maximum owner acceptance before integration took
103.904 ms, including 101.451 ms of owner CPU. Validation accounted for
89.690 ms. Finalization, release and sweep took 0.393, 9.973 and 3.849 ms.
This pass detached 276 audited payloads and still had to validate mutable
objects. The control's longest register-mode acceptance spent 77.720 ms in
release and remark. The historical 153.873 ms dispatch sample had no
phase timings.

After integrating the external 3D viewer at `df9f8460`, a second series
used the rebuilt desktop and measured five fresh sessions per mode
under the same replay conditions. The following ratios use the
interpreter in this series as the reference.

| FlashVM mode | Click median | Click p95 | Median speedup | Owner GC p95 / max |
| --- | ---: | ---: | ---: | ---: |
| Interpreter | 8.373 | 11.916 | 1.00× | 31.466 / 35.617 |
| Legacy stack JIT | 7.387 | 12.617 | 1.13× | 33.637 / 49.621 |
| Register JIT | 6.982 | 15.606 | 1.20× | 32.829 / 34.033 |

This series also recorded zero capture and acceptance samples during
warm clicks. The longest warm register-JIT click took 263.906 ms. The
corresponding 102.801 ms presentation recorded 53.268 ms in SDL.

### Callback verification on the tracing worker

The source-tab replay used the same desktop SWF and DisVM in JIT mode
for both builds. It alternated five native player sessions per mode
against v0.2920 on Linux x86-64 Release, with SDL dummy and logical CPUs
0–3. Each build and mode contributes 160 warm clicks. The integration
build used logical CPUs 4–8 during the last cycles.

| FlashVM mode | Click median, ms | Click p95, ms | Median speed ratio | Owner GC p95 / max, ms |
| --- | ---: | ---: | ---: | ---: |
| Interpreter | 7.106 → 6.731 | 14.904 → 13.230 | 1.06× | 43.002 / 92.027 → 19.782 / 94.458 |
| Legacy stack JIT | 6.695 → 7.774 | 11.089 → 20.779 | 0.86× | 30.462 / 37.144 → 25.177 / 92.716 |
| Register x64 JIT | 6.596 → 7.729 | 11.790 → 12.372 | 0.85× | 62.713 / 130.363 → 26.241 / 131.094 |

The old 118.914 ms GC sample attributed 103.608 ms jointly to resource
release and revalidation. Those phases now have independent timers, as
do the string index and string compaction. Callback verification follows
the original unresolved candidate list. The event-driven player keeps
these shells until the worker has traced another snapshot.

The candidate recorded 115 queued rechecks among 317 timed owner
acceptances across all modes, with zero synchronous release rechecks.
Its largest measured native release stage took 2.977 ms. The longest
acceptance took 131.094 ms outside the warm click interval. String
compaction accounted for 104.268 ms. Capture and acceptance counts in
the warm interval were zero for all six build and mode combinations.

The previous 263.906 ms click had 102.801 ms of associated frame work.
The old coarse SDL interval of 53.268 ms included the replay observer.
The probe now times its own readbacks and the native SDL flip separately.
In this replay a 243.341 ms click spent 216.876 ms capturing the editor
pane. The probe took 2.121 ms and the native flip 0.005 ms. The frame
trace recorded no owner GC capture or acceptance during that click.
The longest new click took 334.340 ms. Capture took 113.797 ms, the worker
took 42.314 ms and 125.620 ms elapsed from worker completion until the
display owner began presenting. These intervals are elapsed times.

### String sweep and pane timing

`FVM_PAIRED_TAB_CPU` adds per-thread processor time for owner capture and
worker rasterization. Compare those values with `FVM_PAIRED_TAB_CAPTURE` and
`FVM_PAIRED_TAB_PHASES` to distinguish time spent executing from elapsed
time. The `ready` field measures elapsed time between the end of the raster
job and the start of presentation. A CPU value of −1 means the platform
lacks that clock.

One interpreter click took 169.302 ms. The frame took 19.742 ms from
capture through SDL return, placing about 150 ms before capture. In a
separate diagnostic replay a 100.409 ms click consumed 81.546 ms of owner
CPU time. The frame took 13.922 ms, so most of the owner CPU interval fell
before the pane capture. Both intervals contained zero owner GC captures
or acceptances.

After integrating the independent FRE and 3D changes, a separate smoke
replay passed 32 warm switches in each execution mode. Outside those
switches, an owner GC turn took 258.097 ms elapsed and 243.128 ms CPU.
String compaction accounted for 240.271 ms of elapsed time. The owner
still unlinks dead addresses and compacts the live descriptor suffix.

The v0.2927 changes were compared with v0.2924 before merging the FRE
and 3D updates. The replay used identical SWF and DisVM assets,
SDL dummy and one shared SDL probe. Six alternating batches of 32 warm
switches per build and mode yielded 1,152 measurements. A preliminary
replay finished on separate CPU cores during the early batches. The
ratio compares the medians in each row.

| Mode | Median before → after, ms | p95 before → after, ms | Median speed ratio | GC acceptance p95 before → after, ms |
| --- | ---: | ---: | ---: | ---: |
| Interpreter | 7.306 → 7.163 | 15.801 → 12.630 | 1.02× | 28.036 → 19.374 |
| Legacy stack JIT | 8.485 → 7.271 | 18.137 → 11.750 | 1.17× | 24.418 → 18.675 |
| Register x64 JIT | 7.908 → 8.578 | 17.991 → 14.102 | 0.92× | 23.178 → 23.692 |

The owner logged zero GC captures and acceptances during the warm switches.

### Background disposal of string index entries and GC snapshots

The v0.2928 and v0.2927 players loaded identical SWF and DisVM assets
under SDL dummy. Six alternating batches of 32 warm switches per build
and mode yielded 1,152 measurements. Two groups of batches ran on disjoint
CPU sets. The ratio compares the medians in each row.

| Mode | Median before → after, ms | p95 before → after, ms | Median speed ratio | GC acceptance p95 before → after, ms |
| --- | ---: | ---: | ---: | ---: |
| Interpreter | 6.710 → 7.533 | 9.606 → 12.510 | 0.89× | 18.863 → 13.897 |
| Legacy stack JIT | 7.549 → 7.185 | 11.854 → 11.034 | 1.05× | 22.433 → 16.266 |
| Register x64 JIT | 6.638 → 7.706 | 11.061 → 13.646 | 0.86× | 15.688 → 17.359 |

The owner logged zero GC captures and acceptances during the warm switches.

In the same sessions, the owner p95 for string compaction fell from
5.258 to 1.852 ms in the interpreter, 5.111 to 1.967 ms in the stack JIT
and 4.347 to 2.166 ms in the register JIT. The longest owner acceptance in
the new build took 34.983 ms outside the warm switches.

The longest warm click in the new register JIT took 265.933 ms. The
recorded frame took 27.805 ms from capture to presentation. At least
238 ms elapsed before capture. The pane capture consumed 18.758 ms of
owner CPU, the raster worker 4.459 ms of CPU and the SDL flip 0.004 ms
elapsed. The log recorded no owner-side GC activity during the click.

### Grouped source scrolling

The `text-scroll-mdi` replay injects 32 fractional diagonal events with Dis
paused. A secondary editor refresh could widen the scroll rectangle to the
entire group before submission. The view defers secondary updates until
the visible scroll patch is presented or discarded. The host then wakes the
owner. The replay verifies both changed pixels and the bounds recorded by
the player in both modes.

### Forward branches in the x64 register JIT

Players v0.2930 and v0.2931 used the same SWFs, DisVM, SDL probe and SDL
dummy driver on Linux x86‑64. Twelve alternating batches of 32 warm
switches per build and mode yielded 2,304 timings. Two groups used different
CPU sets and overlapped with numeric and regression tests. The speedup column
compares the two medians in each row.

| Mode | Median before → after, ms | p95 before → after, ms | Peak before → after, ms | Median speedup |
| --- | ---: | ---: | ---: | ---: |
| Interpreter | 6.584 → 6.806 | 10.199 → 9.421 | 175.924 → 18.782 | 0.97× |
| Legacy stack JIT | 6.677 → 6.774 | 11.012 → 9.649 | 180.023 → 93.433 | 0.99× |
| x64 register JIT | 6.920 → 7.111 | 10.041 → 10.467 | 19.402 → 101.811 | 0.97× |

The register JIT tab median gives 0.96× speedup over the interpreter
and 0.95× over the stack JIT. The warm interval recorded zero owner GC
captures or acceptances. The frame took 15.754 ms in the slowest
register-mode switch at 101.811 ms. At least 86.057 ms elapsed before
the measured frame began.

The owner GC peak was 392.341 ms after the interpreter test window closed,
with 382.138 ms of thread CPU time. The validation phase that checks
current roots and candidate references took 381.623 ms.
[Owner validation](../../flashVM/src/gc/mark_sweep/collect.cpp#L143)

[Numeric runs and emitted code](../../flashVM/doc/REGISTER_JIT_ROADMAP.md)

### Shared field checks in the x64 register JIT

The first run compared v0.2933 with the v0.2936 JIT changes on the same
base, before microphone integration. Both players used the same SWFs, the DisVM build from
v0.2933, the SDL probe and the SDL dummy driver on Linux x86‑64. Twelve
alternating batches of 32 warm switches per build and mode yielded 2,304
timings. Two groups used different CPU sets and overlapped with numeric and
regression checks. The speedup column compares the two medians in each row.

| Mode | Median before → after, ms | p95 before → after, ms | Peak before → after, ms | Median speedup |
| --- | ---: | ---: | ---: | ---: |
| Interpreter | 5.816 → 4.798 | 13.466 → 9.003 | 157.953 → 73.299 | 1.21× |
| Legacy stack JIT | 5.437 → 4.724 | 12.228 → 7.495 | 68.000 → 185.368 | 1.15× |
| x64 register JIT | 4.767 → 5.106 | 7.930 → 7.867 | 169.272 → 107.135 | 0.93× |

The interpreter median divided by the register-mode median was 0.94×.
The stack JIT median divided by the register-mode median was 0.93×.
The warm interval recorded 0 GC captures and 0 acceptances.
The slowest register-mode switch took 107.135 ms, with a 98.739 ms
frame. Capturing the editor pane took 79.969 ms elapsed and 73.436 ms of
owner CPU within that frame. At least 8.396 ms elapsed before the frame began.

Outside the warm switches, owner GC acceptance peaked at 119.261 ms.
The collection itself took 118.695 ms elapsed and 118.107 ms of owner CPU.
Checking current roots and candidate references took 115.728 ms.
[Owner validation](../../flashVM/src/gc/mark_sweep/collect.cpp#L143)

[Numeric runs and emitted code](../../flashVM/doc/REGISTER_JIT_ROADMAP.md)

#### Replay on the published v0.2934 base

After microphone integration, we compared v0.2934 with that base
plus the v0.2936 JIT changes in eight alternating batches of 32 warm switches per build and mode. It
yielded 1,536 timings with the same SWFs, DisVM and SDL dummy driver.

| Mode | Median before → after, ms | p95 before → after, ms | Peak before → after, ms | Median speedup |
| --- | ---: | ---: | ---: | ---: |
| Interpreter | 4.812 → 4.629 | 7.043 → 6.793 | 10.547 → 53.992 | 1.04× |
| Legacy stack JIT | 4.977 → 4.338 | 7.289 → 6.159 | 10.352 → 13.003 | 1.15× |
| x64 register JIT | 4.902 → 4.725 | 6.780 → 6.771 | 56.456 → 16.486 | 1.04× |

The interpreter median divided by the register-mode median was 0.98×.
The stack JIT median divided by the register-mode median was 0.92×.
The warm interval recorded 0 GC captures and 0 acceptances.
The slowest register-mode switch took 16.486 ms. Its frame took
8.239 ms, with 6.137 ms of pane capture. Outside the warm
switches, owner acceptance peaked at 223.000 ms. GC work on the owner
took 221.499 ms elapsed and 149.513 ms CPU. The liveness phase took
219.065 ms elapsed.

### Precise index exits in the x64 register JIT

Release players v0.2936 and v0.2937 used the same SWFs, DisVM and SDL
dummy driver. Twelve alternating batches of 32 warm switches per build
and mode produced 2,304 timings. The two groups used different CPU sets
and ran alongside the numeric tests. The speedup compares medians in
each row.

| Mode | Median before → after, ms | p95 before → after, ms | Peak before → after, ms | Median speedup |
| --- | ---: | ---: | ---: | ---: |
| Interpreter | 4.367 → 4.429 | 6.425 → 6.692 | 8.822 → 74.711 | 0.99× |
| Legacy stack JIT | 4.579 → 4.300 | 7.434 → 6.659 | 71.333 → 19.140 | 1.06× |
| x64 register JIT | 4.551 → 4.588 | 6.802 → 7.181 | 82.001 → 100.675 | 0.99× |

The interpreter median divided by the register-mode median was 0.97×.
The stack JIT median divided by the register-mode median was 0.94×.
The warm interval recorded 0 GC captures and 0 acceptances.
The slowest register-mode switch took 100.675 ms. Its frame took
12.855 ms, with 7.216 ms of pane capture. At least 87.820 ms elapsed
before that frame began. Peak owner GC
acceptance took 87.143 ms. The owner pass took 84.492 ms elapsed and
80.109 ms CPU. Liveness validation took 72.729 ms elapsed.

[Long numeric series](../../flashVM/doc/REGISTER_JIT_ROADMAP.md)

### Conditional indexed stores in the x64 register JIT

The v0.2939 Release player and the same base with the v0.2942 JIT
changes used the same SWFs, DisVM and SDL dummy driver. Twelve
alternating batches of 32 warm switches per build
and mode produced 2,304 timings. The two groups used different CPU sets
and ran alongside the numeric tests. The speedup compares medians in
each row.

| Mode | Median before → after, ms | p95 before → after, ms | Peak before → after, ms | Median speedup |
| --- | ---: | ---: | ---: | ---: |
| Interpreter | 5.090 → 4.920 | 7.670 → 7.703 | 15.398 → 13.706 | 1.03× |
| Legacy stack JIT | 5.267 → 4.873 | 9.364 → 7.030 | 83.876 → 79.601 | 1.08× |
| x64 register JIT | 5.412 → 4.518 | 7.820 → 7.001 | 111.308 → 9.400 | 1.20× |

The interpreter median divided by the register-mode median was 1.09×.
The stack JIT median divided by the register-mode median was 1.08×.
The warm interval recorded 0 GC captures and 0 acceptances.
The slowest register-mode switch took 9.400 ms. Its frame took
3.365 ms, with 1.561 ms of pane capture (1.559 ms CPU).
The slowest stack-mode switch took 79.601 ms with a 76.793 ms frame.
It spent 24.586 ms on pane capture, 27.515 ms on raster work and 17.529 ms
between raster completion and the start of presentation.

After the warm switches, one stack-mode session spent 121.814 ms accepting
a GC result. The pass on the owner thread took 121.624 ms of elapsed time
and 112.763 ms of CPU time. Its liveness validation took 115.807 ms across
16,416 objects and 4,543 candidates. [Owner validation](../../flashVM/src/gc/mark_sweep/collect.cpp#L310)

#### Replay on the v0.2940 base

Six series of 32 warm switches per build and mode yielded 1,152
measurements. The v0.2940 player and a build on that base with the JIT
changes used the same SWFs, DisVM and SDL dummy driver.

| Mode | Median before → after, ms | p95 before → after, ms | Peak before → after, ms | Median speedup |
| --- | ---: | ---: | ---: | ---: |
| Interpreter | 5.397 → 5.239 | 7.505 → 7.417 | 21.339 → 14.154 | 1.03× |
| Legacy stack JIT | 5.743 → 5.610 | 8.394 → 8.071 | 41.515 → 21.376 | 1.02× |
| x64 register JIT | 5.325 → 5.476 | 8.483 → 8.390 | 38.818 → 14.158 | 0.97× |

The warm switches recorded 0 GC captures and 0 acceptances.
Peak GC acceptance with the JIT changes took 19.874 ms, with 13.626 ms
of liveness validation.
In the baseline, one acceptance after the warm switches took 300.543 ms.
Liveness validation took 154.697 ms and the owner release phase took
82.534 ms.

[Long numeric series](../../flashVM/doc/REGISTER_JIT_ROADMAP.md)

### Computed indexed updates in the x64 register JIT

The v0.2942 Release player and the same base with the v0.2944 JIT changes
used the same SWFs, DisVM and SDL dummy driver. Twelve alternating batches
of 32 warm switches per build
and mode produced 2,304 timings. The two groups used different CPU sets
and ran alongside the numeric tests. The speedup compares medians in
each row.

| Mode | Median before → after, ms | p95 before → after, ms | Peak before → after, ms | Median speedup |
| --- | ---: | ---: | ---: | ---: |
| Interpreter | 5.364 → 5.072 | 13.649 → 9.029 | 25.420 → 16.001 | 1.06× |
| Legacy stack JIT | 5.910 → 5.352 | 8.872 → 8.681 | 63.648 → 71.519 | 1.10× |
| x64 register JIT | 5.628 → 5.364 | 14.389 → 7.903 | 458.067 → 31.274 | 1.05× |

The interpreter median divided by the register-mode median was 0.95×.
The stack JIT median divided by the register-mode median was 1.00×.
The warm interval recorded 0 GC captures and 0 acceptances.
The slowest register-mode switch took 31.274 ms. Its frame took
7.684 ms, with 1.451 ms of pane capture (1.450 ms CPU).
The slowest stack-mode
switch took 71.519 ms with a 38.764 ms frame. It spent
4.255 ms on pane capture, 2.356 ms on raster work
and 29.082 ms between raster completion and the start of presentation. The slowest register-mode switch
in the baseline took 458.067 ms with a 30.799 ms frame.
At least 427.268 ms elapsed before the frame began.

An additional six alternating register-mode sessions per build supplied
192 warm switches on each side. The median changed from 5.200 to 4.741 ms,
p95 from 7.462 to 6.768 ms, and the maximum from 72.464 to 86.021 ms.
The frame for the 86.021 ms switch took 14.020 ms.

Peak owner GC acceptance with the JIT changes outside the warm switches took
90.476 ms. The release phase took 33.035 ms, finalizers took 25.663 ms,
and liveness validation took 11.875 ms. One acceptance in the baseline
took 121.035 ms, including 116.821 ms of liveness validation.
[Owner acceptance](../../flashVM/src/gc/mark_sweep/collect.cpp#L310)

[Long numeric series](../../flashVM/doc/REGISTER_JIT_ROADMAP.md)

### Indexed updates through locals in the x64 register JIT

The v0.2946 Release player and the same base with the v0.2948 JIT changes
used the same SWFs, DisVM and SDL dummy driver. Twelve alternating
batches of 32 warm switches per build
and mode produced 2,304 timings. The two groups used different CPU sets
and ran alongside the numeric tests. The speedup compares medians in
each row.

| Mode | Median before → after, ms | p95 before → after, ms | Peak before → after, ms | Median speedup |
| --- | ---: | ---: | ---: | ---: |
| Interpreter | 5.113 → 5.517 | 7.821 → 7.752 | 41.693 → 104.176 | 0.93× |
| Legacy stack JIT | 5.089 → 4.552 | 7.388 → 7.481 | 139.260 → 74.254 | 1.12× |
| x64 register JIT | 5.236 → 4.690 | 7.127 → 6.783 | 69.722 → 34.527 | 1.12× |

The interpreter median divided by the register-mode median was 1.18×.
The stack JIT median divided by the register-mode median was 0.97×.
The warm interval recorded 0 GC captures and 0 acceptances.
The slowest register-mode switch took 34.527 ms. Its frame took
5.240 ms, with 1.864 ms of pane capture (1.863 ms CPU).
The slowest stack-mode
switch took 74.254 ms with a 5.804 ms frame. It spent
2.414 ms on pane capture, 1.427 ms on raster work
and 0.054 ms between raster completion and the start of presentation. The slowest register-mode switch
in the baseline took 69.722 ms with a 12.810 ms frame.
At least 56.912 ms elapsed before the frame began.

Outside the warm switches, owner GC acceptance peaked at 214.790 ms in
the baseline and 195.620 ms in the build with the JIT changes. Liveness
validation took 211.180 ms and 191.457 ms within those passes.
[Owner acceptance](../../flashVM/src/gc/mark_sweep/collect.cpp#L310)

[Long numeric series](../../flashVM/doc/REGISTER_JIT_ROADMAP.md)

### Stored Boolean predicates in the x64 register JIT

Release players v0.2949 and v0.2950 used the same SWFs, DisVM and SDL
dummy driver. Twelve alternating batches of 32 warm switches per build
and mode produced 2,304 timings. The two groups used different CPU sets
and ran alongside the numeric tests. The speedup compares medians in
each row.

| Mode | Median before → after, ms | p95 before → after, ms | Peak before → after, ms | Median speedup |
| --- | ---: | ---: | ---: | ---: |
| Interpreter | 5.400 → 5.453 | 8.383 → 7.728 | 16.307 → 21.300 | 0.99× |
| Legacy stack JIT | 5.534 → 5.649 | 7.769 → 8.657 | 154.829 → 156.494 | 0.98× |
| x64 register JIT | 5.374 → 5.467 | 7.521 → 7.935 | 51.263 → 61.282 | 0.98× |

The interpreter median divided by the register-mode median was 1.00×.
The stack JIT median divided by the register-mode median was 1.03×.
The warm interval recorded 0 GC captures and 0 acceptances.
The slowest register-mode switch took 61.282 ms. Its frame took
8.327 ms, with 4.145 ms of pane capture (4.144 ms CPU).
The slowest stack-mode
switch took 156.494 ms with a 98.829 ms frame. It spent
12.134 ms on pane capture, 26.203 ms on raster work
and 34.866 ms between raster completion and the start of presentation. The slowest register-mode switch
in the baseline took 51.263 ms with a 19.870 ms frame.
At least 31.393 ms elapsed before the frame began.

Three additional paired runs in the register mode yielded 96 warm
switches per build. The median changed from 5.104 to 4.391 ms, p95
from 6.842 to 6.398 ms, and the maximum from 7.657 to 8.175 ms.

Outside the warm switches, owner GC acceptance peaked at 94.181 ms in
the baseline and 105.358 ms in the candidate. Liveness validation took
92.614 ms and 103.092 ms within those passes. The second sample was in
the interpreter session.
[Owner acceptance](../../flashVM/src/gc/mark_sweep/collect.cpp#L310)

[Long numeric series](../../flashVM/doc/REGISTER_JIT_ROADMAP.md)

### Direct continuation checks in the x64 register JIT

The v0.2951 Release player and the same base with the v0.2953 JIT changes
used the same SWFs, DisVM and SDL dummy driver. Eight alternating batches
of 32 warm switches per build
and mode produced 1,536 timings. The two groups used different CPU sets
and ran alongside the numeric tests. The speedup compares medians in
each row.

| Mode | Median before → after, ms | p95 before → after, ms | Peak before → after, ms | Median speedup |
| --- | ---: | ---: | ---: | ---: |
| Interpreter | 5.373 → 4.783 | 8.412 → 7.432 | 10.704 → 73.414 | 1.12× |
| Legacy stack JIT | 4.902 → 5.066 | 7.501 → 7.021 | 16.201 → 34.902 | 0.97× |
| x64 register JIT | 5.245 → 5.178 | 7.874 → 7.456 | 16.592 → 9.360 | 1.01× |

The interpreter median divided by the register-mode median was 0.92×.
The stack JIT median divided by the register-mode median was 0.98×.
The warm interval recorded 0 GC captures and 0 acceptances.
The slowest register-mode switch took 9.360 ms. Its frame took
2.579 ms, with 1.205 ms of pane capture (1.205 ms CPU).
The slowest stack-mode
switch took 34.902 ms with a 32.441 ms frame. It spent
1.046 ms on pane capture, 0.763 ms on raster work
and 29.828 ms between raster completion and the start of presentation. The slowest register-mode switch
in the baseline took 16.592 ms with a 5.426 ms frame.
At least 11.166 ms elapsed before the frame began.

The peak GC acceptance outside the warm switches was 59.871 ms in the
interpreter. The owner pass included 34.414 ms for release and 8.697 ms
for liveness validation.
[Owner acceptance](../../flashVM/src/gc/mark_sweep/collect.cpp#L310)

[Long numeric series](../../flashVM/doc/REGISTER_JIT_ROADMAP.md)

### Stored Boolean branches in the x64 register JIT

Both v0.2953 and v0.2954 used the same SWFs, DisVM, probe and SDL dummy driver.
Each build and mode used 16 batches of 32 warm switches for 3,072 timings.
The build order alternated. Two sets of batches ran in parallel on separate
CPU sets and overlapped with numeric checks.

| Mode | Median before → after, ms | p95 before → after, ms | Peak before → after, ms | Median speedup |
| --- | ---: | ---: | ---: | ---: |
| Interpreter | 5.955 → 5.880 | 9.067 → 8.649 | 64.141 → 19.108 | 1.01× |
| Legacy stack JIT | 6.295 → 6.048 | 11.784 → 10.048 | 134.963 → 60.156 | 1.04× |
| x64 register JIT | 5.802 → 6.210 | 8.293 → 9.905 | 66.956 → 86.343 | 0.93× |

The interpreter median divided by the x64 median was 0.95×. The
corresponding legacy stack JIT ratio was 0.97×. The warm switches
recorded 0 GC captures and 0 GC acceptances.
The slowest x64 switch took 86.343 ms, including a 79.669 ms frame.
The render worker spent 25.634 ms elapsed and 19.248 ms of CPU
time. The ready frame waited 33.599 ms before presentation, and SDL
presentation took 16.888 ms. The base stack JIT peak was
134.963 ms, including a 13.207 ms frame. At least
121.756 ms elapsed before the frame began.

#### Recheck on a separate CPU set

Four additional paired batches provided 768 switch timings.

| Mode | Median before → after, ms | p95 before → after, ms | Peak before → after, ms | Median speedup |
| --- | ---: | ---: | ---: | ---: |
| Interpreter | 4.518 → 4.942 | 6.841 → 8.112 | 10.531 → 111.430 | 0.91× |
| Legacy stack JIT | 5.041 → 5.558 | 7.935 → 7.728 | 10.500 → 28.047 | 0.91× |
| x64 register JIT | 5.604 → 4.991 | 8.691 → 7.825 | 17.097 → 8.188 | 1.12× |

In a separate replay with owner GC phase timing enabled, the peak owner
acceptance outside the warm switches took 162.806 ms on v0.2953
and 15.851 ms on v0.2954. Liveness checks took
152.403 and 14.499 ms respectively. The whole
owner pass used 69.469 and 8.439 ms of CPU
time respectively.

[Long numeric series](../../flashVM/doc/REGISTER_JIT_ROADMAP.md#v02954-branch-bodies-after-stored-booleans-on-x64)

### Live locals in the x64 register JIT

Both v0.2955 and v0.2956 used the same SWFs, DisVM, probe and SDL dummy driver.
Each build and mode used 16 batches of 32 warm switches for 3,072 timings.
The build order alternated. Three sets of batches ran on separate CPU
sets and overlapped with numeric checks.

| Mode | Median before → after, ms | p95 before → after, ms | Peak before → after, ms | Median speedup |
| --- | ---: | ---: | ---: | ---: |
| Interpreter | 5.614 → 5.988 | 10.122 → 9.432 | 149.029 → 66.066 | 0.94× |
| Legacy stack JIT | 6.144 → 6.514 | 9.433 → 9.029 | 166.403 → 138.954 | 0.94× |
| x64 register JIT | 5.611 → 5.766 | 10.227 → 8.234 | 82.556 → 65.808 | 0.97× |

The interpreter median divided by the x64 median was 1.04×. The
corresponding legacy stack JIT ratio was 1.13×. The warm switches
recorded 0 GC captures and 0 GC acceptances.
The slowest x64 switch took 65.808 ms, including a 28.916 ms frame.
The render worker spent 4.385 ms elapsed and 4.256 ms of CPU
time. The ready frame waited 1.158 ms before presentation, and SDL
presentation took 16.440 ms. The v0.2956 legacy stack JIT peak
was 138.954 ms, with 80.825 ms in panel capture
and 76.263 ms of capture CPU time. In the baseline peak
of 166.403 ms, the ready frame waited 31.669 ms,
and the measurement pixel probe consumed 4.354 ms inside SDL presentation.

In one separately instrumented paired batch, the peak owner acceptance
outside the warm switches took 89.286 ms on v0.2955
and 31.562 ms on v0.2956. Liveness checks took
88.722 and 26.780 ms respectively. The
owner pass used 34.803 and 10.133 ms of CPU time.

[Long numeric series](../../flashVM/doc/REGISTER_JIT_ROADMAP.md#v02956-live-locals-and-register-saves-on-x64)

### Int32 results in local registers in the x64 JIT

The v0.2957 player and the same base with the v0.2959 JIT changes used
the same SWFs, DisVM, probe and SDL dummy driver.
Each build and mode used 16 batches of 32 warm switches for 3,072 timings.
The build order alternated. Three sets of batches ran on separate CPU
sets and overlapped with numeric checks.

| Mode | Median before → after, ms | p95 before → after, ms | Peak before → after, ms | Median speedup |
| --- | ---: | ---: | ---: | ---: |
| Interpreter | 5.378 → 5.217 | 7.854 → 7.926 | 59.597 → 59.830 | 1.03× |
| Legacy stack JIT | 5.732 → 5.354 | 11.421 → 8.933 | 71.169 → 44.452 | 1.07× |
| x64 register JIT | 5.522 → 5.202 | 8.633 → 8.182 | 77.718 → 78.772 | 1.06× |

The interpreter median divided by the x64 median was 1.00×. The
corresponding legacy stack JIT ratio was 1.03×. The warm switches
recorded 0 GC captures and 0 GC acceptances.
The slowest x64 switch took 78.772 ms, including a 10.295 ms frame.
The render worker spent 4.078 ms elapsed and 3.136 ms of CPU
time. At least 68.477 ms elapsed before the frame began.
The ready frame waited 0.663 ms before presentation, and SDL
presentation took 2.790 ms. The candidate legacy stack JIT peak
was 44.452 ms, with 2.693 ms in panel capture
and 2.576 ms of capture CPU time. In the baseline peak
of 71.169 ms, the ready frame waited 1.534 ms,
and the measurement pixel probe consumed 4.697 ms inside SDL presentation.

In one separately instrumented paired batch, the peak owner acceptance
outside the warm switches took 25.342 ms on v0.2957
and 317.905 ms on the JIT candidate. Liveness checks took
23.080 and 313.195 ms respectively. The
owner pass used 7.525 and 298.933 ms of CPU time.
The peak covered 14,639 objects and 3,761 candidates. Validation includes
visiting current roots and kept-object edges on the owner thread. In six
additional pairs running only the stack JIT, the highest owner acceptance
times were 84.296 and 143.332 ms. String sweep took
125.928 ms of the candidate peak on recheck. The first profile
recorded 321.129 ms in the outer acceptance call before tab warmup.
[Owner pass](../../flashVM/src/gc/mark_sweep/collect.cpp#L310)

[Long numeric series](../../flashVM/doc/REGISTER_JIT_ROADMAP.md#v02959-int32-results-in-local-registers-on-x64)

### Mixed local registers on x64 in the AS3 tab replay

The v0.2960 player and the same base with the v0.2964 allocator change
used the same AS3 desktop assets, DisVM, inputs, SDL probe and dummy
driver on Linux x86‑64. Each build and mode used 16 batches of 32 warm
switches, for 3,072 timings. The build order alternated.

| Mode | Median before → after, ms | p95 before → after, ms | Peak before → after, ms | Median speedup |
| --- | ---: | ---: | ---: | ---: |
| Interpreter | 3.607 → 3.780 | 5.342 → 5.803 | 12.915 → 45.123 | 0.95× |
| Legacy stack JIT | 3.899 → 3.921 | 5.773 → 6.105 | 30.784 → 77.891 | 0.99× |
| x64 register JIT | 3.624 → 3.720 | 6.034 → 5.428 | 31.765 → 20.939 | 0.97× |

The interpreter median divided by the x64 median was 1.02×. The legacy stack JIT ratio was 1.05×. The warm switches recorded zero GC captures and acceptances.
The slowest x64 switch in the new build took 20.939 ms. Panel capture took 14.920 ms, the render worker took 0.666 ms, the ready frame waited 2.159 ms and SDL presentation took 0.485 ms.
The new build's legacy stack JIT peak was 77.891 ms, including 28.208 ms
of render worker time, 9.527 ms waiting for presentation and 7.700 ms for
panel capture.
A separate tab replay after integration on top of v0.2963 passed in all three modes.

[Long numeric series](../../flashVM/doc/REGISTER_JIT_ROADMAP.md#v02964-local-result-registers-in-mixed-x64-regions)

### Adjacent x64 branches in the AS3 tab replay

The two players used the same v0.2965 base with the forward scanner
object replaced for the v0.2967 comparison. Both used identical AS3
desktop assets, DisVM, inputs, SDL probe and dummy driver.
On Linux x86‑64, each build and mode used 16 batches of
32 warm switches, for 3,072 timings. The build order alternated.
Each mode's series ran on a separate pair of CPUs.

| Mode | Median before → after, ms | p95 before → after, ms | Peak before → after, ms |
| --- | ---: | ---: | ---: |
| Interpreter | 3.961 → 3.748 | 8.699 → 5.884 | 88.015 → 82.303 |
| Legacy stack JIT | 4.031 → 3.998 | 6.298 → 7.128 | 40.358 → 18.719 |
| x64 register JIT | 3.723 → 4.098 | 5.755 → 6.278 | 11.417 → 12.599 |

The interpreter median divided by the x64 median was 0.91×.
The legacy stack JIT ratio was 0.98×. Warm switches recorded zero
GC captures and acceptances. The slowest x64 switch in the new build
included 9.713 ms waiting to present the ready frame. Median ready-frame
wait on the short tab rose from 0.062 to 0.239 ms, and on the long tab
from 0.061 to 0.177 ms. The interpreter peak included 48.229 ms waiting
for presentation and 25.304 ms on the render worker.
In eight additional pairs in x64 mode, the median moved from 3.934 to
3.722 ms and p95 from 5.725 to 5.683 ms. The separate replay after
integration on top of v0.2966 passed in all three modes.

[Long numeric series](../../flashVM/doc/REGISTER_JIT_ROADMAP.md#v02967-adjacent-scalar-branches-in-one-x64-region)

### Explicit x64 branches in the AS3 tab replay

The v0.2967 player and a build on the same base with the v0.2968 branch
changes used the same AS3 desktop assets, DisVM, inputs, SDL probe and
dummy driver. On Linux x86‑64, each build and mode used 16 batches of
32 warm switches, for 3,072 timings. The build order alternated.
Each mode's series ran on a separate pair of CPUs.

| Mode | Median before → after, ms | p95 before → after, ms | Peak before → after, ms |
| --- | ---: | ---: | ---: |
| Interpreter | 3.802 → 4.193 | 7.369 → 6.747 | 24.986 → 8.641 |
| Legacy stack JIT | 4.492 → 4.261 | 7.326 → 7.492 | 18.122 → 41.994 |
| x64 register JIT | 4.232 → 4.488 | 6.420 → 6.351 | 27.703 → 33.248 |

The interpreter and stack JIT medians divided by the x64 median were
0.93× and 0.95×. The candidate x64 peak included 17.818 ms waiting to
present the ready frame and 5.472 ms in SDL presentation. The candidate
legacy peak included 26.187 ms in panel capture. No GC captures or
acceptances were logged during the warm switches.

Eight additional x64 pairs moved the median from 3.534 to 3.950 ms
and p95 from 6.129 to 6.057 ms. The short tab median was 3.251 → 3.243 ms
and the long tab median was 3.721 → 4.540 ms. On the long tab, median
capture was 0.938 → 1.212 ms, worker time 0.478 → 0.609 ms, and ready-frame
wait 0.045 → 0.463 ms. The worst switch in this recheck took 65.162 ms,
including 33.796 ms for panel capture and 11.466 ms on the render worker.
The release build passed a separate replay in all three modes.

[Long numeric series](../../flashVM/doc/REGISTER_JIT_ROADMAP.md#v02968-as3-compiler-branches-with-two-explicit-jumps)

### Successive x64 branches in the AS3 tab replay

The v0.2968 player and the same base with the v0.2970 JIT changes used
identical AS3 desktop assets, DisVM, inputs, SDL probe and dummy driver.
On Linux x86‑64, each build and mode used 16 batches of 32 warm
switches, for 3,072 timings. The build order alternated. Each mode's
series ran on a separate pair of CPUs.

| Mode | Median before → after, ms | p95 before → after, ms | Peak before → after, ms | Median ratio |
| --- | ---: | ---: | ---: | ---: |
| Interpreter | 4.310 → 3.758 | 8.656 → 6.019 | 40.089 → 38.158 | 1.15× |
| Legacy stack JIT | 4.143 → 4.535 | 5.974 → 8.682 | 78.231 → 74.496 | 0.91× |
| x64 register JIT | 4.539 → 4.038 | 7.590 → 6.119 | 101.779 → 22.186 | 1.12× |

Dividing the interpreter and stack JIT medians by the x64 median gave
0.93× and 1.12× in the candidate. The same comparison across unchanged
execution modes varied between builds. The warm switches recorded zero
GC captures and acceptances on the owner thread.

At the 101.779 ms baseline x64 peak, the instrumented phases summed to
14.168 ms. The remainder is outside those phases. The candidate x64 peak
included 9.382 ms on the render worker, 3.774 ms in SDL presentation and
2.608 ms waiting with a ready frame. The candidate interpreter peak
included 30.816 ms in panel capture.

Eight additional x64 pairs replayed 512 warm switches. The median moved
from 3.619 to 3.888 ms and p95 from 4.782 to 5.824 ms. The candidate peak
was 49.317 ms, with 43.158 ms outside the instrumented phases. The
short-tab median moved from 3.196 to 3.474 ms and the long-tab median
from 4.010 to 4.205 ms. The direction of the x64 median change differed
between the two series. The release build with the freshly built desktop
package passed a separate replay in all three modes.

[Long numeric series](../../flashVM/doc/REGISTER_JIT_ROADMAP.md#v02970-successive-as3-branches-in-one-x64-region)

### Multiple conditional writes in the AS3 tab replay

The comparison used a shared v0.2974 Release build, changing only the
two JIT objects for lowering and emitting the new x64 regions. The
AS3 desktop assets, DisVM, inputs, SDL probe and dummy driver were identical.
Each build and mode used 16 batches of 32 warm switches on Linux x86‑64,
for 3,072 timings. The order alternated within each pair of batches. Each
mode ran on its own pair of CPUs.

| Mode | Median before → after, ms | p95 before → after, ms | Peak before → after, ms | Median ratio |
| --- | ---: | ---: | ---: | ---: |
| Interpreter | 4.551 → 4.316 | 8.619 → 11.322 | 16.026 → 73.104 | 1.05× |
| Legacy stack JIT | 4.143 → 4.253 | 7.686 → 8.444 | 24.429 → 34.310 | 0.97× |
| x64 register JIT | 4.566 → 4.348 | 6.872 → 8.603 | 115.726 → 49.402 | 1.05× |

Dividing the candidate interpreter and stack JIT medians by the x64
median gives 0.99× and 0.98×. Warm switches recorded zero GC capture
and acceptance turns on the owner thread. The 115.726 ms baseline x64
peak included 30.932 ms on the render worker. Outside panel capture,
submission, worker time and ready-frame wait, 73.745 ms remained.
The same remainder at the 49.402 ms candidate x64 peak was 41.467 ms.
This accounting omits a separate subtraction for SDL time because that
phase overlaps the pixel probe.

Eight additional x64 pairs replayed 512 warm switches. The median was
3.982 → 4.073 ms, p95 was 5.697 → 5.423 ms, and the maximum was
27.592 → 6.411 ms. The two series differed in the direction of their
median and p95 changes. A separate replay of the release build passed in
all three modes with the installed AS3 desktop.

[Long numeric series](../../flashVM/doc/REGISTER_JIT_ROADMAP.md#v02978-multiple-conditional-writes-in-an-x64-region)

### Nested x64 branches in the AS3 tab replay

The two players used Release builds on the same v0.2979 base with the
same AS3 desktop assets, DisVM, inputs, SDL probe and dummy driver.
Each build and mode used 16 batches of 32 warm switches on Linux
x86‑64, for 3,072 timings. The build order alternated. Each mode's
series ran on its own pair of CPUs.

| Mode | Median before → after, ms | p95 before → after, ms | Peak before → after, ms | Median ratio |
| --- | ---: | ---: | ---: | ---: |
| Interpreter | 4.026 → 3.935 | 5.640 → 7.313 | 15.594 → 23.413 | 1.02× |
| Legacy stack JIT | 4.243 → 4.018 | 7.424 → 7.269 | 20.155 → 15.207 | 1.06× |
| x64 register JIT | 4.162 → 4.208 | 7.207 → 8.763 | 16.711 → 168.748 | 0.99× |

Dividing the candidate interpreter and stack JIT medians by the x64
median gives 0.94× and 0.95×. Warm switches recorded zero GC capture
and acceptance turns on the owner thread. The candidate x64 peak of
168.748 ms included 11.105 ms of panel capture, 4.705 ms on the
raster worker and 0.726 ms waiting with a ready frame. Outside capture,
submission, worker time and ready-frame wait, 152.131 ms remained.
SDL presentation overlaps the pixel check, so the remainder omits
a separate subtraction for SDL time.

Eight additional x64 pairs replayed 512 warm switches. The median was
3.871 → 4.062 ms, p95 was 6.126 → 5.755 ms, and the maximum was
24.164 → 25.366 ms. The candidate median rose in both series. The
direction of the p95 change differed. The release player passed a
separate replay with the installed AS3 desktop in all three modes.

[Long numeric series](../../flashVM/doc/REGISTER_JIT_ROADMAP.md#v02982-nested-as3-branches-in-one-x64-region)

### Typed x64 calls in the AS3 tab replay

The v0.2982 Release player and the isolated build with the x64 changes
of v0.2985 used the same AS3 desktop assets,
DisVM, SDL dummy driver, event probe and short and long source files.
Each build and mode used 16 batches of 32 warm switches on Linux x86‑64,
for 3,072 timings. The build order alternated within each mode and each
mode ran on its own pair of CPUs.

| Mode | Median before → after, ms | p95 before → after, ms | Peak before → after, ms | Median ratio |
| --- | ---: | ---: | ---: | ---: |
| Interpreter | 4.017 → 4.046 | 6.470 → 7.996 | 22.701 → 102.288 | 0.99× |
| Legacy stack JIT | 3.966 → 3.793 | 6.063 → 6.138 | 143.433 → 18.814 | 1.05× |
| x64 register JIT | 4.226 → 3.837 | 8.036 → 5.888 | 67.224 → 18.104 | 1.10× |

The candidate interpreter and stack JIT medians divided by the x64 median
were 1.05× and 0.99×. Warm switches recorded zero owner GC captures and
acceptances. The longest candidate switch was in interpreter mode.
Of its 102.288 ms, 4.227 ms were in capture, 0.136 ms in submission,
5.196 ms on the worker, and 0.156 ms in the ready-frame wait. The
remaining 92.573 ms fell outside those phases. SDL presentation
overlaps the pixel probe.

An instrumented recheck used eight more pairs per mode for the interpreter
and x64. In x64, the median was 3.950 → 3.970 ms, p95 was 5.639 → 6.355 ms,
and the peak was 10.084 → 11.022 ms. The candidate interpreter's longest
switch took 65.666 ms, including 54.205 ms of display-owner CPU time from
event posting to pixel acknowledgement. The recheck recorded zero warm
owner GC captures or acceptances.

[Long numeric series](../../flashVM/doc/REGISTER_JIT_ROADMAP.md#v02985-typed-calls-and-returns-inside-x64-forward-regions)

### Input before pane capture in the AS3 tab replay

An instrumented replay of the v0.2985 interpreter measured 384 warm
switches with the same desktop assets. The median switch took 3.356 ms.
From SDL event posting to the start of capture took 1.747 ms. The SDL
queue accounted for a median 0.071 ms. The owner's `pump_clip_input`
took 1.549 ms to deliver input through the stage and run its handlers.
The subsequent terminal callback took 0.036 ms in the median.

The retained-tab path selects the pane in the stage event handler, binds
the resident source field and moves focus. A following terminal callback
can then queue the selected pane before processing document service replies.
The longest instrumented click took 56.444 ms. The input pump accounted
for 16.388 ms and capture through the start of presentation for 33.563 ms.
Another click spent 21.800 ms in the replay's pixel probe. The previous
102.288 ms sample lacked these individual timestamps. The instrumented
warm interval recorded zero owner GC captures or acceptances.

[SDL input delivery](../../flashVM/frontend/common/sdl_window.c#L1395) · [Local tab selection](DesktopView.as3#L446) · [Publishing the selected pane](WorkspaceLayout.as3#L815)

### Direct x64 returns in the AS3 tab replay

The v0.2985 Release player and an isolated v0.2989 x64 candidate replayed
the same short and long source tabs with the same AS3 desktop assets and
SDL dummy driver. The order alternated in 16 pairs of batches per mode,
with 32 warm switches per batch, for 3,072 timings on Linux x86‑64. Each
mode ran on its own pair of CPUs.

| Mode | Median before → after, ms | p95 before → after, ms | Peak before → after, ms | Median ratio |
| --- | ---: | ---: | ---: | ---: |
| Interpreter | 3.950 → 3.864 | 8.038 → 5.730 | 20.008 → 46.414 | 1.02× |
| Legacy stack JIT | 4.024 → 4.013 | 6.097 → 5.944 | 74.825 → 53.923 | 1.00× |
| x64 register JIT | 4.027 → 3.913 | 6.794 → 6.518 | 10.456 → 9.338 | 1.03× |

On the candidate, the interpreter and stack JIT medians divided by the x64
median were 0.99× and 1.03×. The warm series recorded zero owner GC captures
and acceptances. The 46.414 ms interpreter sample spent 33.381 ms capturing
the pane and 7.610 ms on the raster worker. Of the 53.923 ms stack JIT peak,
48.303 ms fell outside capture, submission, raster work and the ready-frame
wait. Those samples have the original coarse timings.

[Long numeric series](../../flashVM/doc/REGISTER_JIT_ROADMAP.md#v02989-direct-returns-from-x64-register-methods)

### x64 counted loops in the AS3 tab replay

The source-tab replay compared the v0.2990 player with a build containing
the x64 change from v0.2994. The players shared the IDE assets, DisVM
and the SDL dummy driver on Linux x86‑64. Each mode alternated build order
in six pairs of launches with 128 warm switches per launch, for 4,608
timings. The short and long source alternated. Each mode used a separate
pair of CPUs.

| Mode | Median before → after, ms | p95 before → after, ms | Peak before → after, ms | Median ratio |
| --- | ---: | ---: | ---: | ---: |
| Interpreter | 9.534 → 9.038 | 18.234 → 13.914 | 43.976 → 23.010 | 1.05× |
| Legacy stack JIT | 9.708 → 9.712 | 16.208 → 15.422 | 55.495 → 23.374 | 1.00× |
| x64 register JIT | 9.014 → 9.297 | 16.200 → 13.937 | 27.769 → 82.475 | 0.97× |

The warm intervals recorded 5 active owner GC captures and
acceptances across all three modes.

The candidate x64 peak was 82.475 ms. Of that time, 73.768 ms elapsed
between the end of raster work and the start of presentation. Raster work
took 1.168 ms. [Phase boundaries](../../flashVM/src/styxrpc/player_view_damage_raster.inc#L242)

A separate x64 recheck measured 512 warm switches. The median was
8.302 → 8.980 ms, p95 14.020 → 14.164 ms, and the peak 18.373 → 230.225 ms.
In that candidate peak, at least 225.6 ms elapsed between posting
the event and pane capture. The recheck recorded zero warm owner GC
captures and acceptances.

[Long numeric series](../../flashVM/doc/REGISTER_JIT_ROADMAP.md#v02994-counted-loops-inside-returning-x64-methods)

### Early x64 loop exits in the AS3 tab replay

The Release replay used the same short and long source tabs, IDE assets,
DisVM and SDL dummy driver on Linux x86‑64. It isolated the x64 changes in
v0.2998 against the v0.2994 register JIT on the same desktop player base.
Each mode used six pairs of launches with alternating build order and
128 warm switches per launch. The totals were 768 switches per build and
mode and 4,608 switches overall. Each mode used a separate pair of CPUs.

| Mode | Median before → after, ms | p95 before → after, ms | Peak before → after, ms | Median ratio |
| --- | ---: | ---: | ---: | ---: |
| Interpreter | 8.549 → 8.220 | 14.743 → 13.795 | 36.263 → 29.522 | 1.04× |
| Legacy stack JIT | 8.747 → 8.957 | 13.956 → 16.245 | 47.223 → 22.780 | 0.98× |
| x64 register JIT | 8.878 → 8.622 | 13.929 → 16.704 | 25.358 → 32.753 | 1.03× |

The candidate interpreter and stack JIT medians divided by the x64 median
were 0.95× and 1.04×. Warm intervals recorded zero GC captures and
acceptances on the owner thread.

The longest candidate x64 switch took 32.753 ms. At least 23.947 ms
elapsed from event posting to pane capture after allowing for the full SDL
presentation measurement. Pane capture took 4.265 ms and the raster
worker took 1.527 ms. The breakdown identifies the interval before capture.
The [input phase measurements](#input-before-pane-capture-in-the-as3-tab-replay)
break down delivery and handlers on a separate replay.

A second x64 replay used four alternating pairs on another pair of CPUs,
with 512 warm switches per build. The median was 13.806 → 8.764 ms, p95
36.561 → 24.487 ms, and the peak 63.798 → 36.167 ms. The candidate had
lower p95 in three of the four pairs. The baseline recorded ten active
owner GC captures and five acceptances in warm intervals. The candidate
recorded zero of each.

[Tab phase boundaries](../../flashVM/src/styxrpc/player_view_damage_raster.inc#L242) · [Numeric series](../../flashVM/doc/REGISTER_JIT_ROADMAP.md#v02998-early-exits-from-x64-counted-loops)

### General x64 loops in the AS3 tab replay

The Release replay isolated the v0.3000 JIT change against v0.2998 on
the same desktop player base. The players shared the short and long AS3
source tabs, the IDE and DisVM assets, and the SDL dummy driver on
Linux x86‑64. Each mode alternated build order in six pairs of launches
with 128 warm switches per launch. Each mode used a separate pair of
CPUs. There were 768 switches per build and mode and 4,608 overall.

| Mode | Median before → after, ms | p95 before → after, ms | Peak before → after, ms | Median ratio |
| --- | ---: | ---: | ---: | ---: |
| Interpreter | 9.202 → 9.462 | 16.605 → 17.539 | 55.430 → 95.251 | 0.973× |
| Legacy stack JIT | 9.453 → 9.950 | 16.255 → 17.492 | 38.202 → 42.928 | 0.950× |
| x64 register JIT | 9.404 → 9.551 | 15.562 → 15.426 | 41.589 → 52.882 | 0.985× |

The candidate interpreter and stack JIT medians divided by the x64
median were 0.99× and 1.04×. Warm owner GC recorded two captures on the
baseline interpreter, taking 8.522 ms in total. The candidate recorded
zero warm owner GC captures and acceptances in all three modes.

The candidate x64 peak of 52.882 ms included 36.253 ms from the end of
raster work to presentation start and 1.273 ms of raster work. In the
95.251 ms candidate interpreter peak, at least 91.488 ms elapsed from
posting the event to pane capture.

An x64 recheck used four alternating pairs on another pair of CPUs for
1,024 switches. The median was 7.954 → 8.393 ms, p95 12.093 → 13.208 ms,
and the peak 21.455 → 77.980 ms. At least 34.896 ms of the candidate
peak preceded pane capture. Capture used 29.871 ms of owner thread CPU
in 29.980 ms of elapsed time. The warm recheck recorded zero owner GC
captures and acceptances on both builds.

[Tab phase boundaries](../../flashVM/src/styxrpc/player_view_damage_raster.inc#L242) · [Numeric series](../../flashVM/doc/REGISTER_JIT_ROADMAP.md#v03000-general-scalar-loops-in-returning-x64-methods)

### Native loop re-entry in the AS3 tab replay

The Release replay isolated the v0.3003 JIT change against v0.3000 on
the same desktop player base. The players shared the IDE and DisVM
assets, the short and long AS3 tabs, and SDL dummy on Linux x86‑64.
Each mode used six alternating pairs of launches on its own CPU pair.
Each launch repeated 128 warm switches, for 768 per build and mode and
4,608 overall.

| Mode | Median before → after, ms | p95 before → after, ms | Peak before → after, ms | Median ratio |
| --- | ---: | ---: | ---: | ---: |
| Interpreter | 8.793 → 8.786 | 15.585 → 14.251 | 23.841 → 46.841 | 1.001× |
| Legacy stack JIT | 8.926 → 9.110 | 15.257 → 14.346 | 31.250 → 37.219 | 0.980× |
| Register x64 | 9.135 → 9.370 | 16.365 → 14.569 | 31.417 → 38.115 | 0.975× |

The candidate interpreter and stack JIT medians divided by the x64
median were 0.94× and 0.97×. In the 38.115 ms candidate x64 peak,
at least 32.662 ms elapsed from posting the event to pane capture.
Capture took 1.852 ms and raster work took 1.120 ms.

The same candidate x64 launch recorded four warm owner GC captures
totaling 19.792 ms and three acceptances totaling 31.646 ms. The longest
acceptance was 16.618 ms. GC timings cover the warm interval of that
launch. The other launches recorded zero warm owner captures and
acceptances.

In the x64 recheck of 1,024 switches on another CPU pair, the median
was 9.511 → 11.231 ms, p95 14.871 → 27.499 ms, and the peak
25.933 → 62.966 ms. The candidate had lower p95 in two of four pairs.
At least 33.832 ms of its longest switch preceded pane capture. Capture
took 7.162 ms and the full SDL presentation measurement was 13.342 ms.
Both builds recorded zero warm owner GC captures and acceptances.

[Tab phase boundaries](../../flashVM/src/styxrpc/player_view_damage_raster.inc#L242) · [Numeric series](../../flashVM/doc/REGISTER_JIT_ROADMAP.md#v03003-native-re-entry-after-x64-loop-checkpoints)

### Numeric field updates in the AS3 tab replay

On Linux x86‑64 the two Release players isolated the v0.3008 register
JIT changes against the v0.3003 JIT on the same desktop base. The
short and long AS3 tabs, IDE and DisVM assets, and SDL dummy driver
were fixed. The modes ran on separate CPU pairs. Eight alternating
launch pairs per mode and 128 warm switches per launch gave 1024
switches per build and mode, 6144 overall.

| Mode | Median before → after, ms | p95 before → after, ms | Peak before → after, ms | Median ratio |
| --- | ---: | ---: | ---: | ---: |
| Interpreter | 8.9335 → 8.8390 | 16.079 → 17.377 | 28.869 → 54.384 | 1.011× |
| Stack JIT | 9.1570 → 9.7595 | 16.153 → 19.003 | 25.870 → 43.066 | 0.938× |
| Register x64 | 9.2135 → 9.7645 | 16.737 → 18.420 | 28.027 → 53.112 | 0.944× |

The candidate interpreter and stack JIT medians divided by the x64
median were 0.905× and 0.999×. The x64 p95 improved in one of eight
pairs. The median lower bound from event posting to pane capture rose
from 4.389 to 4.791 ms. Capture medians were 1.542 → 1.594 ms and
raster medians were 1.015 → 1.027 ms.

At the 53.112 ms x64 peak at least 33.889 ms elapsed before capture.
Capture took 4.620 ms and rasterization took 10.166 ms of elapsed time
including 2.356 ms of worker CPU. This replay cannot separate tasks
within the pre-capture interval. See the [earlier input breakdown](#input-before-pane-capture-in-the-as3-tab-replay).
The warm intervals recorded no owner GC captures or acceptances in
either x64 build or in the other two candidate modes.

A separate x64 replay on another CPU pair covered 1024 switches in
four alternating launch pairs. The median changed from 7.1355 to
7.0085 ms, p95 from 12.461 to 10.709 ms and the peak from 22.313
to 22.621 ms. The pooled median ratio was 1.018× and the median of
the paired ratios was 0.976×. Only two pairs improved p95. Neither
build recorded warm owner GC captures or acceptances. The two series
show no consistent tab speedup.

[Phase measurements](../../flashVM/src/styxrpc/player_view_damage_raster.inc#L242) · [Numeric series](../../flashVM/doc/REGISTER_JIT_ROADMAP.md#v03008-numeric-field-updates-in-x64-methods)

### Indexed methods in the AS3 tab replay

Two Linux x86‑64 Release players isolated the JIT changes against
v0.3008. The replay used the same short and long tabs, IDE and DisVM
assets and SDL dummy driver. Eight alternating pairs per mode with
128 warm switches per run gave 6144 validated switches. Each mode
used a separate CPU pair on a shared host. Part of the series overlapped
with the numeric series and other checks.

| Mode | Median before → after, ms | p95 before → after, ms | Peak before → after, ms | Ratio of medians | Median paired ratio |
| --- | ---: | ---: | ---: | ---: | ---: |
| Interpreter | 8.1795 → 7.3590 | 19.355 → 13.636 | 37.486 → 37.176 | 1.111× | 1.096× |
| Stack JIT | 8.7510 → 9.5940 | 14.088 → 17.583 | 28.167 → 61.276 | 0.912× | 0.934× |
| Register x64 | 8.3640 → 9.0840 | 13.350 → 22.901 | 28.643 → 39.475 | 0.921× | 0.948× |

On the new build the ratios of the interpreter and stack JIT medians
to x64 were 0.810× and 1.056×. The x64 p95 fell in four of eight pairs.
The median lower bound on time before panel capture rose from 4.052 to
4.398 ms. Median capture was 1.432 → 1.493 ms and median raster time
was 0.964 → 0.995 ms.

The x64 peak of 39.475 ms in pair seven on the short tab included
at least 30.076 ms before capture. Capture took 2.229 ms and raster
took 1.718 ms with 1.715 ms of worker CPU time. The SDL interval was
5.258 ms. Operations inside the first interval were not timed individually.
See [the input breakdown](#input-before-pane-capture-in-the-as3-tab-replay).
The only warm owner GC events were in pair six of the new x64 build.
One capture took 5.559 ms and one acceptance took 8.566 ms.
These were in a different run from the x64 peak.

Four more x64 pairs on a different CPU pair gave 1024 additional switches.
No other tab mode ran at the same time. Part of the repeat overlapped
with a build and VM checks. Median time was 7.2455 → 7.6890 ms,
p95 19.397 → 19.668 ms and peak 40.390 → 42.267 ms. The ratio of medians
was 0.942× and the median paired ratio was 0.981×.
The p95 fell in 1 of 4 pairs. Active owner GC events during the warm
interval were 0 → 0 captures and 0 → 0 acceptances.
The two series show no consistent tab speedup.

[Phase boundaries](../../flashVM/src/styxrpc/player_view_damage_raster.inc#L242) · [Numeric series](../../flashVM/doc/REGISTER_JIT_ROADMAP.md#v03013-indexed-returns-and-integer-copies-on-x64)

### Direct pane calls in the AS3 tab replay

After [selecting a tab](DesktopView.as3#L446) the editor
[reuses the pane](WorkspaceLayout.as3#L772) and passes a request object
with a `tabEditor` field to the [paint operation](WorkspaceLayout.as3#L815).
The ordinary [AVM2 path](../../flashVM/src/avm2/execute.cpp#L445) reads
the receiver and arguments from the operand stack. The [native dispatcher](../../flashVM/src/capi/value_c.cpp#L1471)
copies the tagged arguments and roots the snapshot during the call.
The [x64 entry](../../flashVM/src/avm2/register_jit/register_direct_runtime.inc#L177)
borrows the current frame's locals. Both reach the same
[pane operation](../../flashVM/src/styxrpc/player_view_avm2_panes.inc#L73).
The owner handles the request. A worker rasterizes the detached input.

Two Linux x86‑64 Release players isolated the pane and local transfer
changes against the build with v0.3013 JIT code. The IDE and DisVM assets,
short and long tabs, SDL dummy driver and content checks stayed fixed.
Each mode alternated builds across eight pairs of 128 warm switches per
run for 6144 switches in total. Modes ran on separate CPU pairs on a
shared host with some concurrent numeric checks. Extra counters were off.

| Mode | Median before → after, ms | p95 before → after, ms | Peak before → after, ms | Median ratio | Median paired ratio |
| --- | ---: | ---: | ---: | ---: | ---: |
| Interpreter | 8.9410 → 9.2240 | 15.642 → 16.254 | 27.355 → 38.848 | 0.969× | 1.044× |
| Stack JIT | 9.3500 → 9.8215 | 15.760 → 16.157 | 46.253 → 27.643 | 0.952× | 0.955× |
| Register x64 | 9.4390 → 9.3745 | 15.943 → 16.309 | 28.655 → 28.173 | 1.007× | 0.973× |

The new interpreter and stack JIT median times divided by the new
x64 median were 0.984× and 1.048×. Register x64 improved p95 in four
of eight pairs. The replay shows no consistent overall speedup.
At the new x64 peak of 28.173 ms on the long tab, at least 22.766 ms
elapsed before capture. Capture took 1.663 ms, rasterization 1.302 ms
and SDL 1.228 ms. No active owner GC phases appeared in the candidate
warm windows. Baseline x64 pair six recorded 1.803 ms in GC capture
and 8.151 ms in acceptance. These runs cannot establish pause-free GC.

#### Where the time goes

Separate diagnostic runs enabled instrumentation. Across one replay
with 128 warm switches, including startup and related actions, 1197
of 1328 pane calls took the direct path. These included all 74 revision
updates. Scheduled VM polls kept 131 calls on the ordinary path.
The VM handled 2,374,034 transfer pairs in 841,642 runs.

Three more runs with 384 switches gave an end-to-end median of 8.729 ms.
[Input delivery](../../flashVM/src/styxrpc/player_view_window.inc#L77)
took 3.787 ms. The [click handler](DesktopView.as3#L193) took 2.256 ms,
including activation (1.954 ms), local tab selection (1.484 ms), retained
source selection (0.866 ms) and [pane selection](WorkspaceGroup.as3#L72)
(0.744 ms), each nested in its predecessor. Pane selection spent 0.253 ms
outside nested AS3 methods, including calls to the native scene tree.
Do not add nested medians or attribute them to the individual peak above.

Another 384 switches measured each request type separately. Inside
`repaintCameraPane` the median for `tabEditor` was 0.0063 ms over 384 calls,
`tabPointer` took 0.0037 ms over 384 calls and `tabPending` took 0.0027 ms
over 334 calls. The `shelfCards` median was 0.6596 ms over 316 calls.
These times cover the function body, excluding dispatch and subsequent
rasterization. The small share of dispatch in each switch limits its
impact on presentation time.

[Direct entry and numeric series](../../flashVM/doc/REGISTER_JIT_ROADMAP.md#v03020-direct-pane-calls-and-local-transfers-on-x64)

### Numeric Graphics calls in the AS3 tab replay

Linux x86‑64 Release with the SDL dummy driver. Only the player changed
relative to the v0.3020 drawing and JIT baseline. Both builds used the
same AS3 editor, DisVM, files and content checks. Each replay verified
64 warm switches to the short source and 64 to the long one, bitmap reuse
and clean gutter reuse. Builds alternated order on successive pairs.
Extra call counters were off.

The main series ran all three modes on separate CPU pairs, eight pairs
of runs per mode. The repeat ran one mode at a time on the same two CPUs
for four pairs of runs per mode. That gives 6,144 + 3,072 switches.
Other cores on the same host ran tests concurrently. The paired ratio
is the median of the before/after median time ratios within each pair.

| Series and mode | Median before → after, ms | p95 before → after, ms | Peak before → after, ms | Paired ratio |
| --- | ---: | ---: | ---: | ---: |
| Main, interpreter | 8.0905 → 8.8475 | 14.192 → 15.930 | 32.377 → 26.686 | 0.881× |
| Main, stack JIT | 8.5225 → 8.9960 | 13.978 → 17.320 | 24.746 → 35.985 | 1.005× |
| Main, register x64 | 8.1085 → 8.4750 | 13.143 → 13.390 | 61.767 → 23.523 | 1.009× |
| Repeat, interpreter | 7.8745 → 9.3035 | 15.668 → 22.063 | 27.726 → 49.877 | 1.049× |
| Repeat, stack JIT | 8.2780 → 9.4890 | 21.649 → 15.158 | 32.658 → 24.614 | 1.088× |
| Repeat, register x64 | 7.1525 → 8.4435 | 11.081 → 14.653 | 23.994 → 22.046 | 0.884× |


Using the new medians, x64 over interpreter and stack JIT was
1.04× / 1.06× in the main series and 1.10× / 1.12× on repeat.
Compared with the old x64 player, p95 improved in four of eight main
pairs. The repeat recorded slower medians in all four pairs. The pixel probe
runs inside SDL presentation. Subtracting capture, queue, worker and ready
intervals leaves the time before capture and part of presentation. Its
median rose from 4.307 to 4.965 ms. Subtracting the full presentation
duration gives a lower bound for time before capture, up from 3.32 to
3.75 ms. The gap between completed raster and SDL presentation rose from
0.30 to 0.57 ms. Raster worker CPU time
rose from 0.85 to 0.94 ms. These phase medians are not additive.

In the main x64 series, 45.893 ms of the 61.767 ms baseline peak elapsed
between raster completion and presentation. The new peak of 23.523 ms
occurred on long tab 44 in pair eight. The interval between completed
capture and raster worker start consumed 10.941 ms of it. Neither x64
series recorded active owner GC capture or acceptance phases in its warm
windows. In main pair six the new interpreter spent up to 9.605 ms in
one GC acceptance phase.

A separate instrumented run counted 6,297 direct x64 entries out of
7,100 Graphics calls through the second presentation marker. The remaining
803 used the numeric adapter. Neither count changed during the warm switches,
while pane calls continued. A second run showed no Graphics entry attempts
or new operation selection in the warm interval. The editor reused the
retained bitmap, so the speedup in contour construction did not carry over
to presentation. These counters do not isolate the cause of the slower repeat.
[Implementation and numeric series](../../flashVM/doc/REGISTER_JIT_ROADMAP.md#v03026-numeric-graphics-calls-on-x64)

### v0.3030 · Graphics arguments and source tabs

The frozen editor and v0.3026 VM replay isolates the direct call plan and execution change. Each pair includes 128 warm switches per version and mode. Linux x64 Release medians are in milliseconds before and after the change.

| Pairs | Interpreter | Stack JIT | Register JIT | New register p95 / maximum |
|---|---|---|---|---|
| 8 | 7.840 → 9.357 | 9.080 → 8.555 | 8.532 → 8.551 | 21.053 / 58.438 |
| 3 | 7.111 → 6.939 | 7.375 → 7.966 | 7.820 → 7.442 | 11.484 / 23.681 |

The first run partly overlapped a build. The repeat used a separate CPU set. Across 8448 switches, warm tabs reused cached pixels and showed no consistent gain from [Graphics argument handling](../../flashVM/doc/REGISTER_JIT_ROADMAP.md).

## v0.3039 · x64 Graphics change in isolation

Frozen v0.3030 desktop, cached AS3 tabs, alternating builds, 128 switches per run in interpreter / legacy / register order. Cells give old → new medians in ms.

| Pairs | Interpreter | Legacy | Register |
|--:|--:|--:|--:|
| 11 | 9.106 → 8.717 | 8.902 → 9.329 | 8.448 → 9.219 |
| 3 | 9.708 → 7.915 | 23.113 → 9.352 | 22.271 → 9.152 |
| 2 | 8.210 → 7.347 | 8.384 → 7.441 | 8.378 → 7.193 |

Other jobs overlapped the first two series. With separate CPU sets in the last series the new register path had p95 12.498 ms and maximum 25.522 ms. All modes changed together. These 12,288 switches do not establish a repeatable gain from the [JIT change](../../flashVM/doc/REGISTER_JIT_ROADMAP.md).

## v0.3050 · Extended tab replay after the x64 Graphics changes

From the repository root, run the [replay](../tests/check_as3_source_tabs.py) with the installed IDE and compiled [SDL input module](../tests/paired-sdl-as3-source-tabs.c). Substitute your installation directory, build directory and module path.

```sh
python3 ide/tests/check_as3_source_tabs.py out --build build --native-events build/source-tabs.so --measure-tabs --warm-tab-pairs 512 --timeout 120
```

The `--warm-tab-pairs` option sets the number of round trips between the short and long files. It defaults to 16. The first two selections warm the cache. Supply a positive value with `--measure-tabs`. The timeout is in seconds per session. Failed frame, save or shutdown checks produce a nonzero exit status.

Linux x64 Release, SDL dummy with software rendering, DisVM JIT. Both players used the same v0.3044 desktop and 1-line and 151-line files. Only the AVM2 changes in this series differed. Two sessions per build and mode reversed the build order on the second pass. All 12,288 warm switches reused a cached bitmap. Some sessions overlapped VM builds and tests. Times cover click to presentation confirmation in ms. The first numeric column is the baseline. The rest describe the changed player.

| FlashVM | Baseline median | Median | p95 | p99 | Maximum |
|---|---:|---:|---:|---:|---:|
| Interpreter | 12.920 | 10.602 | 26.272 | 68.678 | 352.054 |
| Stack JIT | 12.315 | 14.523 | 52.455 | 198.079 | 673.003 |
| Register JIT | 11.934 | 11.337 | 33.768 | 74.188 | 536.483 |

Ratios of medians were 0.935× for interpreter versus register and 1.281× for stack versus register. Previous to current register medians in the two passes gave 0.788× / 1.300×. Results vary with host load. These measurements show no consistent tab speedup.

The slowest changed register selection took 536.483 ms. [Capture](../../flashVM/src/styxrpc/player_view_damage_raster.inc) took 2.934 ms, submission 0.274 ms, the worker 1.645 ms and the interval from worker completion to presentation start 463.806 ms. The remaining 67.824 ms include input handling and presentation up to the pixel check. The full SDL interval of 60.421 ms overlaps that time. Between adjacent markers the [GC counters](../../flashVM/src/styxrpc/player_loop.c) increased by 0.000 ms for capture and 0.000 ms for acceptance. These counters measure work between dispatch samples and cannot be added to presentation time. Of 2048 intervals in the changed register runs, 21 recorded a positive delta, with a maximum combined delta of 276.572 ms.

A separate diagnostic session with 512 warm switches counted entries immediately before the [numeric_graphics call](../../flashVM/src/avm2/register_jit/register_direct_runtime.inc). The entire replay recorded 15,009 entries, including 2288 with forwarded assignments. None occurred between the second and last tab selections. This JIT path has no direct effect on presenting those cached images. With `FVM_GC_OWNER_TIMING=1`, validation in three GC acceptance passes took 12.135, 9.371 and 16.219 ms on the owner thread.

## v0.3057 · Tab replay after linking loops to Graphics

[SDL replay](../tests/check_as3_source_tabs.py) on Linux x64 Release with SDL dummy software rendering and DisVM JIT. Both builds used the same v0.3044 desktop and 1-line and 151-line files. We compared the player with the v0.3050 register JIT to the player with this change. Two sessions per build and mode reversed the build order. Each session included two warm-up clicks and 1024 measurements. All 12,288 switches reused a cached bitmap and kept the project rows visible. Builds and tests ran concurrently for part of the replay.

Times in ms from sending the click to checking pixels. The first median is for the original player and the remaining columns are for the changed player.

| Mode | Previous median | Median | p95 | p99 | Maximum |
|---|---:|---:|---:|---:|---:|
| Interpreter | 13.616 | 11.038 | 34.168 | 82.057 | 638.884 |
| Stack JIT | 13.123 | 15.623 | 37.907 | 82.716 | 627.403 |
| Register JIT | 15.213 | 15.257 | 43.661 | 122.569 | 822.480 |

The interpreter to register median ratio was 0.724× and stack to register was 1.024×. The two previous to current register ratios were 0.950× and 1.018×. There was no consistent tab speedup.

At the changed register peak, the [pixel check](../tests/paired-sdl-as3-project-switch.inc) recorded 822.480 ms. The interval from [capture](../../flashVM/src/styxrpc/player_view_damage_raster.inc) to [frame completion](../../flashVM/src/styxrpc/player_view.c) was 221.239 ms. The pixel check runs inside SDL presentation, bounding the time before capture at 601.241–628.989 ms. Capture took 137.048 ms, submission 1.315 ms, worker execution 54.278 ms and the wait for presentation 0.850 ms. The full SDL interval of 27.748 ms extends beyond the pixel check. GC capture and acceptance counters were unchanged in this interval. They increased in 21 of 2048 intervals, with a maximum combined delta of 72.383 ms. The trace cannot separate input processing from scheduling delays before capture.

## v0.3062 · From mouse input to frame capture

[SDL replay](../tests/check_as3_source_tabs.py) with `--measure-tabs --warm-tab-pairs 512`. Linux x64 Release, SDL dummy software output, DisVM fixed to JIT. Both builds used the same v0.3044 player host without media, with the v0.3057 JIT and AS3 view as the baseline and this series applied to the second build. Two sessions per engine and build in alternating build order. Each session included two warmup clicks and 1,024 measured switches between 1 and 151 lines. All 12,288 switches hit the bitmap cache. Checks covered the gutter, visible project rows, search, saved and discarded edits. Some runs overlapped with builds and other tests.

Times are ms from click injection to the pixel check. The first median is for the original build. Remaining columns describe the changed build.

| Mode | Previous median | Median | p95 | p99 | Maximum |
|---|---:|---:|---:|---:|---:|
| Interpreter | 12.245 | 10.3115 | 25.336 | 57.118 | 626.675 |
| Stack JIT | 13.238 | 11.2830 | 33.590 | 85.255 | 547.134 |
| Register JIT | 11.639 | 12.2945 | 38.214 | 80.402 | 809.777 |

Register speedup by median was 0.839× over the interpreter and 0.918× over the stack JIT. Previous/current register ratios of 0.750× and 1.179× in the two pairs show a reversal across sessions.

### Before capture

With `FVM_PAIRED_FRAME_TIMING`, [window owner stamps](../../flashVM/src/styxrpc/player_view_owner_time.inc) separate input from subsequent dispatch and publication. On click 294 of the second register run, 635.707 ms elapsed from input start to capture. Input including synchronous handlers took 632.195 ms with 631.794 ms on the thread clock. Dispatch took 3.129 ms and publication 0.156 ms. Capture took 18.050 ms, submission 0.299 ms, rasterization 60.026 ms and result delivery 0.824 ms. Injection during the previous SDL presentation and the pixel test during the next one enclose additional work outside these phases. GC capture and acceptance counters did not advance on this click. The older 822.480 ms sample lacks internal stamps.

A separate method trace over 1,024 clicks peaked at 358.729 ms. Inside 334.633 ms of input, picking on press took 3.304 ms, press handling 112.452 ms, picking on release 74.581 ms, release and click handling 142.346 ms. AS3 methods accounted for 225.313 ms within those intervals excluding double counting of nested calls. On another click the first pick alone took 185.806 ms. The slow click had the usual 87 calls, 8,796 steps and 293 fused predicates for that direction.

The [layout](WorkspaceLayout.as3) rules out ordinary targets before scanning palettes, visits only populated groups and skips raising the active group again when replacing its pane. The [group](WorkspaceGroup.as3) looks up a tab by slot. The [geometry cache](../../flashVM/src/standard/movieclip_path_decode.inc) reuses private native contours in local coordinates until mutation, rollback or destruction. This costs storage for the decoded path. Comparing traces of 92 and 1,024 clicks, median ordinary ABC handler calls fell from 8,848.5 to 5,724 and method calls from 90 to 87.

### Single-process control

A diagnostic build switched mode before each short/long pair, rotating through six orders. After excluding 42 clicks we retained 510 pairs per mode. Full medians in interpreter, stack and register order were 13.101 / 12.909 / 13.139 ms and input medians were 5.571 / 5.655 / 5.681 ms. Speedups of 0.997× and 0.982× show no consistent whole-switch improvement.

An additional entry count over 612 clicks per mode showed 87 method cache hits per click for both JITs, with no recompilation or method-level fallback. The stack JIT had 87 native entries and the register JIT typically 108 or 124 including internal regions. Thousands of handlers still run inside generated code. Picking, event processing and presentation consume substantial time across modes. On the same host an independent sequence of 700,000 integer multiply-adds before input ranged from a median near 1.06 ms to 29.584 ms. Median subsequent input was 4.429 ms for control times under 1 ms and 17.176 ms for 5 ms or more. This indicates strong variation in host throughput. The cause of each individual outlier remains open. Mode rotation and the control loop were experimental only.

## v0.3066 · Picking and returning to an open file

The [SDL replay](../tests/check_as3_source_tabs.py) with `--measure-tabs --warm-tab-pairs 512` alternates /Entry.as3 (151 lines) and /tools/scale.as3 (one line). The test keeps Linux x64 Release, SDL dummy software output, DisVM in JIT mode, the media-free v0.3044 host and the v0.3062 VM and view baseline with the changes under test. Two runs per mode each exclude two initial clicks. All 6,144 measured switches used a cached editor bitmap. The replay checks pixels, the line gutter, search, closing and saving.

Times in ms run from click injection to the pixel check. The last two columns measure input delivery. Different builds ran in partially overlapping sessions on a shared host.

| Mode | Median | p95 | p99 | Max | Median input | Max input |
|---|---:|---:|---:|---:|---:|---:|
| Interpreter | 11.955 | 35.370 | 72.509 | 937.769 | 5.007 | 883.891 |
| Stack JIT | 11.642 | 37.522 | 101.799 | 680.220 | 4.764 | 520.304 |
| Register JIT | 11.004 | 38.611 | 114.338 | 724.458 | 4.618 | 309.840 |

The median register speedup is 1.086× over the interpreter and 1.058× over the stack JIT. Register p99 is worse. Its slowest frame spent 11.158 ms in input, 484.121 ms in capture and 112.906 ms in worker rendering. Separate runs with the bounds tree before changing pane switching measured 10.646 / 10.663 / 12.949 ms for the same 2,048 clicks per mode. Rankings vary with load.

A control run rotated the modes in pairs of clicks through all six orders within one process. Discarding 42 warm switches left 1,800 per mode, balanced by direction. Medians were 13.094 / 13.125 / 13.334 ms, with p99 at 72.603 / 56.886 / 73.509 ms. Median input was 5.619 / 5.784 / 5.942 ms. The register JIT was 1.8% slower than the interpreter and 1.6% slower than the stack JIT here. The tab results show no consistent lead.

### Where hundreds of milliseconds went

In the initial run with the new register JIT, selection 911 took 759.859 ms. Input used 665.582 ms (665.459 ms of thread CPU), dispatch 12.322 ms and publication 0.120 ms. Capture began after 678.091 ms. Measured GC phases took 0 ms on that frame. No finer breakdown exists for that earlier click.

A separate 3,072-click profile before the UI change visited 38 or 42 scene nodes per event. Median down and up picks took 0.654 and 0.533 ms. Release and click delivery consumed 334–365 ms on the three longest input events. In another trace selection 3042 took 482.864 ms. Of 370.233 ms in input, removeChild in selectPane (PC 440) took 103.78 ms and addChildAt in addPane (PC 39) another 91.11 ms. The loaded method operands confirmed both call names.

[WorkspaceGroup](WorkspaceGroup.as3) now keeps previously visited source editors mounted within the group and toggles visibility. Each first insertion happens once. Leaving the source group detaches hidden panes. Menus and the current editor determine the shared bounds. In a separate 2,048-click diagnostic after the changes, median picks took 0.470 and 0.334 ms. The longest input (747.343 ms) still spent 202.064 and 254.884 ms on the picks. Another 538.729 ms input spent 14.702 and 1.834 ms picking and 506.918 ms after the release pick. The delays occur in several places. Their underlying cause remains open.

A further profile split 3,072 picks into phases. The median was 35 objects and 0.534 ms per pick, including 0.049 ms of control arithmetic. Median sibling preparation took 0.070 ms, indexing 0.026 ms and exact own geometry and hit area tests 0.196 ms. The longest pick took 129.007 ms on the same 35 objects, including 97.832 ms for exact tests and 0.210 ms for the index. Another 99.621 ms pick spent 48.467 ms collecting siblings. The table excludes these instrumented runs.

### What the tree prunes

The [index](../../flashVM/src/avm2/pointer_tree.hpp) partitions sibling boxes by median start coordinate, alternating X and Y. Each node stores one rectangle with its Z rank and the bounding box of the subtree. [Candidate selection](../../flashVM/src/avm2/pointer_layer.inc) includes objects without reliable bounds. [Exact tests](../../flashVM/src/avm2/pointer_pick.inc) start at the highest Z and respect masks, visibility and geometry. Changes to boxes or order update the tree. Common ancestors are read once per group. Only numbers enter the index. Projections, complex transforms and drop target selection retain the ordinary test.

The [test](../../flashVM/tests/avm2_pointer_tree.inc) checks all 10,000 grid cells in shuffled Z order. Its 279,723 node visits average 27.97 per query with a maximum of 63. Edge inclusion, overlap, motion and clearing bounds are checked separately. This measures a ready tree. The player still walks the sibling list for the snapshot and bounds validation. Skipping those passes requires invalidation on geometry, parent and ordering changes.

[x64 changes and microbenchmarks](../../flashVM/doc/REGISTER_JIT_ROADMAP.md).

## v0.3070 · Bounds, depth and pointer targeting

Each container's [child list](../../flashVM/src/avm2/pointer_layer.inc) owns a [tree](../../flashVM/src/avm2/pointer_tree.hpp). Each Z position holds one object. The same depth in a nested container is independent. [Replacement at an occupied depth](../../flashVM/src/standard/movieclip_display_names.inc) detaches the old instance and invalidates the owning layer even when the child count stays constant.

A coordinate or bounds [notification](../../flashVM/src/avm2/pointer_changes.inc) queues a slot once. At the next query only changed rectangles and their ancestors need repair. There is no linear sibling comparison. Changes to membership, order, mask presence, index eligibility or common transforms rebuild the affected layer. A clean layer still checks the common ancestor chain. [Picking](../../flashVM/src/avm2/pointer_pick.inc) merges tree hits with uncertain bounds from highest Z downwards. Exact tests can still visit every unbounded object.

The [regression](../../flashVM/tests/avm2_pointer_tree.inc) covers 10,000 rectangles before and after relocation, 256 repeated picks with no changes, coalesced writes, a move back to the original position, reordering, ancestor scale and replacement at nested depth zero followed by collection.

### Switching files

The [SDL replay](../tests/check_as3_source_tabs.py) with `--measure-tabs --warm-tab-pairs 512` alternated /Entry.as3 (151 lines) and /tools/scale.as3 (one line). Linux x64, Release, software SDL, NO_MEDIA. Both builds used the same DisVM, AS3 v0.3066 workspace and player environment. Timing starts at click submission and ends at image verification. Two runs per mode and build gave 2,048 clicks per row. All 12,288 switches matched the expected bitmap. Times in ms.

| Build | Mode | Median | p95 | p99 | Max | Median input |
|---|---|---:|---:|---:|---:|---:|
| v0.3066 | Interpreter | 16.3485 | 71.4280 | 189.2440 | 966.1330 | 6.6735 |
| v0.3066 | Stack | 14.4750 | 44.2730 | 123.8260 | 487.3770 | 6.2185 |
| v0.3066 | Register | 15.1395 | 54.8810 | 137.8030 | 647.9450 | 6.4495 |
| v0.3070 | Interpreter | 13.1405 | 43.8730 | 138.0410 | 557.3100 | 5.5690 |
| v0.3070 | Stack | 13.0325 | 41.6800 | 88.1220 | 511.7980 | 5.5180 |
| v0.3070 | Register | 9.4605 | 39.9150 | 100.4530 | 578.0610 | 3.9970 |

In separate processes the register JIT gave 1.389× over the interpreter and 1.378× over the stack JIT. Host load varied substantially. A single-process control alternated mode pairs in all six orders after 42 warm-up switches. Each mode opened each file 1,800 times. For these 10,800 switches medians were 14.961 / 14.517 / 14.585 ms in table order, giving 1.026× and 0.995× respectively. The p95 times were 65.259 / 64.066 / 61.561 ms. Register mode peaked at 1,963.460 ms. A repeat without concurrent tests gave 12.043 / 12.003 / 12.320 ms over 5,400 switches (0.978× and 0.974×). Separate process differences cannot be attributed entirely to JIT changes.

Execution counters confirm all three modes in both controls. In the repeat the interpreter recorded 86 entries on every click. The stack JIT recorded 86 native entries. Register mode typically had 128 or 144 including native regions. Its longest click in the repeat took 582.421 ms, including 430.815 ms of input and 79.471 ms of capture. Input includes event delivery and scripts. Its duration does not isolate picking.

### What the 97.832 ms covered

In the v0.3066 trace click 605 took 447.693 ms, including 261.716 ms of input. One of the two picks took 129.007 ms with the usual 35 objects. The index accounted for 0.210 ms. Own geometry and hit area checks together took 97.832 ms, with a longest individual interval of 46.726 ms. Thread counters recorded no context switches or page faults. The original trace lacked separate matrix, text and outline timings for that event.

A follow-up profile instrumented 6,144 switches per build in register mode, giving 12,288 picks per build. Every pick had 14 own area checks. Seven shape nodes required 28 style and hull checks in the original build. Neither series needed path construction, fill or stroke testing. Of the original build's longest 36.408 ms own area phase, matrix fields took 19.406 ms, styles 6.178 ms and hull checks 4.609 ms.

[Direct numeric reads](../../flashVM/src/standard/movieclip_numeric.hpp) and [early hull rejection](../../flashVM/src/standard/movieclip_path_admission.inc) skip paint table copies on a proven miss. Complex transforms, getters and possible hits retain the full path. The new build used one partition and 184,319 reuses in 184,320 layer visits. Median pick time fell from 0.568 to 0.384 ms. Median own area time fell from 0.244 to 0.132 ms and its p95 from 1.279 to 1.009 ms. The latter phase peaked higher at 49.772 ms, including 29.510 ms of early rejection, 11.258 ms of text checks and 8.943 ms of projection checks.

A separate thread CPU profile of 12,288 picks found 46 own area phases above 10 ms. Of those, 30 included involuntary context switches. The longest phase accounted for 75.045 ms of thread CPU during 75.079 ms elapsed. Scheduling delay explains only some outliers. The table excludes all additional profiling runs.

[x64 changes and microbenchmarks](../../flashVM/doc/REGISTER_JIT_ROADMAP.md).

## v0.3072 · Tabs after inlining numeric x64 methods

The [replay](../tests/check_as3_source_tabs.py) alternated /Entry.as3 (151 lines) and /tools/scale.as3 (one line). Linux x64 Release, software SDL, NO_MEDIA, the same DisVM and AS3 workspace v0.3066. Elapsed time includes input and painting from the injected click to image verification. Two runs per mode with `--measure-tabs --warm-tab-pairs 512` partly overlapped builds and other tests.

A diagnostic player switched modes with fvm_execution_set_mode for each pair within one process. After 42 warmup clicks each mode saw equal numbers of long and short files. The second control ran without concurrent project tests or builds. All 22,344 retained clicks matched the expected image. Times in ms. Speedup uses the interpreter median from the same series.

| Series | Mode | Clicks | Median | p95 | p99 | Maximum | Input median | Speedup |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| Separate | Interpreter | 2048 | 15.2065 | 44.959 | 96.721 | 913.081 | 6.1935 | 1.000× |
| Separate | Stack | 2048 | 14.0840 | 54.969 | 176.875 | 1206.791 | 5.8290 | 1.080× |
| Separate | Register | 2048 | 14.5510 | 42.533 | 151.267 | 962.536 | 6.3375 | 1.045× |
| Rotating | Interpreter | 3600 | 12.7475 | 36.776 | 73.792 | 465.386 | 5.0690 | 1.000× |
| Rotating | Stack | 3600 | 13.1025 | 37.552 | 82.677 | 942.250 | 5.1180 | 0.973× |
| Rotating | Register | 3600 | 13.1590 | 36.752 | 67.861 | 612.316 | 5.3010 | 0.969× |
| Repeat | Interpreter | 1800 | 12.9160 | 37.150 | 69.724 | 591.083 | 5.1645 | 1.000× |
| Repeat | Stack | 1800 | 12.7955 | 35.563 | 60.310 | 480.075 | 5.3930 | 1.009× |
| Repeat | Register | 1800 | 12.8780 | 36.272 | 70.557 | 369.785 | 5.4310 | 1.003× |

In the repeat the register JIT reached 1.003× vs interpreter and 0.994× vs stack. Both controls logged 86 cache hits per click for either JIT, with zero new compiled bodies and zero VM fallbacks. The slowest register click in the repeat took 369.785 ms. Input accounted for 312.647 ms, including 305.952 ms of thread CPU, and capture took 12.955 ms. Input includes event delivery and scripts. These measurements do not separate the costs of individual functions within input. Faster [individual calls](../../flashVM/doc/REGISTER_JIT_ROADMAP.md) did not yield a consistent speedup for a complete tab change.

## v0.3078 · Numeric x64 calls and mouse dispatch

The [replay](../tests/check_as3_source_tabs.py) alternated /Entry.as3 (151 lines) and /tools/scale.as3 (one line). Linux x64 Release, software SDL, NO_MEDIA. DisVM, the v0.3066 AS3 workspace and the player environment were held fixed to measure the JIT changes. A diagnostic player rotated modes by pairs within each process. The first 42 clicks of each run warmed up caches. Each mode received equal numbers of short and long tabs. All 12,096 retained clicks matched the expected image. Times in ms from injected click to image check.

| Build | Mode | Clicks | Median | p95 | p99 | Maximum | Interpreter / mode |
|---|---|---:|---:|---:|---:|---:|---:|
| v0.3072 | Interpreter | 2016 | 19.832 | 61.148 | 125.797 | 622.105 | 1.000× |
| v0.3072 | Stack | 2016 | 20.327 | 58.817 | 138.529 | 589.888 | 0.976× |
| v0.3072 | Register | 2016 | 20.235 | 60.817 | 129.806 | 478.326 | 0.980× |
| v0.3078 | Interpreter | 2016 | 14.077 | 42.364 | 78.245 | 559.250 | 1.000× |
| v0.3078 | Stack | 2016 | 14.677 | 46.089 | 92.494 | 930.944 | 0.959× |
| v0.3078 | Register | 2016 | 14.490 | 42.999 | 110.109 | 726.423 | 0.971× |

The stack-to-register median ratio in the final series was 1.013×. The two builds were measured in separate processes, so the comparison also reflects host load. [Numeric call benchmarks](../../flashVM/doc/REGISTER_JIT_ROADMAP.md) isolate the changed paths. Both JITs recorded 86 cache hits per click, zero compilations and zero fallbacks during input.

The longest input interval on the previous build took 429.653 ms. Event delivery took 429.392 ms including 428.762 ms of thread CPU. The final build's longest input interval was 584.398 ms, with 584.224 ms in event delivery including 579.774 ms of thread CPU there. Delivery combines picking, event propagation and listener scripts. The aggregate timing covers all of those operations.

With `FVM_PAIRED_FRAME_TIMING=1` the [player](../../flashVM/src/styxrpc/player_view_owner_time.inc) writes `FVM_PAIRED_WINDOW_INPUT` when an owner turn takes new input. The fields cover surface setup, window updates, Stage sync, event delivery and terminal input. Delivery reports elapsed and thread CPU times. The tab replay reports the median and phase breakdown for the slowest event batch.

A follow-up with 2,112 register-mode clicks timed the [mouse event path](../../flashVM/src/avm2/input_events.cpp). Event delivery took 301.952 ms in its longest input batch and the full click took 391.980 ms. Within the batch, MouseDown delivery took 175.039 ms, MouseUp picking took 67.184 ms and release completion including click delivery took 41.450 ms. These timings came from a separate run with additional instrumentation.

## v0.3086 · Native call chains and MouseDown latency

The [replay](../tests/check_as3_source_tabs.py) alternated the 151-line /Entry.as3 and the one-line /tools/scale.as3. Linux x64 Release, software SDL, NO_MEDIA. Both builds used the same DisVM and v0.3066 AS3 workspace. Each process rotated modes by file pairs. The first 42 clicks warmed caches. Each row has equal short and long tabs. All 12,096 retained clicks matched the expected image. Times in ms from injected click to image check.

| Build | Mode | Clicks | Median | p95 | p99 | Maximum | Interpreter / mode |
|---|---|---:|---:|---:|---:|---:|---:|
| v0.3078 JIT | Interpreter | 2016 | 12.794 | 32.304 | 53.490 | 324.494 | 1.000× |
| v0.3078 JIT | Stack | 2016 | 13.071 | 32.333 | 55.143 | 227.027 | 0.979× |
| v0.3078 JIT | Register | 2016 | 13.332 | 31.830 | 56.455 | 497.643 | 0.960× |
| v0.3086 | Interpreter | 2016 | 22.959 | 92.536 | 182.000 | 611.010 | 1.000× |
| v0.3086 | Stack | 2016 | 22.387 | 95.737 | 197.712 | 908.199 | 1.026× |
| v0.3086 | Register | 2016 | 23.239 | 110.979 | 301.756 | 1114.253 | 0.988× |

The table below gives MouseDown delivery time and VM-thread work inside it. The GC counters bracket that delivery.

| Build | Mode | MouseDown p95, ms | Max MouseDown, ms | GC captures | GC acceptances | Max acceptance, ms |
|---|---|---:|---:|---:|---:|---:|
| v0.3078 JIT | Interpreter | 4.252 | 29.172 | 8 | 6 | 24.030 |
| v0.3078 JIT | Stack | 3.988 | 33.988 | 3 | 0 | 0.000 |
| v0.3078 JIT | Register | 4.355 | 69.724 | 6 | 4 | 23.708 |
| v0.3086 | Interpreter | 11.570 | 125.289 | 7 | 3 | 31.834 |
| v0.3086 | Stack | 12.556 | 268.439 | 8 | 4 | 69.575 |
| v0.3086 | Register | 12.949 | 809.286 | 5 | 1 | 14.085 |

A diagnostic MouseDown took 161.430 ms with zero deltas on both GC counters. Of 36 instruction-address samples, 23 landed in libc, including 21 in allocator paths. Other samples landed in dynamic property lookup, callback dispatch and child ordering. On a separate input, samples landed in edge traversal during GC acceptance. The original long replay recorded acceptance inside 10 of 6,048 MouseDown events, with a maximum of 24.030 ms. In the final long replay the longest MouseDown took 809.286 ms with zero GC counter deltas. Of 96 samples, 57 landed in libc. The initial 175.039 ms observation measured the event delivery boundary.

[Single-listener delivery](../../flashVM/src/avm2/loader_events.cpp) uses rooted values without the two temporary vectors. [Small child permutations](../../flashVM/src/standard/movieclip_order.cpp) keep temporary keys in a local array. The paths preserve ordering checks, snapshots for multiple listeners and exact guest work. The GC acceptance deferral experiment raised full-click p95 in every mode. The scheduling change was dropped from the release.

In the final replay the longest input interval took 1057.965 ms, with 1057.893 ms in the event batch. That batch can include MouseUp, picking and click scripts. The median stack-to-register ratio was 0.963×. Host load varied between the series. [Isolated call measurements](../../flashVM/doc/REGISTER_JIT_ROADMAP.md) alternated both builds on one CPU.

The control replay reversed build order. Each row has 240 clicks per mode, with all images matching. Cells give full-click median and p95 in ms. Run-to-run variation within a build is comparable to the gap between builds.

| Build | Interpreter | Stack | Register |
|---|---:|---:|---:|
| v0.3078 JIT | 16.753 / 52.027 | 14.543 / 52.431 | 14.522 / 47.904 |
| v0.3086 | 16.223 / 62.853 | 16.305 / 57.786 | 15.699 / 55.955 |
| v0.3086 | 10.786 / 24.335 | 11.051 / 25.952 | 10.991 / 28.028 |
| v0.3078 JIT | 13.983 / 42.888 | 13.323 / 45.256 | 13.696 / 32.533 |

## v0.3093 · MouseDown allocations and source tab switches

Allocator hooks counted FlashVM calls inside 1,063 MouseDown deliveries. The previous build made 2,588,265 allocations, of which 2,004,528 originated in `service_value_id` as temporary strings. In a 123.86 ms event with zero GC counter deltas, one allocation on the property lookup path took 19.28 ms wall time. The [updated lookup](../../flashVM/src/avm2/library_services.cpp) compares bytes and length in the existing tables. It checks the protected attribute and reads the value without exposing mutable storage. The replay then counted 583,708 allocations in the same 1,063 events. The allocation count in `service_value_id` fell to zero. Total allocations fell by 77.4%.

The [tab replay](../tests/check_as3_source_tabs.py) alternated the 151-line /Entry.as3 and the one-line /tools/scale.as3. Linux x64 Release, software SDL, NO_MEDIA, with the same DisVM and v0.3066 AS3 workspace. Two runs per build, equal short and long tabs, with a mode change before each pair of files. The run order was A B B A. All 12,096 retained clicks matched the expected image. Times in ms from injected click to image check.

| Build | Mode | Clicks | Median | p95 | p99 | Maximum | Interpreter / mode |
|---|---|---:|---:|---:|---:|---:|---:|
| v0.3086 | Interpreter | 2016 | 16.935 | 66.709 | 202.291 | 1143.179 | 1.000× |
| v0.3086 | Stack | 2016 | 17.380 | 74.542 | 231.384 | 1439.995 | 0.974× |
| v0.3086 | Register | 2016 | 17.385 | 77.818 | 396.889 | 1497.589 | 0.974× |
| v0.3093 | Interpreter | 2016 | 15.852 | 57.328 | 150.659 | 1436.042 | 1.000× |
| v0.3093 | Stack | 2016 | 16.703 | 64.249 | 418.183 | 2076.361 | 0.949× |
| v0.3093 | Register | 2016 | 16.383 | 66.794 | 437.298 | 1095.307 | 0.968× |

MouseDown delivery time in ms. GC acceptances are counted within delivery.

| Build | Mode | Median | p95 | Maximum | GC acceptances |
|---|---|---:|---:|---:|---:|
| v0.3086 | Interpreter | 1.109 | 8.919 | 248.807 | 4 |
| v0.3086 | Stack | 1.183 | 8.663 | 334.929 | 3 |
| v0.3086 | Register | 1.196 | 8.630 | 463.417 | 1 |
| v0.3093 | Interpreter | 0.945 | 6.765 | 181.970 | 1 |
| v0.3093 | Stack | 1.018 | 7.571 | 301.802 | 1 |
| v0.3093 | Register | 1.005 | 7.912 | 502.299 | 5 |

In the longest input batch for one click on the final build, input took 1,520.009 ms, MouseDown delivery 149.465 ms and image capture 236.090 ms. The full click took 2,076.361 ms. A separate 502.299 ms MouseDown had zero GC counter deltas.

The two per-build rounds are listed in execution order. Each cell has 1,008 clicks.

| Build | Interpreter, ms | Stack, ms | Register, ms |
|---|---:|---:|---:|
| v0.3086 | 15.599 | 15.791 | 15.463 |
| v0.3093 | 18.625 | 18.677 | 19.639 |
| v0.3093 | 13.651 | 13.764 | 12.660 |
| v0.3086 | 18.895 | 18.684 | 19.969 |

## v0.3103 · Forward x64 regions with calls

The [tab replay](../tests/check_as3_source_tabs.py) alternated the 151-line /Entry.as3 and the one-line /tools/scale.as3. Linux x64 Release, software SDL, NO_MEDIA. DisVM, the v0.3066 AS3 workspace and the rest of the application were identical. The comparison used the v0.3093 and v0.3103 register code generators. Modes changed before each file pair. The run order was A B B A. All 12,096 retained clicks matched the expected image. Times in ms from injected click to image check.

| Build | Mode | Clicks | Median | p95 | p99 | Maximum | Interpreter / mode |
|---|---|---:|---:|---:|---:|---:|---:|
| v0.3093 | Interpreter | 2016 | 17.517 | 54.663 | 210.095 | 711.227 | 1.000× |
| v0.3093 | Stack | 2016 | 17.273 | 52.622 | 159.712 | 1000.850 | 1.014× |
| v0.3093 | Register | 2016 | 17.577 | 57.678 | 156.712 | 1039.254 | 0.997× |
| v0.3103 | Interpreter | 2016 | 15.317 | 59.954 | 298.195 | 1412.187 | 1.000× |
| v0.3103 | Stack | 2016 | 15.645 | 57.222 | 193.173 | 1268.776 | 0.979× |
| v0.3103 | Register | 2016 | 15.439 | 58.222 | 210.181 | 956.860 | 0.992× |

Per-run medians in execution order. Each cell has 1,008 clicks.

| Build | Interpreter, ms | Stack, ms | Register, ms |
|---|---:|---:|---:|
| v0.3093 | 17.887 | 17.907 | 19.056 |
| v0.3103 | 16.105 | 16.727 | 17.109 |
| v0.3103 | 14.347 | 14.463 | 13.938 |
| v0.3093 | 17.136 | 16.502 | 16.614 |

## v0.3110 · x64 resumable forward call graphs

The [same tab replay](../tests/check_as3_source_tabs.py) alternated the 151-line /Entry.as3 and the one-line /tools/scale.as3. Linux x64 Release, software SDL, NO_MEDIA. DisVM, the v0.3066 AS3 workspace and the rest of the application were identical. The tested register generators were v0.3103 and v0.3110. Modes changed before each file pair. The run order was A B B A. All 12,096 retained clicks matched the expected image. Times in ms from injected click to image check.

| Build | Mode | Clicks | Median | p95 | p99 | Maximum | Interpreter / mode |
|---|---|---:|---:|---:|---:|---:|---:|
| v0.3103 | Interpreter | 2016 | 14.189 | 48.297 | 103.917 | 524.507 | 1.000× |
| v0.3103 | Stack | 2016 | 13.749 | 50.269 | 96.799 | 386.689 | 1.032× |
| v0.3103 | Register | 2016 | 13.467 | 50.738 | 114.100 | 555.693 | 1.054× |
| v0.3110 | Interpreter | 2016 | 13.522 | 49.238 | 154.129 | 1311.875 | 1.000× |
| v0.3110 | Stack | 2016 | 13.760 | 50.589 | 149.965 | 659.510 | 0.983× |
| v0.3110 | Register | 2016 | 14.223 | 52.983 | 102.692 | 546.413 | 0.951× |

Per-run medians in execution order. Each cell has 1,008 clicks.

| Build | Interpreter, ms | Stack, ms | Register, ms |
|---|---:|---:|---:|
| v0.3103 | 15.415 | 14.998 | 14.545 |
| v0.3110 | 12.867 | 12.936 | 13.559 |
| v0.3110 | 14.265 | 14.733 | 14.963 |
| v0.3103 | 12.581 | 12.360 | 12.503 |

New compilations were counted within input processing. The warm series recorded 0, 0, 0 across the three modes in table order. Event processing took 1232.835 ms in the slowest interpreter click, including 623.311 ms in MouseDown. MouseDown and capture GC counters reported 0 ms.

A diagnostic run without signal sampling retained 3024 clicks. On the slowest MouseDown in stack mode, event delivery took 250.434 of the 250.492 ms. Path capture took 0.001 ms and event preparation took 0.057 ms.

## v0.3116 · Tab MouseDown and numeric Array keys

A 185.480 ms event contained a single `DesktopView.beginDrag` listener and 18 AS3 activations. Delivery to that listener took 182.162 ms. Within the event, `RightShelf.expanded` took 77.978 ms and the exclusive `beginDrag` body took 55.112 ms. In another event a single object allocation took 40.297 ms of wall time. These are individual peaks. [Listener](DesktopView.as3) · [Delivery](../../flashVM/src/avm2/loader_events.cpp).

A closed menu or an inside click exits `dismissOutside` before reading `Stage.focus`. x64 now combines the numeric read, operand copy and comparison emitted for the tab lookup. A separate instrumented series observed 423 completed native comparisons and 74 continuations after just the store. [Menu](SourceTabMenu.as3) · [x64 region](../../flashVM/src/avm2/register_jit/register_read_runtime.inc).

Linux x64 Release, software SDL, NO_MEDIA. The same replay alternated /Entry.as3 (151 lines) and /tools/scale.as3 (one line). The VM comparison used v0.3110 with and without the changes from this release. Both IDE builds use the v0.3066 sources with the one menu edit in the candidate. The replay, DisVM and build settings are shared. Runs were ordered A B B A. All 14,640 clicks matched their image. After warmup, equal numbers of both files were retained per mode, for 14,280 measurements. Latencies are in ms from injected click to checked image. [Replay](../tests/check_as3_source_tabs.py).

| Build | Mode | Clicks | Median | p95 | p99 | Maximum | Interpreter / mode | MouseDown p95 | MouseDown maximum |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|
| v0.3110 | Interpreter | 2380 | 11.117 | 25.159 | 44.243 | 676.546 | 1.000× | 2.995 | 611.977 |
| v0.3110 | Stack | 2380 | 11.258 | 27.137 | 52.621 | 426.352 | 0.987× | 3.253 | 97.304 |
| v0.3110 | Register | 2380 | 11.207 | 27.411 | 49.431 | 531.900 | 0.992× | 3.299 | 339.995 |
| v0.3116 | Interpreter | 2380 | 13.547 | 41.035 | 115.887 | 785.858 | 1.000× | 4.352 | 263.599 |
| v0.3116 | Stack | 2380 | 13.908 | 37.678 | 82.349 | 968.266 | 0.974× | 4.139 | 315.750 |
| v0.3116 | Register | 2380 | 13.749 | 40.690 | 100.327 | 871.733 | 0.985× | 4.363 | 293.758 |

Per-run medians in execution order.

| Build | Interpreter, ms | Stack, ms | Register, ms |
|---|---:|---:|---:|
| v0.3110 | 11.391 | 11.399 | 11.332 |
| v0.3116 | 14.794 | 14.966 | 14.706 |
| v0.3116 | 12.581 | 12.758 | 13.009 |
| v0.3110 | 10.922 | 11.066 | 11.005 |

The full-cycle median increased in all three modes. The register median increased by 22.7%. In the candidate, register mode took 1.5% longer than the interpreter at the median. The full replay did not reproduce the local comparison speedup.

The VM-only replay used one prebuilt SWF in both builds and retained 2304 clicks. All 2,544 images matched. Medians in table mode order were 15.255 / 15.759 / 16.012 ms before and 13.852 / 13.846 / 14.523 ms after. The previous/current register median ratio was 1.10× and p95 increased from 44.55 to 45.73 ms.

## v0.3118 · Resolve document slot by event target

`WorkspaceLayout` records the document slot by the identity of each tab or shelf card. Replacement retires the previous control identity. The forward tables use numeric Array cells. `shelfSlot` uses one Dictionary lookup on both mouse-down and click. [Implementation](WorkspaceLayout.as3).

The same x64 FlashVM binary with the v0.3116 changes and the same DisVM ran two SWFs built from shared sources. The SWFs differ by the tab and shelf index. Four A B B A passes each switched 1,560 times between /Entry.as3 and /tools/scale.as3. All 6,240 images matched. The table retains 5,880 post-warmup clicks balanced between both directions. Times are in ms. [Replay](../tests/check_as3_source_tabs.py).

| Build | Mode | Full median | Full p95 | MouseDown median | MouseDown p95 | MouseDown max | Interpreter / mode |
|---|---|---:|---:|---:|---:|---:|---:|
| v0.3116 | Interpreter | 8.133 | 18.810 | 0.629 | 2.630 | 126.817 | 1.000× |
| v0.3116 | Stack | 8.516 | 19.591 | 0.649 | 2.560 | 66.531 | 0.955× |
| v0.3116 | Register | 8.424 | 22.322 | 0.665 | 2.914 | 61.479 | 0.965× |
| v0.3118 | Interpreter | 8.230 | 23.205 | 0.585 | 2.800 | 179.855 | 1.000× |
| v0.3118 | Stack | 8.466 | 22.233 | 0.593 | 2.535 | 103.743 | 0.972× |
| v0.3118 | Register | 8.471 | 22.112 | 0.613 | 2.788 | 242.399 | 0.971× |

The register-mode median number of MouseDown VM steps was 1689 before and 1564 after. Median MouseDown fell from 0.665 to 0.613 ms. The previous/current ratio for the register-mode full median was 0.994×. Listener delivery accounted for 242.338 ms of the 242.399 ms maximum register-mode MouseDown. Event preparation took 0.060 ms.

## v0.3125 · Computed receivers and temporary arguments

Both builds use FlashVM v0.3120, the same DisVM and one prebuilt IDE SWF with the direct tab index. Build B adds the x64 changes. Linux x64 Release, software SDL, one CPU per test process. Four A B B A passes of 3,660 switches between /Entry.as3 and /tools/scale.as3 produced 14,640 image matches. After warmup, 2,380 samples per build and mode retain equal numbers of both directions. [Replay](../tests/check_as3_source_tabs.py).

| Build | Mode | Full median | p95 | p99 | MouseDown median | MouseDown p95 | MouseDown max | Interpreter / mode |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| A | Interpreter | 8.665 | 22.851 | 43.495 | 0.581 | 2.771 | 138.528 | 1.000× |
| A | Stack | 8.856 | 25.326 | 55.344 | 0.619 | 3.103 | 58.334 | 0.978× |
| A | Register | 8.954 | 24.377 | 48.632 | 0.618 | 2.929 | 71.004 | 0.968× |
| B | Interpreter | 8.955 | 25.460 | 52.441 | 0.568 | 3.177 | 82.528 | 1.000× |
| B | Stack | 9.312 | 26.570 | 52.056 | 0.552 | 3.222 | 58.422 | 0.962× |
| B | Register | 9.364 | 27.656 | 53.361 | 0.597 | 3.323 | 277.537 | 0.956× |

Times are in ms. There were no compilations in the retained samples. The register-mode native entry counter increased by 123761 across 2,380 switches. The counter includes the new regions. The previous/current full median ratio was 0.956×.

## v0.3134 · Window order and x64 call returns

The [replay](../tests/check_as3_source_tabs.py) alternated /Entry.as3 (151 lines) and /tools/scale.as3 (one line). Linux x64 Release, software SDL, one logical CPU per process, NO_MEDIA and STEPcode disabled. A uses the v0.3128 source. B adds lookup from cached window order and terminal x64 call results. Both use the same DisVM and IDE SWF. Four A B B A passes of 3,660 clicks verified 14,640 images. After warmup, each build and mode contributes 2,412 observations, evenly divided between the two directions. Times are in ms.

| Build | Mode | Full median | p95 | p99 | MouseDown median | MouseDown CPU median | MouseDown p95 | MouseDown max | Interpreter / mode |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|
| A | Interpreter | 8.202 | 39.993 | 104.503 | 0.562 | 0.549 | 3.823 | 132.454 | 1.000× |
| A | Stack | 8.494 | 38.747 | 107.585 | 0.580 | 0.565 | 3.785 | 67.077 | 0.966× |
| A | Register | 8.560 | 44.737 | 116.272 | 0.594 | 0.577 | 4.042 | 63.017 | 0.958× |
| B | Interpreter | 7.303 | 23.722 | 44.680 | 0.381 | 0.369 | 2.564 | 262.423 | 1.000× |
| B | Stack | 7.446 | 24.392 | 48.974 | 0.390 | 0.380 | 2.657 | 119.358 | 0.981× |
| B | Register | 7.428 | 23.203 | 42.312 | 0.399 | 0.387 | 2.499 | 142.404 | 0.983× |

The measured warm clicks produced no new compilations. The register switch median dropped from 8.560 to 7.428 ms. Within B, the interpreter median was 0.125 ms lower. A verification build was running on other cores during part of the final A pass. Across the first pair of passes, the register full median changed from 7.595 to 7.393 ms and MouseDown CPU time from 0.414 to 0.386 ms.

A separate A run recorded a MouseDown at 498.086 ms with 87.502 ms of thread CPU and 43 involuntary context switches. A detailed trace of another click recorded 110.309 ms of delivery and 42.361 ms of CPU. The window order check in `canDeferTabShelf` used 73.771 ms of exclusive wall time and 18.747 ms of CPU. VM polls in that click used 0.056 ms. The [child-index query](../../flashVM/src/avm2/display_index.inc#L35) can now use [the order from pointer picking](../../flashVM/src/avm2/pointer_changes.inc#L30).

A different MouseDown in B took 142.404 ms, including 124.744 ms recorded by the GC capture timer. The earlier 277.537 ms sample recorded 277.409 ms in event delivery and zero recorded GC time. A separate CPU measurement was unavailable for that sample.

The final source tree passed another 3,660 switches with the same SWF. This series includes the terminal `callstatic` correction and strict return fixture. Each mode contributes 1,206 warm observations.

| Mode | Full median, ms | p95, ms | MouseDown median, ms | MouseDown max, ms | Interpreter / mode |
|---|---:|---:|---:|---:|---:|
| Interpreter | 7.138 | 20.013 | 0.417 | 356.775 | 1.000× |
| Stack | 7.538 | 20.014 | 0.435 | 25.227 | 0.947× |
| Register | 7.304 | 19.855 | 0.439 | 91.261 | 0.977× |

## v0.3138 · GC during native input and x64 method entry

The [source-tab replay](../tests/check_as3_source_tabs.py) alternated `/Entry.as3` (151 lines) and `/tools/scale.as3` (one line) on Linux x64 Release with software SDL. Both players used the same IDE SWF and DisVM with `NO_MEDIA` and STEPcode disabled. A is v0.3134. B adds the immutable heap directory, input-scoped GC scheduling and the x64 changes in this release. The A B B A series checks 14,640 switches, including the bitmap and the long tab's breakpoint gutter. After warmup, each build and mode contributes 2,412 observations, evenly divided between the two directions.

The v0.3134 sample at 142.404 ms spent 124.744 ms capturing a GC snapshot inside MouseDown. Allocation pressure had enabled a script checkpoint to do that work. During native input, automatic collection now yields until the player returns to its outer loop. The GC thread expands the published object-address and identity pages. Owner work between input turns still includes unpublished references and conservative acceptance paths.

The register compiler combines the initial `GetLocal(this)` and `PushScope` in eligible input methods. The ordinary IDE uses passive crash frames even without active breakpoints. The native entry records both locations for the same source, and active debugger observers retain individual steps. The warm replay exercises 36 register regions per MouseDown compared to 18 in A, with zero new method compilations.

| Mode | A median, ms | B median, ms | A p95, ms | B p95, ms | B MouseDown CPU median, ms | B interpreter / mode |
|---|---:|---:|---:|---:|---:|---:|
| Interpreter | 7.384 | 8.474 | 30.725 | 26.269 | 0.447 | 1.000× |
| Stack | 7.499 | 8.699 | 30.145 | 25.136 | 0.475 | 0.974× |
| Register x64 | 7.619 | 8.818 | 30.392 | 26.717 | 0.490 | 0.961× |

A records capture in 11 warm MouseDown events and acceptance in nine. B records zero for both timers inside all 7,236 warm MouseDown events. The outer player-loop timers still reached 104.897 ms for capture and 129.920 ms for acceptance. The longest B MouseDown was 416.506 ms with 115.946 ms of thread CPU and 36 involuntary context switches. Both GC timers were zero within that event.

In B, the register full median was 0.344 ms above the interpreter and 0.119 ms above the stack JIT. The MouseDown CPU median differed from the interpreter by 0.043 ms. Across all three modes, full medians increased while p95 decreased in this run.

## Device checks

In a graphical session without the probe, open the same SVG with
`out/desktop-ide/run-desktop-ide.sh --as2 --local-pair --no-jit --document /path/to/Scene.svg`.
Repeat with `out/desktop-ide-as3`, then AS2. Repeat the triple with `--jit`.

1. On each launch zoom in and out with Ctrl+wheel, then with the trackpad. Compare the point under the pointer before and after the round trip.
2. Spread and pinch two fingers on the empty desktop. Release them in both orders. Verify that a single touch no longer moves the table after release and that a window can be selected.
3. Check 100% scale and position reset. In AS3 use **Desk → View** on the shelf. Close the window and verify that the SVG is unchanged.
4. Record the device, architecture, build, SDL backend, VM mode, gesture results and a separate timing series. Identify missing hardware explicitly.
