# fvm_swf_root

[Русская версия](SWF_ROOT.ru.md) · [Declaration](../include/flashvm/swf.h#L62) · [Implementation](../src/swf/context_playback.cpp)

```c
#include <flashvm/swf.h>

FVM_Result fvm_swf_root(FVM_Context *context, FVM_Object **out);
```

After loading a SWF, borrow its root MovieClip from `context`. If needed, the
call builds the scene from the canonical bytes and preserves the original input
size, including CWS compression. Construction leaves scripts and the playhead
untouched. Install the desired guest services before requesting or advancing
the root. The same pointer is returned by subsequent calls and is used by
[`fvm_advance`](../include/flashvm/flashvm.h#L97). [Loading](SWF_LOADING.md) · [Advance](FVM_ADVANCE.md)

Use [`fvm_swf_root_ex`](SWF_ROOT_EX.md) to set the root-stream policy at first import.

Call on the owner thread outside GC and teardown. `out` is required. [`FVM_OK`](../include/flashvm/flashvm.h#L44)
writes a borrowed pointer to `*out`. Failure clears `*out` and reports
[`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) for invalid input or lifecycle, [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48) for
a missing or unsupported movie, or the actual importer failure. The context
retains the root through collection until a successful replacement or context
destruction. A host that needs the old root after replacement must pin it
before reloading and release its pin afterwards. [Pinning](GARBAGE_COLLECTION.md)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_advance` | function | [include/flashvm/flashvm.h:97](../include/flashvm/flashvm.h#L97) |
| `FVM_Context` | struct | [src/core/runtime.hpp:371](../src/core/runtime.hpp#L371) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_Object` | struct | [src/core/runtime.hpp:229](../src/core/runtime.hpp#L229) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_swf_root` | function | [include/flashvm/swf.h:146](../include/flashvm/swf.h#L146) |
| `fvm_swf_root_ex` | function | [include/flashvm/swf.h:153](../include/flashvm/swf.h#L153) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
