# Tutorial: one AS3 button, two interchangeable native handlers

[Русский](README.ru.md) · [Native ABI](../../../doc/NATIVE_API.md) · [DisVM calls](../../../doc/STYX_RPC_LIVE_DIS.md)

## 1. Why pass a Function?

Build the user interface once. A host may select a local C library when
the operation needs direct access, or a DisVM module when the operation
belongs to another process. The button accepts an ordinary AS3 Function
rather than the library's name, module path or network address. For example,
the same Save button might call a local host implementation or a remote
service backed by DisVM/VFS. Passing the handler does not give the movie
permission to load arbitrary native code.

This small example performs arithmetic instead of I/O. Both providers
receive the integer 41, and produce different results so the switch is visible.

| Provider | Operation | Result |
| --- | --- | --- |
| Local C library | plus100(41) | 141 |
| DisVM, Limbo | next(41) | 42 |
| Disconnected | No provider invoked | Previous result |

## 2. Write the UI once

Open [LeaseButtonMovie.as](LeaseButtonMovie.as). This is a real source-built
SWF document class, with a rectangular Sprite and a click listener. The
essential application logic is:

```as3
private var handler:Function;
private var last:int;

public function setHandler(action:Function):void {
    this.handler = action;
}
public function press():int {
    var invokeHandler:Function = this.handler;
    if (invokeHandler != null) {
        this.last = int(invokeHandler(41));
    }
    return this.last;
}
```

The complete class paints gray when disconnected, blue when assigned, green
after a successful call, and subscribes the same press method to click.
It registers setHandler, press and lastResult via ExternalInterface.addCallback.
The host explicitly authorizes only those three names; this is FlashVM's
in-process host bridge, not a way to send a Function pointer to a browser
or over the network.

## 3. Implement a local C provider

[Native module source](module.c) defines one export, plus100, and the
public descriptor flashvm_native_module_v1. The callback validates that it
receives exactly one number. It returns the number plus 100 using the
negotiated v3 table; there is no link-time dependency on FlashVM in the DSO.

