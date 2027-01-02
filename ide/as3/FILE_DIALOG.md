# Shared file dialog

**0.3176 · Model families.** Models, resources and all compatible motion formats are placed in [subject folders](models/README.md). Motion selection starts in the currently loaded model’s directory. Existing flat samples are consolidated during generation/installation.

The dialog receives one complete sorted directory on a background worker. The wheel, thumb and cursor operate on that snapshot. Rows that remain visible keep their sprites as they scroll. The toolbar retains its existing paint.

DisVM registers [Dirnotify](../../disVM/runtime/DIRNOTIFY.md) for a supported directory and delivers an invalidation on StyxRPC. Changing or closing the folder cancels the subscription. A worker validates the next listing and the interface keeps the current one available until the result is ready. Generation checks discard late results. Providers without notifications still support explicit navigation and mask changes. Linux notifications cover immediate entries. Run the search again to refresh deeper recursive matches.

**0.3145 · Directory filtering and ranking.** On Linux x64, 30 reads per configuration used the viewer’s standard `*.{obj,stl,smd,glb,gltf,ply}` mask and 87 model files. The service measurement spans open and stat through a complete encoded reply. Median in DisVM JIT fell from 150.5 to 13.5 ms (11.1×), and in the interpreter from 174.5 to 11.0 ms (15.9×). p95 dropped from 233.5 to 20.0 ms and from 294.2 to 15.1 ms, respectively. On 4,096 files, the new median was 35.5 ms in JIT and 28.0 ms in the interpreter over 30 reads per mode.

In a separate paired SDL replay, two launches per version and mode measured opening the same 87-file folder from input to visible rows. Medians were 1143 to 1022 ms in JIT and 823 to 754 ms in the interpreter. These end-to-end measurements cover request dispatch and display. The eight runs also completed 48 wheel jumps each. The four new runs showed no blank list on any of their 192 jumps.

**0.3143 · Directory scrolling.** The paired SDL player opened 87 model files. Each series moved Columns between the two ends of the list 48 times. The probe measured elapsed time from SDL input enqueue to the expected pixels. The JIT median decreased from 789.955 to 50.340 ms and p95 from 1940.377 to 143.622 ms. The old player displayed a blank list on all 48 moves. The new player kept rows visible on all 48, with a 84.431 ms interpreter median. Each move in the two new runs used the viewer's independent pane. The paired test also observed an externally created file and exited with the chooser open.

A separately instrumented open spent 2 ms reading VFS directory batches, 212 ms preparing and filtering records, 102 ms in the remaining service work including ordering, and 12 ms sending the completed reply. This trace preceded the simple extension mask fast path. First open and refresh after an event include request startup and presentation.

**0.3162 · Large repeated motion.** Three JIT loads of `woman-high.smd` (109728 triangles) and independent `wave.x` in one viewer passed the retained-heap threshold: 13188–13201 objects, 27728027–27728082 managed string bytes at equal playback checkpoints. Loading 22432/23630/10160 ms; viewport changes 24/20/16 per approximately two-second sample. Dummy SDL CPU run, not GPU performance.

**0.3161 · Retained heap acceptance.** With `--check-gc`, compare each repeat to its first matching loading or playback stage, grouping alternating types separately and comparing the same clip ordinal. Permit at most the greater of 256 objects or 1% and 64 KiB or 1% of managed string bytes above that baseline. This catches retained-heap growth in that scenario; it is not proof of bounded total native/GPU memory. Run [the metric controls](../tests/test_viewer_gc_metrics.py) separately to check rejection of simulated object and string leaks.

**0.3142 · Static CAD/large SMD replacement.** [The paired probe](../tests/check_viewer_static.py) alternates two different files in one live viewer and requires a full GC pair and an actual changed viewport for every load. Linux x64, CPU window path, four consecutive loads per mode: flange/woman-high/flange/woman-high. JIT load milliseconds: 7074 / 24423 / 8414 / 18009. Interpreter: 5487 / 22314 / 11337 / 17616. After the final full pass for each load, both modes report live object counts 14213 / 9771 / 14217 / 9771 and string bytes 288374 / 27727843 / 288375 / 27727843. These are observed GC string figures, not total process or GPU memory. Use `--model ide/as3/models/cad-flange/cad-flange.obj --alternate generated/woman/woman-high.smd --rounds 4` with the normal GC-linked SDL probe.

**0.3137 · Clip+ and full GC.** Add [the optional C99 wrapper](../tests/paired-sdl-as3-viewer-gc.c) to the paired SDL player test, compile with `-IflashVM/include` from the repository root and add `-Wl,--wrap=fvm_gc_collect` alongside the existing SDL_RenderPresent wrapper on GNU-compatible linkers. Leave this object out of production players.

