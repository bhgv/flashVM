# Bind a fullscreen window to Stage

[Русский](FVM_STAGE_SET_FULLSCREEN_HOST.ru.md) · [Stage and events](AVM2_SCENES_EVENTS.md#fullscreen)

[`fvm_stage_set_fullscreen_host`](../include/flashvm/stage_fullscreen.h#L57) in [flashvm/stage_fullscreen.h](../include/flashvm/stage_fullscreen.h)
registers an optional window adapter in `libflashvm`. Call it on the VM owner
after importing the AS3 root with [`fvm_swf_root`](../include/flashvm/swf.h#L146) and before the first tick. Pass the loaded
`context`, the `host` function and its `userdata`. A null function clears
the binding. The adapter is borrowed through the last call or context
destruction. Replacing or clearing an active binding first requests exit
from the previous adapter.

The callback runs synchronously on the window owner with no VM reentry.
It receives an operation, a writable [`FVM_StageFullscreenDisplay`](../include/flashvm/stage_fullscreen.h#L20) and the
borrowed `userdata`. [`FVM_STAGE_FULLSCREEN_QUERY`](../include/flashvm/stage_fullscreen.h#L13) samples the current
window. [`FVM_STAGE_FULLSCREEN_ENTER`](../include/flashvm/stage_fullscreen.h#L14) and [`FVM_STAGE_FULLSCREEN_LEAVE`](../include/flashvm/stage_fullscreen.h#L15)
request a change. On success fill the monitor width and height in logical
display units and the confirmed `active` field (zero or one). Return
[`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48) when no display is available or [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49) when
a transition is refused. The output pointer is valid during the call.

The setter returns [`FVM_OK`](../include/flashvm/flashvm.h#L44) for success, including AVM1 contexts, or
[`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) for an invalid context or a call during script
execution. Allocation can return [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46). If exit fails,
the original binding remains installed and the exit error is returned.
All hosts may leave this adapter unset. The desktop SDL player registers
it for its ordinary movie window.

```c
result = fvm_stage_set_fullscreen_host(context, my_window_adapter, window);
if (result == FVM_OK)
{
    result = fvm_stage_sync_fullscreen(context, &placement);
}
```

The first call installs the owner's synchronous adapter. The next call
obtains the display dimensions before the SWF reads them. Use the same
owner in the presentation loop. See the [query contract](FVM_STAGE_SYNC_FULLSCREEN.md)
and the [SDL adapter](../frontend/common/sdl_window_fullscreen.inc).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_STAGE_FULLSCREEN_ENTER` | macro / define | [include/flashvm/stage_fullscreen.h:14](../include/flashvm/stage_fullscreen.h#L14) |
| `FVM_STAGE_FULLSCREEN_LEAVE` | macro / define | [include/flashvm/stage_fullscreen.h:15](../include/flashvm/stage_fullscreen.h#L15) |
| `FVM_STAGE_FULLSCREEN_QUERY` | macro / define | [include/flashvm/stage_fullscreen.h:13](../include/flashvm/stage_fullscreen.h#L13) |
| `fvm_stage_set_fullscreen_host` | function | [include/flashvm/stage_fullscreen.h:57](../include/flashvm/stage_fullscreen.h#L57) |
| `fvm_stage_sync_fullscreen` | function | [include/flashvm/stage_fullscreen.h:64](../include/flashvm/stage_fullscreen.h#L64) |
| `FVM_StageFullscreenDisplay` | struct | [include/flashvm/stage_fullscreen.h:20](../include/flashvm/stage_fullscreen.h#L20) |
| `fvm_swf_root` | function | [include/flashvm/swf.h:146](../include/flashvm/swf.h#L146) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
