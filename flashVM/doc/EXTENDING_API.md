# Native C extension API

[Русский](EXTENDING_API.ru.md) · [R55 roadmap](AIR_COMPATIBILITY_ROADMAP.md) · [C89 examples](../examples/extending/README.md)

## Architecture

FlashVM exposes context-local C callbacks, not a second VM or another
distributed runtime. Embedding hosts can register named functions,
constructors, methods, accessors and first-class native Function objects.
The installed standard library already uses these mechanisms for display,
drawing, MovieClip, media and event services. AVM1 interpreter and JIT
dispatch enter the same registered callbacks. Compatibility bindings for
AVM2 are explicit; not every AVM1 extension is automatically an AS3 trait.

Native code may link the public C API directly, or use the
[versioned local function table](NATIVE_API.md). The independent
[Lua-inspired stack API](LUA_STYLE_API.md) is another callback convention,
not the Lua binary ABI. The [live DisVM service bridge](STYX_RPC_LIVE_DIS.md)
uses its existing protocol and retained context-specific services rather
than process-local callback pointers.

## Callback and registration

[`FVM_NativeFunction`](../include/flashvm/value.h#L41) in [value.h](../include/flashvm/value.h) receives:

- `context`: the local owning context; unavailable after its destruction.
- `self`: the bound receiver, global for ordinary named host calls and
  the original receiver for object methods.
- `argc`, `argv`: counted borrowed arguments; array may be NULL for zero
  arguments. Never retain the array pointer.
- `result`: writable result cell; initialize it to a valid value. Returned
  objects must belong to this context. Native result strings are normalized
  to context storage at successful return.
- `userdata`: a host-owned opaque pointer; arbitrary memory is not GC-scanned.

Return [FVM_OK](../include/flashvm/flashvm.h#L44) or a documented [FVM_Result](../include/flashvm/flashvm.h#L42) and check types/counts before
reading. Ordinary callback entry guards GC reentry; do not directly throw
C++ exceptions or longjmp across the C ABI. Invoke only from the context's
owner thread under the contract of the calling function.

Use [fvm_register_function](../include/flashvm/value.h#L153) or [fvm_register_function_rooted](../include/flashvm/value.h#L160) for named
callbacks, and [fvm_call](../include/flashvm/value.h#L204) for the host to invoke them. Counted variants
retain embedded NUL according to the existing name semantics. A rooted
registration traces its optional same-context capture. Replacing a name
drops the old registration root, but already retained Function values and
active invocations may preserve old entries. There is no generic unregister
or safe dynamic native-module unload yet: userdata and code must remain
valid while any callable reference survives.

## Object access and GC

[fvm_object_create](../include/flashvm/value.h#L84), [fvm_object_set](../include/flashvm/value.h#L106), [fvm_object_get](../include/flashvm/value.h#L102), [fvm_set_global](../include/flashvm/value.h#L129) and
[fvm_get_global](../include/flashvm/value.h#L125) operate on the owning context. Return an object by
initializing a result with [fvm_value_undefined](../include/flashvm/value.h#L46), selecting [FVM_VALUE_OBJECT](../include/flashvm/value.h#L21),
and assigning its same-context object. A borrowed C pointer is not a GC
root. Pin/unpin or use temporary LIFO root scopes to keep values alive
across collecting calls; see [native GC roots](GC_NATIVE_ROOTS.md) and
[callback captures](../tests/gc_callback_captures.c).
String storage may be arena-managed (default) or traced; borrowed external
string memory stays caller owned through the synchronous call.

Use [fvm_register_constructor_rooted](../include/flashvm/value.h#L213), [fvm_object_define_method_rooted](../include/flashvm/value.h#L171),
[fvm_object_define_accessor_rooted](../include/flashvm/value.h#L243), and [fvm_function_create_native](../include/flashvm/function.h#L57) for
ordinary class/instance and first-class callback behavior. See
[prototypes](../examples/extending/prototypes/README.md),
[callable objects](../examples/extending/callable_objects/README.md),
and [native method tests](../tests/native_prototype_methods.c).

## Outstanding R55 work

A general C native-module loader, native-library ABI/architecture checks,
module generation and safe unload, ANE/FRE adaptation and remote caller
contexts are not implemented by the registration API or table. In-process
native code is trusted, not sandboxed. The author-defined cellular format
remains open. Validate both directions of DisVM service calls using existing
StyxRPC/UniBus interfaces; do not send local pointer values to a remote
process.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_call` | function | [include/flashvm/value.h:204](../include/flashvm/value.h#L204) |
| `fvm_function_create_native` | function | [include/flashvm/function.h:57](../include/flashvm/function.h#L57) |
| `fvm_get_global` | function | [include/flashvm/value.h:125](../include/flashvm/value.h#L125) |
| `FVM_NativeFunction` | callback typedef | [include/flashvm/value.h:41](../include/flashvm/value.h#L41) |
| `fvm_object_create` | function | [include/flashvm/value.h:84](../include/flashvm/value.h#L84) |
| `fvm_object_define_accessor_rooted` | function | [include/flashvm/value.h:243](../include/flashvm/value.h#L243) |
| `fvm_object_define_method_rooted` | function | [include/flashvm/value.h:171](../include/flashvm/value.h#L171) |
| `fvm_object_get` | function | [include/flashvm/value.h:102](../include/flashvm/value.h#L102) |
| `fvm_object_set` | function | [include/flashvm/value.h:106](../include/flashvm/value.h#L106) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `fvm_register_constructor_rooted` | function | [include/flashvm/value.h:213](../include/flashvm/value.h#L213) |
| `fvm_register_function` | function | [include/flashvm/value.h:153](../include/flashvm/value.h#L153) |
| `fvm_register_function_rooted` | function | [include/flashvm/value.h:160](../include/flashvm/value.h#L160) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_set_global` | function | [include/flashvm/value.h:129](../include/flashvm/value.h#L129) |
| `FVM_VALUE_OBJECT` | enum constant | [include/flashvm/value.h:21](../include/flashvm/value.h#L21) |
| `fvm_value_undefined` | function | [include/flashvm/value.h:46](../include/flashvm/value.h#L46) |
<!-- source-links:end -->