In [check_viewer_motion.py](../tests/check_viewer_motion.py) append `--sample cow --format x --cycle-external --switches 2 --rounds 2 --check-gc --metrics viewer.log` to the usual paired command. For embedded clips try `--sample jumping-spider --gltf --embedded --switches 3 --check-gc --mode no-jit`. Only new log lines count. The check requires at least two successful full collections per model load and per motion selection, including the first Play for embedded clips. Loading passes do not count towards Clip+. To repeat model replacements try `--sample woman-high --format x --alternate --rounds 2 --check-gc` with pre-generated assets. The wrapper observes calls without starting collections.

Each `full_gc` row records reclaimed objects, live objects, pinned objects and allocated string bytes. Compare the same clip after warm-up. Different poses and clips can hold different numbers of objects. These counters exclude separate native geometry buffers, driver memory and allocator overhead.

**0.3132.** The [paired test](../tests/check_viewer_motion.py) accepts `--switches 1..50` for repeated selections on one model. Try `--sample shore-crab --format x --cycle-external --switches 3 --rounds 2` or `--sample jumping-spider --gltf --embedded --switches 4 --mode no-jit`. Each interval must show three or more viewport changes. The test measures visible changes, without certifying a hardware frame rate.

**0.3131 · [DirectX X](../tutorials/viewer-motion.md).** Choose Motion and open cow-motions.x on cow.smd. Test both sets with `--sample cow --format x --cycle-external --rounds 2`.

**0.3123 · [IQE](../tutorials/viewer-motion.md).** For the paired viewer test use `--sample cow --format iqe --cycle-external`.

**0.3117.** The DisVM pool can reuse a released snapshot of the same aligned size across consecutive loads. See [arena search](../../disVM/runtime/METADATA-PROGRESS.md) and its [generation, split and merge tests](../../disVM/runtime/test_pool_search.c).

**0.3117 · Cancellation.** Only the file worker closes the eight-slot mailbox. The owner marks its private cancellation channel and makes one slot available for the one send already in progress. The worker consumes the rest of the counted reply on the old port, discarding cancelled records. This also applies when closing the window. Previously the next request could wait forever opposite an unread directory record. The wire format and port names are unchanged.

Run [the paired playback test](../tests/check_viewer_motion.py) with the normal player fixture and add `--sample cow --clip walk --format md5anim --rounds 8 --alternate`. Each round must load a model in the same window and show at least three changes in the viewport. The default is one round, the maximum is 50. Alternation requires a generated rig, external motion and two or more unpadded rounds. It switches between SMD and GLB, starting with SMD unless `--glb` is set.

**0.3076.** For up to 256 matching entries the [directory service](../dis/app/desktop-file-page.b) passes all keys to [Filebytes.order](../../disVM/runtime/FILEBYTES.md). Directories come first. Only the selected column changes direction, with ascending names for ties. Sizes retain all 64 bits. When more rows match or acceleration is unavailable, the service feeds the collected rows to the heap and continues the same scan. The small-page formatter reuses repeated dates.

**0.3075.** For text models and motions over 512 KiB the service validates the full [UTF-8 byte snapshot](../../disVM/runtime/FILEBYTES.md) before replying. The existing named channel carries the success prefix separately, then Text records of up to 512 KiB on scalar boundaries. Progress counts records including the prefix. STL, explicit binary requests and the portable fallback retain their handling. The full VFS snapshot and a receiver string still exist. Automatic bulk channel selection remains open.

**0.3074.** The paired dialog test now passes with `woman-high` and independent motion in both JIT and interpreter. The [AVM2 header search](../../flashVM/doc/STRING_ENCODING_STORAGE.md) was fixed. Loading still assembles the complete text.

**0.3073 — Direct record handoff.** The workspace worker forwards the original counted named reply records as they arrive, through an eight-record local queue. It no longer joins the complete reply, splits it into 262,144-unit strings and sends it for a second join. The owner checks the model success prefix on the first small record, assembles one snapshot and then parses it. Progress shows accepted records, then indeterminate snapshot assembly and parsing. Closing the local mailbox discards obsolete data; the old named reply is drained. The queue bounds in-flight records, not file size. The paired pig and cow motion samples load and animate in JIT and interpreter respectively; the 27,691,211-byte high-polygon SMD still fails the paired end-to-end test. Direct VFS measured 147 ms for bytes and 5,544 ms for UTF-8 text; automatic independent UniBus bulk data channels and raw encoded buffers remain open.

