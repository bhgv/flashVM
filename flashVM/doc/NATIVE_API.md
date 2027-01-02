# Native extension API table v1 / v2 (R55 foundation)

[Extension objects and independent contexts](NATIVE_EXTENSION_OBJECTS.md).

[Exact CAD model operations](CAD_MODULE.md).

[Stateful stack modules](NATIVE_MODULE_STACK.md).

**0.3101 · Live exports.** When [function transfer](REMOTE_FUNCTIONS.md) is enabled, a broker can retain several native Functions with the same global name or several private methods from independent loads. A successful single or batch revocation, extension disposal or [DisVM module unload](FVM_STYXRPC_MODULE_UNLOAD.md) now drops the corresponding broker pins in one pass. A rejected batch leaves the targets live. A stale local Function can still be rooted by the caller, but invoking or exporting it again returns [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49). Explicitly retiring only the broker target of a live Function still allows a fresh export. Reclaim the heap before unloading a module and keep its session alive until the call has returned.

[Русский](NATIVE_API.ru.md) · [Native callbacks](EXTENDING_API.md) · [Lua-inspired API](LUA_STYLE_API.md) · [C89 tutorial](../examples/extending/native_api/README.md)

## Architecture

FlashVM already provides C callbacks, counted names and values, first-class
functions, constructors, accessors, GC roots and an independent Lua-inspired
argument stack. The [R55 roadmap](AIR_COMPATIBILITY_ROADMAP.md) calls for
reusing these interfaces for trusted extensions and DisVM calls, not
duplicating them. The gap addressed here is function-address negotiation:
a native component that has been loaded by its host may receive a table
instead of linking each individual FlashVM symbol.

The fixed v1 table exposes selected addresses of existing functions.
It is copied into storage owned by the caller. It contains no VM, no hidden
registry, no module lifecycle and no new stack implementation. Calls made
through its pointers are exactly the original C APIs, including the same
owner-thread and GC contracts. Registration writes into the supplied
context and ordinary AVM1/native JIT paths dispatch the same entries.

## ABI and lifetime

Use [fvm_native_api_query](FVM_NATIVE_API_QUERY.md) with
[FVM_NATIVE_API_VERSION_1](../include/flashvm/native_api.h#L16), [FVM_ABI_VERSION](../include/flashvm/flashvm.h#L25), and exact
sizeof([FVM_NativeApiV1](../include/flashvm/native_api.h#L26)). Mismatched table or core versions are rejected;
only a successful query publishes callable addresses. v1 is a fixed layout:
future incompatible or extended tables need a different version and shape.
It is not a negotiation of architecture or OS binary compatibility: code
must already be loadable for the host's address space, ABI and architecture.

The table contains **process-local** function pointers. They cannot be
marshaled to a remote VM, reused after unloading the host library, or be
treated as a security capability. The context remains opaque and works
only under its existing owner-thread contract. An extension does not obtain
ownership of a context or permission for I/O by receiving the table.
A callback's userdata and captured resources must remain valid while a
registration or any retained function value can call them.

## Table groups

| Group | Reused interfaces and behavior |
| --- | --- |
| Values and objects | Counted primitive initialization; object creation and counted property/global access. [value.h](../include/flashvm/value.h). |
| Function registration and invocation | Counted rooted registration, global call and first-class native function creation/invocation. [function.h](../include/flashvm/function.h), [value.h](../include/flashvm/value.h). |
| GC roots | pin/unpin and explicit LIFO root scopes. Use [GC native roots](GC_NATIVE_ROOTS.md) to retain values across collecting calls. |
| Lua-like callbacks | Counted registration and selected access, checks, pushes, fields and global operations on the existing [FVM_Stack](../src/capi/stack_c.cpp#L19). [auxlib.h](../include/flashvm/auxlib.h), [stack.h](../include/flashvm/stack.h). |

The [header](../include/flashvm/native_api.h) declares every function pointer
with its original signature. Refer to the linked C API contracts rather than
assuming an alternate ABI, ownership or error policy.

## Scope still open

The host still owns module loading and all callbacks outside the v2 leases.
ANE/FRE and remote Dis context negotiation remain separate. The existing [StyxRPC live calls](STYX_RPC_LIVE_DIS.md) and
[capability API](../include/flashvm/capability.h) remain independent.
A remote service routes serialized messages and opaque identities through
its authority; it never receives these pointer values. No new native package
format is specified, including the author-defined cellular format.

[Tutorial](../examples/extending/native_api/README.md) demonstrates host
negotiation and a numeric callback. [Test](../tests/native_api.c) checks
version rejection, unchanged table on error, real existing callback entries,
GC/root ownership, rejection of foreign captures, both callback shapes
and actual native-entry counters. Platform acceptance depends on real test
results, not the declaration.

## Local callback lifetime

The [v2 table](AIR_RUNTIME.md#native-leases) preserves v1 and adds per-registration revocation.

[Batch revocation and a Linux unload test](AIR_RUNTIME.md#native-group).

[Worker lifetime and cancellation](AIR_RUNTIME.md#native-workers).

[Negotiated local native table v3](AIR_RUNTIME.md#native-table-v3).

[Local native C module loader](AIR_RUNTIME.md#native-module-loader).

[Native module owner teardown](AIR_RUNTIME.md#native-module-owner-teardown).

0.2877: [Calling explicitly passed native module functions from AVM2](AIR_RUNTIME.md#native-module-avm2).

0.2880: [Native lease callbacks for Array and Vector](AIR_RUNTIME.md#native-module-collections).

0.2882: [AVM2 event delivery to native lease Functions](AIR_RUNTIME.md#native-module-events).

0.2883: [AS3 timers with native lease Functions](AIR_RUNTIME.md#native-module-timers).

0.2885: [Native lease callbacks for String.replace](AIR_RUNTIME.md#native-module-replace).

0.2895 — [One AS3 button with interchangeable C and DisVM handlers](../examples/embedding/lease_button/README.md). Source-built SWF, real DSO, DisVM, handler replacement and revocation: a click-driven lesson in both VM modes.

0.2889 — [Private Functions from local and DisVM modules](AIR_RUNTIME.md#native-private).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ABI_VERSION` | macro / define | [include/flashvm/flashvm.h:25](../include/flashvm/flashvm.h#L25) |
| `fvm_native_api_query` | function | [include/flashvm/native_api.h:86](../include/flashvm/native_api.h#L86) |
| `FVM_NATIVE_API_VERSION_1` | macro / define | [include/flashvm/native_api.h:16](../include/flashvm/native_api.h#L16) |
| `FVM_NativeApiV1` | struct | [include/flashvm/native_api.h:26](../include/flashvm/native_api.h#L26) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_Stack` | struct | [src/capi/stack_c.cpp:19](../src/capi/stack_c.cpp#L19) |
<!-- source-links:end -->
