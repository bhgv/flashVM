# One AS3 button: C and DisVM

![One Function, two providers](images/external-functions.svg)

A graphical button should not have to know whether a file operation, calculation or network request is implemented in C or Limbo. FlashVM can give its AS3 handler an ordinary Function object backed by either a trusted local C module or a checked DisVM module proxy. The host can replace that object without rebuilding the SWF.

## 1. Prepare the user interface

Open [LeaseButtonMovie.as](../../flashVM/examples/embedding/lease_button/LeaseButtonMovie.as). The Sprite draws a button, subscribes to clicks, and accepts a Function through setHandler. It calls that function with 41 and stores the result. It is gray when disconnected, blue when a handler is assigned and green after a successful call.

## 2. Supply a function from C

The host loads the trusted library built from [module.c](../../flashVM/examples/embedding/lease_button/module.c). It uses fvm_native_module_function to get the first export, pins it until the saved host reference is released, and calls the authorized AS3 setHandler with that Function. The local export adds 100, so the button returns 141.

## 3. Supply a function from DisVM

Open [LeaseButtonProvider.b](../../flashVM/examples/embedding/lease_button/LeaseButtonProvider.b) in the Limbo editor. The complete library source declares the signature and its implementation:

```limbo
implement LeaseButtonProvider;

LeaseButtonProvider: module {
    next: fn(n: int): int;
};

next(n: int): int
{
    if (n == 0) {
        raise "zero rejected by Dis";
    }
    return n + 1;
}
```

Compile this source to button-provider.dis. It is a library, not a standalone program with init. The paired test driver compiles it, starts the real DisVM service, and publishes only next. FlashVM checks the mounted interface mounted/button-provider.dis and gets a private Function using fvm_styxrpc_module_lease. The same setHandler now receives this Function. The same button returns 42; the UI has no direct access to either C addresses or a remote pointer.

Passing zero produces a remote error; the host checks and clears the exception before the next click. A remote call waits for its response subject to the configured session deadline. Use worker channels for slow operations.

## 4. Disconnect

The host clears or replaces the handler before unloading the provider. The test verifies that retained old Function references return FVM_NOT_FOUND through the C ABI, rather than entering unloaded machine code or sending a new request to DisVM. The disconnected button retains its last successful result.

## 5. Build and verify

The [complete tutorial](../../flashVM/examples/embedding/lease_button/README.md) contains the CMake 3.10 commands for the host, native AS3 compiler, Limbo compiler and DisVM runtime. It includes the [checked C host](../../flashVM/examples/embedding/lease_button/lesson.c), the exact build paths and expected results. Run the paired driver with --direction flash-to-dis --module-load; optionally use --tcp and --jit. To test an edited copy from the editor, add --button-provider with the saved .b path. The lesson verifies the actual pointer events, remote rejection of zero, successful result 42 after recovery, and both interpreter and native JIT.

The AS3 and Limbo links above lead to source previews with **Open in editor**. This lesson needs a trusted C host and a separate DisVM process; ordinary Run Movie in the IDE is not a substitute for the paired host setup. C source is accessible from the full tutorial; the IDE's AS/Limbo editor does not build the C shared library.

[Russian version](external-functions.ru.md)

For your own module, continue with [C and the FlashVM stack](native-c-start.md). For an existing AIR extension, open [ANE and FRE](fre-c-start.md).
