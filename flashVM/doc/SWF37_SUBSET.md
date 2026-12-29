# SWF37 and Flash Player 26 (R38)

[Русский](SWF37_SUBSET.ru.md) · [Roadmap](SWF13_3D_ROADMAP.md) ·
[SWF36](SWF36_SUBSET.md) · [API profiles](AVM2_API_PROFILE.md)

<a id="targets"></a>
## v0.2851 — SWF37 and portable vector print pages

Select SWF37 explicitly in the AS3 toolchain. The embedded PrintJob API remains available at its original level. The checked FP26 delta adds com.adobe.tvsdk.mediacore.utils::PSDKError with its constructor and code getter. TVSDK remains outside the implemented API. A host still controls printer access, user approval, page lifetime and submission.

### Capture and replay

Include `flashvm/print_page.h`. In the owner-thread [FVM_PLAYER9_PRINT_PAGE](../include/flashvm/player9.h#L20) callback, forward the original five values (settings, sprite, optional area, optional options, frame) and their count unchanged. Initialize a fresh output slot per page.

```c
FVM_PrintPageInfo info;
FVM_PrintPage *page = NULL;
FVM_Result status;
info.struct_size = sizeof(info);
status = fvm_print_page_capture(context, count, args, &info, &page);
```

On [FVM_OK](../include/flashvm/flashvm.h#L44) keep the page in the host job and return its numeric token to PrintJob. Each copy survives edits, collection and VM shutdown. At PRINT_SEND look up the tokens in order. Set the printer clip to (0,0,info.clip_width,info.clip_height) in points before calling `fvm_print_page_replay(page, sink, userdata)`. The capture already subtracts the source area origin. The clip is limited by the printable rectangle. Paper and printable dimensions are separate. The sink borrows each path, color, stroke width and winding rule. It may return an error to stop. A fresh replay restarts at the first path. Empty pages are valid. After all readers finish, call `fvm_print_page_destroy(page)` on success, cancellation or teardown.

Invalid geometry or arguments return [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47). Unsupported paints, a bitmap request, explicit frames or more than 16,384 paints or 262,144 commands return [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48). Allocation failure returns [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46). Failed capture preserves both outputs. A backend must discard any partial printer output on replay failure. See `tests/avm2_print_page.cpp` for two pages, cancellation and replay after VM shutdown.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_PLAYER9_PRINT_PAGE` | enum constant | [include/flashvm/player9.h:20](../include/flashvm/player9.h#L20) |
| `fvm_print_page_capture` | function | [include/flashvm/print_page.h:45](../include/flashvm/print_page.h#L45) |
| `fvm_print_page_destroy` | function | [include/flashvm/print_page.h:58](../include/flashvm/print_page.h#L58) |
| `fvm_print_page_replay` | function | [include/flashvm/print_page.h:53](../include/flashvm/print_page.h#L53) |
| `FVM_PrintPage` | struct | [src/capi/print_page.cpp:30](../src/capi/print_page.cpp#L30) |
| `FVM_PrintPageInfo` | struct | [include/flashvm/print_page.h:22](../include/flashvm/print_page.h#L22) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
