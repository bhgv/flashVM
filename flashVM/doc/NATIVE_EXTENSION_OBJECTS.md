# Extension objects and independent contexts

[Русский](NATIVE_EXTENSION_OBJECTS.ru.md) · [Stateful modules](NATIVE_MODULE_STACK.md) · [CAD](CAD_MODULE.md) · [R55](AIR_COMPATIBILITY_ROADMAP.md)

A native extension is a group of ordinary Function values in an ordinary Object,
not a collection of unrelated global callbacks. The host chooses each instance
and publication name. No CAD or other module-specific name is built into an
interpreter, compiler, or JIT. AVM2 has a single approved import,
`flashvm.Extensions`, that reads the owner's explicit `Extensions` namespace;
AVM1 may use `Extensions` directly or a host-published alias such as `CAD`.
The host creates the namespace on first publication. No script import causes
native code to load or opens a new OS file.

## Ownership and use

- [`fvm_native_module_object`](FVM_NATIVE_MODULE_OBJECT.md) builds a private
  object from all V1 or V2 exports on a successfully opened local module.
  Each separate V2 open owns a private extension state. Its callbacks receive
  the actual owner [FVM_Context](../src/core/runtime.hpp#L382), a rooted argument stack, and that open's opaque
  state. Multiple objects built from one module handle share its state. V1
  uses the host's userdata; provide different userdata for independent opens.
- [`fvm_native_extension_create`](FVM_NATIVE_EXTENSION_CREATE.md) creates an
  empty ordinary Object for linked callbacks or a remote-service adapter.
  Attach Functions created with [`fvm_native_lease_create`](../include/flashvm/native_lease.h#L38) as named properties.
  The host/transport owns the context data and individual lease tokens.
- [`fvm_native_extension_publish`](FVM_NATIVE_EXTENSION_PUBLISH.md) explicitly
  publishes an object under a counted name in the owner's namespace.
  It is independent of loading and permits deliberate replacement.
- [`fvm_native_extension_unpublish`](FVM_NATIVE_EXTENSION_UNPUBLISH.md) removes
  only the entry still referring to the expected object. Stale unload logic
  cannot erase a newly published instance. This is separate from lease revocation.

The object and any saved methods are managed VM references. Pin or transfer to
an existing root before the next collection; the namespace roots published
objects. An object does not own its module handle. A local module's host owns
the handle until successful close. Closing atomically revokes all its leases
before freeing state, including methods saved independently of the object.
Destroying the VM owner detaches modules and releases their state; the host
still closes each detached handle. Linked or remote adapters must revoke their
own leases before disposing of their backend/session. Do not retain native
pointers across address spaces; reuse the existing DisVM transport.

## Example: two CAD sessions

Open the same DSO twice, assemble two objects, publish under `CAD` and `OtherCAD`.
In AS3:

```actionscript
import flashvm.Extensions;
var CAD:Object = Extensions.CAD;
var OtherCAD:Object = Extensions.OtherCAD;
var a:String = CAD.box(10, 10, 10);
var b:String = OtherCAD.box(5, 5, 5);
var v:Number = CAD.volume(a);
```

`v` is 1000 cubic model units. `OtherCAD.volume(a)` fails: its native shape table
is a separate state. The same names remain usable in AVM1. C callers use
[`fvm_object_call`](../include/flashvm/value.h#L184) with the instance and method name, and may explicitly install
`CAD` in the AVM1 global namespace. Close one module, then unpublish its name;
the other instance is unaffected. Existing legacy named registrations remain
available for backward-compatible modules, not required for the object path.

Limits: objects are owner-local; no new module package or guest loader is
introduced. Not a security sandbox for native code. Existing AIR `ExtensionContext`
and DisVM calls keep their current contracts; generic proxy publication can reuse
this object layer but does not implement remote discovery/routing or transform
FRE into the local Lua-style ABI. Native extension state release is explicit,
not inferred from GC reachability. If the guest mutates the ordinary namespace,
normal object semantics apply; the host can explicitly replace or remove entries.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:382](../src/core/runtime.hpp#L382) |
| `fvm_native_extension_create` | function | [include/flashvm/native_module.h:207](../include/flashvm/native_module.h#L207) |
| `fvm_native_extension_publish` | function | [include/flashvm/native_module.h:221](../include/flashvm/native_module.h#L221) |
| `fvm_native_extension_unpublish` | function | [include/flashvm/native_module.h:231](../include/flashvm/native_module.h#L231) |
| `fvm_native_lease_create` | function | [include/flashvm/native_lease.h:38](../include/flashvm/native_lease.h#L38) |
| `fvm_native_module_object` | function | [include/flashvm/native_module.h:196](../include/flashvm/native_module.h#L196) |
| `fvm_object_call` | function | [include/flashvm/value.h:184](../include/flashvm/value.h#L184) |
<!-- source-links:end -->
