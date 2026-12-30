# Register Player 9 host services

[Русский](FVM_PLAYER9_SET_CALLBACK.ru.md) · [SWF 9 plan](SWF9_COMPLETION.md)

FlashVM resolves the Player 9 printing, authoring, text setup and heap diagnostic definitions in ActionScript 3. An embedding application can supply their platform operations through an owner-local callback. A standalone player reports printing as unavailable, returns empty authoring results on reads and leaves heap capture disabled. Install an authoring or diagnostic callback in a context that runs trusted SWF content.

## C reference

Include [flashvm/player9.h](../include/flashvm/player9.h) and link the FlashVM library.

```c
FVM_Result fvm_player9_set_callback(FVM_Context *context,
    FVM_Player9Callback callback, void *userdata);
```

| Argument | Meaning |
| --- | --- |
| `context` | Live FlashVM context on its owner thread. |
| `callback` | Synchronous [FVM_Player9Callback](../include/flashvm/player9.h#L47) or NULL to clear the capability. |
| `userdata` | Host pointer passed to each callback. FlashVM borrows it until replacement or context destruction. |

Call between script turns on the context owner. Registration returns [`FVM_OK`](../include/flashvm/flashvm.h#L44) when accepted, [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) for a null or retiring context, or [`FVM_ERROR`](../include/flashvm/flashvm.h#L45) during script execution or a native callback. Changing the registration invalidates any pending print job. A callback receives its context, operation, argument count, borrowed arguments, writable result and userdata. Keep it bounded. Copy any borrowed data needed after return. Managed return values must belong to this context. Returning [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48) selects the operation's unavailable result. Other errors propagate to the VM. The VM blocks nested requests to this callback and holds a native GC barrier during the call.

## Operations

Values in arrays use zero-based indices. Print dimensions are positive integers in points.

| [`FVM_Player9Operation`](../include/flashvm/player9.h#L17) | Callback arguments | Successful callback result |
| --- | --- | --- |
| [`FVM_PLAYER9_PRINT_START`](../include/flashvm/player9.h#L19) | None | Array with paper height, paper width, printable height, printable width and `"portrait"` or `"landscape"`. Return false, null or undefined on cancellation. |
| [`FVM_PLAYER9_PRINT_PAGE`](../include/flashvm/player9.h#L20) | Settings, Sprite, optional Rectangle and PrintJobOptions, frame number. Optional references arrive as null. Frame zero requests the current frame. | A context-owned value representing the captured page. Capture while the Sprite and its requested frame are available to the backend. |
| [`FVM_PLAYER9_PRINT_SEND`](../include/flashvm/player9.h#L21) | Settings and Array of captured page values in addition order. | Undefined. A failed submission leaves pages available for a retry. |
| [`FVM_PLAYER9_TEXT_TABLE`](../include/flashvm/player9.h#L22) | Font name, font style, color type and settings Array. | Undefined. The backend interprets the settings. |
| [`FVM_PLAYER9_HEAP_DUMP`](../include/flashvm/player9.h#L23) | Opaque label and counted text snapshot. | Undefined. The text includes total object count and up to 4096 entries with kind, property count and slot count. The VM leaves the destination up to the host. |
| [`FVM_PLAYER9_MM_EXECUTE`](../include/flashvm/player9.h#L24) | Authoring command String. | String result. |
| [`FVM_PLAYER9_MM_END`](../include/flashvm/player9.h#L25) | Boolean commit flag and notification String. | Undefined. |
| [`FVM_PLAYER9_ACTIONS_LIST`](../include/flashvm/player9.h#L26) | None | Array of custom action IDs. |
| [`FVM_PLAYER9_ACTIONS_GET`](../include/flashvm/player9.h#L27) | Action ID. | XML definition String. |
| [`FVM_PLAYER9_ACTIONS_ADD`](../include/flashvm/player9.h#L28) | Action ID and XML definition String. | Undefined. |
| [`FVM_PLAYER9_ACTIONS_REMOVE`](../include/flashvm/player9.h#L29) | Action ID. | Undefined. |
| [`FVM_PLAYER9_XMLUI_GET`](../include/flashvm/player9.h#L30) | Dialog property name. | Property String. |
| [`FVM_PLAYER9_XMLUI_SET`](../include/flashvm/player9.h#L31) | Dialog property name and value. | Undefined. |
| [`FVM_PLAYER9_XMLUI_ACCEPT`](../include/flashvm/player9.h#L32), [`FVM_PLAYER9_XMLUI_CANCEL`](../include/flashvm/player9.h#L33) | None | Undefined. |
| [`FVM_PLAYER9_CLIPBOARD_TEXT`](../include/flashvm/player9.h#L34) | Source SWF URL and counted UTF-8 String. | Undefined. The SDL owner accepts up to 65,536 bytes without embedded NUL. |
| [`FVM_PLAYER9_SHOW_SETTINGS`](../include/flashvm/player9.h#L35) | Source SWF URL and panel String, defaulting to `"default"`. | Undefined. The host chooses how to present the panel. |
| [`FVM_PLAYER9_SYSTEM_EXIT`](../include/flashvm/player9.h#L36) | Source SWF URL and a uint exit code, delivered as Number. | Undefined. The host owns the lifetime of the process. |
| [`FVM_PLAYER9_SYSTEM_PAUSE`](../include/flashvm/player9.h#L37) | Source SWF URL. | Undefined. Success suspends scheduling for this context. |
| [`FVM_PLAYER9_SYSTEM_RESUME`](../include/flashvm/player9.h#L38) | Source SWF URL. | Undefined. Success resumes scheduling. |
| [`FVM_PLAYER9_CAPABILITIES_INTERNAL`](../include/flashvm/player9.h#L39) | None | An integer Number from 0 to 4,294,967,295. An unavailable callback selects 0, the Linux Player 9 projector word. |

Treat the print settings and page arrays supplied by FlashVM as read-only. The job holds its page values until successful submission, replacement or collection. It accepts up to 4096 pages. The embedding application supplies capture and spooling. Stock FlashVM has no printer dialog, JSFL runtime or Adobe updater. ProductManager exposes the absent-product state. TextRenderer stores its three settings per context. Advanced font tables use the optional host request. The built-in rasterizer uses its ordinary text pipeline.

The new operations receive the source URL as their first argument.
It is an empty String when the host has supplied no source. A host can
use it to decide whether to accept the operation. [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48)
and [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49) decline the request without changing state.
Clipboard writes require a native mouse press or release or a native
key press. A write outside input raises SecurityError #2176. Null text
raises TypeError #2007.

An accepted pause suspends normal frame advancement, timer delivery,
user input to the movie and the LocalConnection, NetStream and remoting
queues. Socket and XMLSocket polling continues. Pending timer deadlines
stay in the queue. A missed interval is delivered once on the next poll
after resume. Callback replacement or successful replacement of the root
SWF also clears the pause. The owner should arrange process exit after
the callback has returned. [System implementation](../src/avm2/system_host.cpp)

[Implementation](../src/avm2/player9_host.cpp) · [PrintJob lifecycle](../src/avm2/player9_print.cpp) ·
[Executable host fixture](../tests/avm2_player9_host.cpp) · [Fixture commands](../tests/fixtures/avm2/README.md#player-9-optional-services-and-character-sets)

See the [fvm_print_page_capture / replay / destroy](SWF37_SUBSET.md#targets).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:381](../src/core/runtime.hpp#L381) |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_PLAYER9_ACTIONS_ADD` | enum constant | [include/flashvm/player9.h:28](../include/flashvm/player9.h#L28) |
| `FVM_PLAYER9_ACTIONS_GET` | enum constant | [include/flashvm/player9.h:27](../include/flashvm/player9.h#L27) |
| `FVM_PLAYER9_ACTIONS_LIST` | enum constant | [include/flashvm/player9.h:26](../include/flashvm/player9.h#L26) |
| `FVM_PLAYER9_ACTIONS_REMOVE` | enum constant | [include/flashvm/player9.h:29](../include/flashvm/player9.h#L29) |
| `FVM_PLAYER9_CAPABILITIES_INTERNAL` | enum constant | [include/flashvm/player9.h:39](../include/flashvm/player9.h#L39) |
| `FVM_PLAYER9_CLIPBOARD_TEXT` | enum constant | [include/flashvm/player9.h:34](../include/flashvm/player9.h#L34) |
| `FVM_PLAYER9_HEAP_DUMP` | enum constant | [include/flashvm/player9.h:23](../include/flashvm/player9.h#L23) |
| `FVM_PLAYER9_MM_END` | enum constant | [include/flashvm/player9.h:25](../include/flashvm/player9.h#L25) |
| `FVM_PLAYER9_MM_EXECUTE` | enum constant | [include/flashvm/player9.h:24](../include/flashvm/player9.h#L24) |
| `FVM_PLAYER9_PRINT_PAGE` | enum constant | [include/flashvm/player9.h:20](../include/flashvm/player9.h#L20) |
| `FVM_PLAYER9_PRINT_SEND` | enum constant | [include/flashvm/player9.h:21](../include/flashvm/player9.h#L21) |
| `FVM_PLAYER9_PRINT_START` | enum constant | [include/flashvm/player9.h:19](../include/flashvm/player9.h#L19) |
| `fvm_player9_set_callback` | function | [include/flashvm/player9.h:57](../include/flashvm/player9.h#L57) |
| `FVM_PLAYER9_SHOW_SETTINGS` | enum constant | [include/flashvm/player9.h:35](../include/flashvm/player9.h#L35) |
| `FVM_PLAYER9_SYSTEM_EXIT` | enum constant | [include/flashvm/player9.h:36](../include/flashvm/player9.h#L36) |
| `FVM_PLAYER9_SYSTEM_PAUSE` | enum constant | [include/flashvm/player9.h:37](../include/flashvm/player9.h#L37) |
| `FVM_PLAYER9_SYSTEM_RESUME` | enum constant | [include/flashvm/player9.h:38](../include/flashvm/player9.h#L38) |
| `FVM_PLAYER9_TEXT_TABLE` | enum constant | [include/flashvm/player9.h:22](../include/flashvm/player9.h#L22) |
| `FVM_PLAYER9_XMLUI_ACCEPT` | enum constant | [include/flashvm/player9.h:32](../include/flashvm/player9.h#L32) |
| `FVM_PLAYER9_XMLUI_CANCEL` | enum constant | [include/flashvm/player9.h:33](../include/flashvm/player9.h#L33) |
| `FVM_PLAYER9_XMLUI_GET` | enum constant | [include/flashvm/player9.h:30](../include/flashvm/player9.h#L30) |
| `FVM_PLAYER9_XMLUI_SET` | enum constant | [include/flashvm/player9.h:31](../include/flashvm/player9.h#L31) |
| `FVM_Player9Callback` | callback typedef | [include/flashvm/player9.h:47](../include/flashvm/player9.h#L47) |
| `FVM_Player9Operation` | enum | [include/flashvm/player9.h:17](../include/flashvm/player9.h#L17) |
| `fvm_print_page_capture` | function | [include/flashvm/print_page.h:45](../include/flashvm/print_page.h#L45) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
