# Local movie playback and debugging

[Русский](MOVIE_PREVIEW.ru.md) · [C debugger API](DEBUG_API.md) · [IDE debugger](../../ide/DEBUGGER.md)

[`fvm_paired_preview_install`](../include/flashvm/movie_preview.h#L18) adds
`openMoviePreview` and `openMovieDebug` to a host-owned ActionScript
object. Include `flashvm/movie_preview.h` and link `flashvm`. Call the
function on the owning thread with the object's [`FVM_Context`](../src/core/runtime.hpp#L353) and a rooted
input object. It returns [`FVM_OK`](../include/flashvm/flashvm.h#L44) or the registration error. The caller
owns the input object and publishes it to ActionScript.

The SDL player publishes the methods on `HostInput` independently of
`FVM_ENABLE_STYXRPC`. A linked scene can supply a matching SWD from
[SWL](../../linker/swl_build_swd.md).

`openMovieDebug(movieHex, fps, swdHex, startAtSource)` accepts lowercase hex
of a complete SWF and an integer or fractional rate from 1 to 60 FPS. The
optional SWD is also lowercase hex. Pass an empty string for action-level
debugging. The optional Boolean selects whether the first stop should seek
a mapped line. It defaults to true when symbols are supplied.

The handle owns an independent guest and copies state to the caller on
`tick()`. It exposes `debugStop`, `debugUnit`, `debugLine` and
`debugText`, plus `output` and the last completed raster. A false tick result
means guest execution ended. `point(unit, line, enabled)` queues a source
point using the SWD IDs and one-based lines. The caller reads the completion
counter `debugPointAck` and `debugPointStatus` after ticking.

`control(command, stop)` queues a command for the observed stop ID. Pause
uses command 1 and can be requested while running. Continue uses 2. Step,
Next and Finish use 3–5 for AVM1 actions and 6–8 for source lines. A busy
mailbox or stale stop returns false. Call `close()` to wake and join the
guest, including when it is stopped. Handle collection also closes it.

For a movie using `asinc`, `debugTasks` starts with the selected task ID
and lists one `ID state` row per live task. Task 0 is the timeline. States
are `r` (running), `p` (pause requested) and `s` (stopped).
`selectTask(id)` selects a live worker or the timeline. Read it on the next
`tick()` before sending commands. Stop IDs are unique across the guest, and
switching tasks changes the copied stack and locals. Workers share the movie's
SWD and conditional source points. Each worker evaluates conditions against its
own activation and keeps its own source step. An unmapped worker uses action
stepping. Closing the guest wakes all of its stopped workers before joining.

The preview factory `openMoviePreview(movieHex)` returns a regular playback
handle with `tick()` and `close()`. Both factories require a raster backend.
See [native guest entry points](../src/core/movie_debug/player_preview_debug.cpp)
and the [ordinary SDL player test](../../ide/tests/check_local_movie_debugger.py).

The paired AS3 desktop calls the same debugger factory as
`StyxTerminal.openMovieDebug(movieHex, fps, swdHex, startAtSource)`. This
form takes all four arguments. Use `controlMovieDebug(guest, command, stop)`
with the same numeric commands. The terminal checks that the handle belongs
to its context and invokes the guest's native callback. A debug guest passed
to `tickMoviePreview(guest)` returns a copied array in the order
`[rate, revision, image, output, stop, line, debugText, alive, unit, pointAck, pointStatus]`.
Use `setMovieDebugPoint(guest, unit, line, enabled)` with a mapped unit,
one-based line and numeric 1 to set or 0 to clear. The Boolean result reports
whether the request entered the guest mailbox. The next changed `pointAck`
reports completion with `pointStatus` zero on success. Zero
`stop` indicates that the guest has no retained stop. Read the last status
when `alive` is false and use `closeMoviePreview(guest)` to join the guest.
`readMovieDebugPage(guest, query)` copies fields of one exact stopped object.
For the timeline, send `0 stop object cursor` with decimal values. Start the
cursor at zero. The reply repeats the query, appends the next cursor and the
completeness bit, then supplies a tab and semicolon-delimited Watch records.
A zero next cursor ends the field list. A stale or refused query returns
false. The SDL replay opens a copied array and reads fields beyond the initial
snapshot in the interpreter and JIT.
[Paired SDL replay](../../ide/tests/check_as3_desktop_playback.py)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:353](../src/core/runtime.hpp#L353) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `fvm_paired_preview_install` | function | [include/flashvm/movie_preview.h:18](../include/flashvm/movie_preview.h#L18) |
<!-- source-links:end -->
