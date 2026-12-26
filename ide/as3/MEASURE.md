# Compare installed DesktopIDE packages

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

## Device checks

In a graphical session without the probe, open the same SVG with
`out/desktop-ide/run-desktop-ide.sh --as2 --local-pair --no-jit --document /path/to/Scene.svg`.
Repeat with `out/desktop-ide-as3`, then AS2. Repeat the triple with `--jit`.

1. On each launch zoom in and out with Ctrl+wheel, then with the trackpad. Compare the point under the pointer before and after the round trip.
2. Spread and pinch two fingers on the empty desktop. Release them in both orders. Verify that a single touch no longer moves the table after release and that a window can be selected.
3. Check 100% scale and position reset. In AS3 use **Desk → View** on the shelf. Close the window and verify that the SVG is unchanged.
4. Record the device, architecture, build, SDL backend, VM mode, gesture results and a separate timing series. Identify missing hardware explicitly.