The host first opens the trusted, absolute shared-library path with
[fvm_native_module_open](../../../include/flashvm/native_module.h#L136).
Then it uses [fvm_native_module_function](../../../doc/FVM_NATIVE_MODULE_FUNCTION.md)
to obtain the export at index zero as a private Function object rather than
installing an AS global. This simplified fragment assumes the module is
already open in ctx; check each status before continuing in real code.

```c
FVM_Object *local = NULL;
FVM_Value argument, result;
fvm_native_module_function(module, 0, NULL, &local);
fvm_gc_pin(ctx, local);
fvm_value_undefined(&argument);
argument.type = FVM_VALUE_OBJECT;
argument.object = local;
fvm_avm1_external_invoke(ctx, "setHandler", 1, &argument, &result);
```

The complete, checked host code is [lesson.c](lesson.c). Setting the Function
in a live movie makes it reachable from script; the host additionally pins
its saved copy so it survives collection even after the UI changes handlers.

## 4. Switch to a DisVM provider

The [dedicated tutorial module LeaseButtonProvider.b](LeaseButtonProvider.b)
belongs to this example, not the general test fixture. Its module declaration
defines a single export next: fn(n: int): int. The function knows nothing
about the UI or FlashVM; it returns an integer or raises a Limbo exception
on zero. The module has no init and is a Dis library, not a standalone command.

```limbo
next(n: int): int
{
    if (n == 0) {
        raise "zero rejected by Dis";
    }
    return n + 1;
}
```


The driver compiles LeaseButtonProvider.b to button-provider.dis in a
temporary directory and publishes only next using
`--export button-provider.dis button-provider.dis next` on the existing
[DisVM library provider](../../../../disVM/runtime/TERMINAL-LAUNCH-CLI.md).
The host verifies the declaration at mounted/button-provider.dis; the
ordinary limbo.dis fixture remains separate for other checks.
Open the source from **Help → Tutorials → External functions →
One AS3 button: C and DisVM**. Build and run the paired example with the
commands below, not the ordinary Run Movie command.

The host has an existing host-authorized Styx session and
a module declaration. The tutorial does not set up network authentication.
It uses [fvm_styxrpc_module_load](../../../include/flashvm/styxrpc_module.h#L79)
to obtain a checked proxy for that session. Then obtain the Function and
its revocation token using
[fvm_styxrpc_module_lease](../../../doc/FVM_STYXRPC_MODULE_LEASE.md).
For a live proxy in ctx, the key operation is:

```c
FVM_Object *remote = NULL;
FVM_NativeLease lease = 0;
fvm_styxrpc_module_lease(ctx, proxy.object, "next", &remote, &lease);
fvm_gc_pin(ctx, remote);
argument.object = remote;
fvm_avm1_external_invoke(ctx, "setHandler", 1, &argument, &result);
```

The SWF is unchanged and the same button instance now invokes next. The
Function is local to ctx, while its implementation sends a typed request
through the existing StyxRPC session. No context or function pointer is
sent on the wire. The local C call is immediate; the remote call is
synchronous with the session's configured deadline and can wait. For slow
I/O, use a worker and channels or an asynchronous host operation; do not
block a UI event loop on an unbounded operation.

## 5. Disconnect and clean up safely

Do this on the owning VM thread, outside collection and teardown. Before
retiring a provider, switch the UI to a different Function or pass an
[FVM_VALUE_NULL](../../../include/flashvm/value.h#L17) through setHandler. Close the local library with
[fvm_native_module_close](../../../include/flashvm/native_module.h#L252), or
unload the remote proxy with
[fvm_styxrpc_module_unload](../../../doc/FVM_STYXRPC_MODULE_UNLOAD.md).
The latter revokes its Function bindings; a single remote binding can also
be revoked using [fvm_native_lease_revoke](../../../include/flashvm/native_lease.h#L48).

A saved, still-rooted Function is no longer callable after revocation.
The test calls it through [fvm_function_invoke](../../../include/flashvm/function.h#L79) and checks [FVM_NOT_FOUND](../../../include/flashvm/flashvm.h#L49),
not a call into unloaded C code or a new RPC request. That status is the
host ABI contract, not an AS3 exception-handling guarantee. Clearing the
button before unload is the normal UI behavior. Unpin the host's saved
copies, release the proxy, destroy the context and close the borrowed
session only after all users finish. The trusted library itself is not
sandboxed by the ABI.

## 6. Build and run

Tested on Linux x64; CMake 3.10, C/C++ toolchain, Python 3 and the repository
sources. Starting from the repository root:

```sh
ROOT="$PWD"
mkdir -p build/native-as3 build/lesson
(cd build/native-as3 && cmake -DCMAKE_BUILD_TYPE=Release "$ROOT/tools/native-as3" &&
 cmake --build . --target native-as3-movie)
(cd build/lesson && cmake -DFVM_BUILD_TESTS=ON -DFVM_ENABLE_STYXRPC=ON \
 -DFVM_NATIVE_AS3_COMPILER="$ROOT/build/native-as3/native-as3-movie" \
 -DFVM_BUILD_DESKTOP_FRONTEND=OFF -DFVM_ENABLE_RENDER=OFF \
 -DFVM_BUILD_MODELIO=OFF -DFVM_BUILD_STEPCODE=OFF -DFVM_BUILD_EXAMPLES=OFF "$ROOT/flashVM" &&
 cmake --build . --target flashvm_lease_button_demo &&
 ctest -R '^flashvm_lease_button_demo$' -V)
```

The test builds the AS3 source into LeaseButtonMovie.swf and the C source
into a shared library, both in the build directory. It dispatches actual
pointer move/down/up events inside the rectangle at (25,30), without a
window or GTK/Qt. It prints 141, revokes the saved local handler, then
prints 141 again after the disconnected click. It runs the interpreter and
the native JIT wherever available, checking actual execution counters.

To test both providers, build the existing native DisVM SDK and runtime
(the native SDK build requires its own normal platform prerequisites).

```sh
mkdir -p build/native-sdk build/disvm
(cd build/native-sdk && cmake -DINFERNO_HOST_SUPPORT="$ROOT/tools/limbo-bootstrap" \
 -DINFERNO_VFS_SUPPORT="$ROOT" "$ROOT/disVM/native" &&
 cmake --build . --target terminal-ordered-files)
(cd build/disvm && cmake -DDVM_RUNTIME_TESTS=OFF \
 -DDVM_TERMINAL_LAUNCH_SDK="$ROOT/build/native-sdk" "$ROOT/disVM/runtime" &&
 cmake --build . --target disvm && cmake --build . --target limbo-bootstrap)
cmake --build build/lesson --target flashvm_tests_styxrpc_host

python3 lib/styxrpc/tests/flashvm/run.py \
 --runtime "$ROOT/build/disvm/disvm" \
 --limbo "$ROOT/build/disvm/bootstrap/limbo-bootstrap" \
 --source "$ROOT/disVM" \
 --flash-host "$ROOT/build/lesson/flashvm_tests_styxrpc_host" \
 --direction flash-to-dis --module-load
```

Repeat the last command with --tcp for TCP loopback, and with --jit for
the enclosing host scenario's native JIT. The shared lesson itself checks
both execution modes. Look for:

```text
button result = 141
Dis provider rejected zero
saved local handler revoked
button result = 42
saved remote handler revoked
button result = 42
lease button mode=1 PASS
```

For an edited copy saved from the Limbo editor, add
`--button-provider /absolute/path/LeaseButtonProvider.b`. The default is
the repository source; the check expects the original next contract and
42 for input 41. The project's own Limbo compiler (own-limbo/limbo_dis
from the DisVM build) can be supplied to --limbo instead of the temporary
limbo-bootstrap; this route was also tested.

Mode 2 is native JIT. There are also other integration-test messages.
The headless executable is a host example, not a standalone SWF intended to
supply its own native providers. A UI frontend can reuse these public host
calls and its own window/pointer dispatch. This tutorial does not constitute
physical two-host, Android, Windows or ANE/FRE acceptance.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_external_invoke` | function | [include/flashvm/avm1_external.h:44](../../../include/flashvm/avm1_external.h#L44) |
| `fvm_function_invoke` | function | [include/flashvm/function.h:79](../../../include/flashvm/function.h#L79) |
| `fvm_gc_pin` | function | [include/flashvm/gc.h:60](../../../include/flashvm/gc.h#L60) |
| `fvm_native_lease_revoke` | function | [include/flashvm/native_lease.h:48](../../../include/flashvm/native_lease.h#L48) |
| `fvm_native_module_close` | function | [include/flashvm/native_module.h:252](../../../include/flashvm/native_module.h#L252) |
| `fvm_native_module_function` | function | [include/flashvm/native_module.h:175](../../../include/flashvm/native_module.h#L175) |
| `fvm_native_module_open` | function | [include/flashvm/native_module.h:136](../../../include/flashvm/native_module.h#L136) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../../../include/flashvm/flashvm.h#L49) |
| `FVM_Object` | struct | [src/core/runtime.hpp:235](../../../src/core/runtime.hpp#L235) |
| `fvm_styxrpc_module_lease` | function | [include/flashvm/styxrpc_module.h:90](../../../include/flashvm/styxrpc_module.h#L90) |
| `fvm_styxrpc_module_load` | function | [include/flashvm/styxrpc_module.h:79](../../../include/flashvm/styxrpc_module.h#L79) |
| `fvm_styxrpc_module_unload` | function | [include/flashvm/styxrpc_module.h:100](../../../include/flashvm/styxrpc_module.h#L100) |
| `FVM_Value` | struct | [include/flashvm/value.h:26](../../../include/flashvm/value.h#L26) |
| `FVM_VALUE_NULL` | enum constant | [include/flashvm/value.h:17](../../../include/flashvm/value.h#L17) |
| `FVM_VALUE_OBJECT` | enum constant | [include/flashvm/value.h:21](../../../include/flashvm/value.h#L21) |
| `fvm_value_undefined` | function | [include/flashvm/value.h:46](../../../include/flashvm/value.h#L46) |
<!-- source-links:end -->