**0.3071 — Responsive directory and model loading.** The same SWF dialog now retains unchanged cells, coalesces IDE mask typing for 120 ms, and uses the native [Filebytes matcher](../../disVM/runtime/FILEBYTES.md) with the original Limbo fallback. UTC dates no longer loop over years. A model or independent motion read displays the DisVM/VFS read phase (unknown total), then the percentage of received source records, then of the local copied UTF-16 reply if fragmented. Before parsing, the owner presents an indeterminate “Parsing and preparing 3D” phase. These are separate phases, not an estimated overall percentage. Status updates are nonblocking; cancellation discards obsolete local progress. The previous named request may still finish. The automatic UniBus stream route remains a follow-up.

**Transport follow-up.** The 0.3065 counted local handoff is an interim compatibility measure, not the desired final file protocol. [UniBus byte streams](../../lib/styxrpc/BULK_CONTROL.md) use 64-bit transfer lengths and independent data channels; the common named Channel/VFS route needs automatic admission, streaming and cancellation without app-level splitting. Do not equate the existing per-S-record body bound to a file size limit.

**0.3065.** Explicit model and binary reads return up to 65,536 Unicode scalars per named record (the ordinary editor and directory responses remain at 2,048). The local worker hands off replies over 262,144 UTF-16 code units in a counted stream of blocks, without splitting surrogate pairs; the display owner consumes up to eight records per turn and rejects incomplete streams. The single S-record body limit is unchanged; simultaneous live copies and decoding still require memory. Obsolete local streams are closed without interrupting the previous named request.

**0.3061.** The existing dialog uses [Filebytes](../../disVM/runtime/FILEBYTES.md) for large UTF-8 snapshots, binary STL, GLB and raster image imports. Files shorter than 1536 bytes stay in Limbo. Install DisVM with the rebuilt `idefileops.dis` and `desktop-ide.dis`. A runtime without the optional module can still execute the same bytecode. The [block test](../tests/check_viewer_bytes.py) compares both execution modes against Python.

**Opening large files.** Thumbnail thresholds apply to automatic previews. Explicit Open reads a full source file or 3D model. The [file service](../dis/bridge/idefileops.b) sizes the buffer from the open file and checks for growth and invalid UTF-8. Rebuild the desktop modules, the AS3 movie and both runtimes together.

Back and Forward work in the shared IDE and Linux FileReference window. In the IDE use Alt+Left, Alt+Right and Alt+Up for back, forward and parent. Ctrl+1, Ctrl+2 and Ctrl+3 select details, columns and icons. The IDE retains the layout and date format when reopening with the same file provider.

[Colored PLY models in the IDE](../tutorials/viewer-3d-ply.md)

[GLB in the IDE with StyxTerminal.previewGLB](../../flashVM/doc/STYX_TERMINAL_PREVIEW_GLB.md). The installer builds `models/planet/planet.glb`. Add `--glb` to the paired test for a ModelIO-enabled player.

[Русский](FILE_DIALOG.ru.md) · [IDE](README.md) · [3D viewer](../tutorials/viewer-3d.md) · [Linux player](../../flashVM/doc/LINUX_SWF_FILE_WINDOW.md)

Press **Ctrl+O** to open or **Ctrl+Shift+S** to save under a different name. In **Files → 3D viewer**, press **Open…**. Both routes use the same [FileDialog](FileDialog.as3). Image import, SWF export, frame script load and save also use this control. AVM1 and AVM2 movies using FileReference with the default Linux adapter see the same component.

## Selecting a file

1. Double-click a folder or type an absolute directory and press **Go**. **Up** opens the parent and **Root** returns to the VFS root.
2. Type a mask to update the results as you type. **Subfolders** extends the search down the tree. **All files** resets user filtering and recursion. The caller still enforces its format checks.
3. Choose **Details**, **Columns** or **Icons**. Click a heading to sort all matches by name, type, byte count or modification time. Click again to reverse. Directories stay first. Toggle **Date and time** to show just the date. IDE dates are UTC. The Linux player uses local time.
4. Scroll with the wheel, thumb, middle mouse drag, two fingers or Page Up / Page Down. In the IDE **Ctrl+L** and **Ctrl+F** select the address and mask text. **Tab** cycles the list, address and mask. **Shift+Tab** reverses the order.
5. Single-click a file or folder to place the cursor there. Arrow keys move the cursor in the current layout. Home and End take it to either end. Page Up and Page Down move by a page. Enter or double-click activates the entry. For a new file, type the full path. **Esc** cancels.

