# Stateful native modules (R55)

[Extension objects and independent contexts](NATIVE_EXTENSION_OBJECTS.md).

[Exact CAD model operations](CAD_MODULE.md).

[Русский](NATIVE_MODULE_STACK.ru.md) · [Native C API](NATIVE_API.md) · [AIR roadmap](AIR_COMPATIBILITY_ROADMAP.md)

The trusted local module loader now accepts the immutable C-linkage data symbol
`flashvm_native_module_v2` in addition to the existing V1 descriptor. The
descriptor negotiates the same core ABI and [`FVM_NativeApiV3`](../include/flashvm/native_lease.h#L89); V1 modules need
no changes. A module exports named stack callbacks and optionally pairs
`open_state` with `close_state`. Each open has independent state, not a global
variable or a serialized address.

| Contract | Meaning |
| --- | --- |
| [`FVM_NativeModuleDescriptorV2`](../include/flashvm/native_module.h#L107) | Exact size, version 2, core ABI, API version 3, immutable export array, paired state hooks |
| [`FVM_NativeModuleStackCall`](../include/flashvm/native_module.h#L88) | Owner context, rooted stack, borrowed call record |
| Stack positions | Arguments 1..n; return 0 or 1 values (top), or negative [FVM_Result](../include/flashvm/flashvm.h#L42) |
| `call->api` | Negotiated existing C function table |
| `call->state` | State belonging to this open only |
| `call->userdata` | Borrowed host data |

The host opens an authorized absolute local library path, inspects exports,
registers them by index through the existing lease mechanism, and closes the
module. Closing revokes registrations before destroying state and unloading.
Owner destruction detaches the handle, revokes callbacks and destroys state
once; the host still closes the detached handle. State hooks must not use VM
APIs. A failing constructor cleans up its own partial allocation. No exceptions
or longjmp cross the C boundary. Stack arguments/results are rooted during the
call. The library must be trusted, since the OS can execute initialization before
descriptor validation.

This is the Lua-like local stack path, not a replacement for existing
DisVM calls or the ANE/FRE adapter. Remote contexts still require a service
transport with explicit serialization and opaque handles. The tests exercise
V1, V2, host and AVM2 invocation, invalid results, revocation and detach.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_NativeApiV3` | struct | [include/flashvm/native_lease.h:89](../include/flashvm/native_lease.h#L89) |
| `FVM_NativeModuleDescriptorV2` | struct | [include/flashvm/native_module.h:107](../include/flashvm/native_module.h#L107) |
| `FVM_NativeModuleStackCall` | callback typedef | [include/flashvm/native_module.h:88](../include/flashvm/native_module.h#L88) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
