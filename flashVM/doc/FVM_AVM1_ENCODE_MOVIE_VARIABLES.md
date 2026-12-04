# fvm_avm1_encode_movie_variables

[Русский](FVM_AVM1_ENCODE_MOVIE_VARIABLES.ru.md) · [Legacy movie and variable loads](MOVIE_UNLOAD.md#http-methods-and-timeline-fields)

Include `flashvm/avm1_data.h` and `flashvm/avm1.h` and link to FlashVM. Use this
function in a GetURL2 host callback to prepare a request from a MovieClip.

```c
FVM_Result fvm_avm1_encode_movie_variables(FVM_Context *context, FVM_Object *clip,
    const FVM_Value *url, unsigned int method, FVM_Value *out);
```

Pass the live owner `context`, a MovieClip `clip` owned by it, a valid counted
string `url` and a writable `out`. With [`FVM_AVM1_URL_METHOD_GET`](../include/flashvm/avm1.h#L58), the result
contains the URL with form fields before any fragment. An empty form reuses
the input URL storage. With [`FVM_AVM1_URL_METHOD_POST`](../include/flashvm/avm1.h#L60), the result contains
only the form bytes, which may be empty. Pass those bytes to the HTTP provider
using `application/x-www-form-urlencoded`. The desktop host uses GET when the
body would be empty.

On [`FVM_OK`](../include/flashvm/flashvm.h#L44), read `out` using [`fvm_value_string_size`](../include/flashvm/value.h#L67) and copy any text the
host needs after the current turn. Newly encoded text belongs to the context.
The call takes a snapshot of own enumerable data fields and can run ActionScript
while converting object values to strings. Call on the VM owner thread and keep
the context and arguments live until return. The function performs no transport.

[`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) covers invalid arguments or method selectors.
[`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48) covers a form or expanded URL beyond the one-MiB encoder
budget. Allocation failure returns [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46). Errors from converting
field values or the execution budget propagate. Use `out` only after success.

[Declaration](../include/flashvm/avm1_data.h) · [Implementation](../src/standard/data/loadvars.cpp) · [Desktop request adapter](../frontend/common/player_impl/navigation_requests.inc)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_encode_movie_variables` | function | [include/flashvm/avm1_data.h:105](../include/flashvm/avm1_data.h#L105) |
| `FVM_AVM1_URL_METHOD_GET` | macro / define | [include/flashvm/avm1.h:58](../include/flashvm/avm1.h#L58) |
| `FVM_AVM1_URL_METHOD_POST` | macro / define | [include/flashvm/avm1.h:60](../include/flashvm/avm1.h#L60) |
| `FVM_Context` | struct | [src/core/runtime.hpp:345](../src/core/runtime.hpp#L345) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_Object` | struct | [src/core/runtime.hpp:210](../src/core/runtime.hpp#L210) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
| `FVM_Value` | struct | [include/flashvm/value.h:26](../include/flashvm/value.h#L26) |
| `fvm_value_string_size` | function | [include/flashvm/value.h:67](../include/flashvm/value.h#L67) |
<!-- source-links:end -->