| IDE example | Matches |
| --- | --- |
| `*.{obj,stl,smd,glb,gltf,ply}` | All six model extensions |
| `/models/boat?.obj` | One character between boat and the dot |
| `/art/part[1-3]/*.{png,jpg}` | Images in three directories |
| `/src/**/*.as[23]` | Scripts in src and its descendants |
| `re:^(boat|ship)[0-9]+\.(obj|glb)$` | Numbered models named boat or ship in the open folder |
| `text:ship[2].obj` | An exact name containing square brackets |

Masks match the whole name, folding ASCII and Russian letters. A leading `**/` enables descent. Each ordinary intermediate component consumes one level. Press **Go** or Enter to apply an address mask. Ordinary name filtering leaves folders available for navigation.

In the DisVM-backed dialog, use `re:` for a whole-name regular expression or `text:` for a literal name in the open folder. Regular expressions support literals, `.`, bracket classes and ranges, negated classes, groups, `|`, `*`, `+`, `?`, `^` and `$`. A backslash quotes the next character outside a class. A malformed expression is rejected. For example, counted repetitions and backreferences are outside this syntax. Use ordinary glob syntax for directory components and recursive searches.

The [Coco/R grammar](../../disVM/runtime/dirrank/dirpat.atg) generates the parser at build time. The [pattern compiler](../../disVM/runtime/dirrank/pattern.c) lowers each basename mask to a compact Thompson program once per snapshot. [Dirrank](../../disVM/module/dirrank.m) reads from the already-open VFS cursor. Each match enters an [AVL tree with subtree counts](../../disVM/runtime/dirrank/tree.c). The result writer visits the requested ranks in order and preserves the existing StyxRPC format.

**Icons** shows PNG, JPEG and GIF thumbnails up to 192 KiB with IMAGE_CODECS enabled. The IDE also previews OBJ, ASCII and binary STL, SMD, PLY and GLB files up to 32 KiB. GLB and [binary STL](../tutorials/viewer-3d-stl.md) require ModelIO. Use `--stl` to check the thumbnail and the opened model. Large, invalid or unsupported files retain their extension icons. Opening a file has its own limits. Only visible files are read, one at a time. The IDE requests them through DisVM. Replies to an old mask or directory are discarded. The page keeps only the 88 × 48 thumbnail. Use `--images` in the paired test to verify PNG colors.

## Reusing the control

[WorkspaceFiles](WorkspaceFiles.as3) sends [read requests](WorkspaceFileJob.as3) over [dedicated DisVM ports](../dis/app/desktop-text.b). The viewer uses `/ide-files-0` and `/ide-files-1`, the editor uses numbers 2 and 3. The [service](../dis/app/desktop-file-page.b) sorts records and reports the match count. During search opening a visible folder takes precedence over scrolling and layout changes. Each dialog keeps one active and one latest queued request. One obsolete reply can finish on the other port. Closing cancels the subscription and discards late results. An existing VFS scan may finish on the worker. The [SDL test](../tests/paired-sdl-as3-file-dialog.c) covers search, navigation, cancellation and reopening. Editor operations keep the original ticket and receive the exact path. The viewer requests a copied model at that path. The root listing omits IDE endpoints and service mounts. A mount path can still be entered directly.

The [Linux adapter](../../flashVM/frontend/linux/chooser/FileWindow.as) forwards commands to the private host. New callers provide a snapshot through `snapshot()` and an `edit(key,value)` handler. The layout, [rows](FileRowView.as3) and [scrolling](FileScroll.as3) are shared. The separate IDE presentation explicitly started with `--as2` still uses its legacy AVM1 code.

Rebuild and install DisVM, `desktop-ide.dis` and `desktop-view-as3.swf` together. The AS3 installer names this movie `desktop-view.swf`. The Linux player embeds its movie during the build.

## Verification

For the [paired test](../tests/check_as3_file_dialog.py), link a Linux test copy of flashvm_styx_player with the [event fixture](../tests/paired-sdl-as3-file-dialog.c) and `-Wl,--wrap=SDL_RenderPresent`. Pass `--disvm`, `--player`, `--movie` and `--font`. Supply the companion modules beside DisVM, the desktop movie and a font covering Cyrillic. The test selects a model by mouse, checks the rendered sail, opens a source and compares the bytes after Save As in both VM modes.

[Limits](../../docs/LIMITS.md) · [Directory tests](../tests/check_viewer_files.py) · [SWF events](../tests/check_viewer_dialog.py) · [Paired VM test](../tests/check_as3_file_dialog.py)
