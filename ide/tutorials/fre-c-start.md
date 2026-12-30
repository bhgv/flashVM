# 1. From AIR to a C callback

[Русский](fre-c-start.ru.md) · [API](fre-c-api-context.md)

![An AIR call and a FlashVM host reach the same C operation through different entry points](images/fre-c-start.svg)

A Flex dashboard needs a counter per window. If the first window adds 7 and then 5, it should show 12. The second window must still start at zero. In the first six lessons you will inspect an AIR descriptor, implement the counter in C, receive a status and disconnect a retained Function. Lessons 3–6 form one complete program. In [lesson 7](fre-c-bytes.md) you edit a ByteArray from C. In [lesson 8](fre-c-bitmap.md) you edit a BitmapData raster from C. In [lesson 9](fre-c-array.md) append an element to Array or Vector.

## Which part belongs to AIR?

Flash and Flex authors write ActionScript. In an AIR application an ActionScript wrapper can create an [ExtensionContext](https://airsdk.dev/reference/actionscript/3.0/flash/external/ExtensionContext.html) by extension ID, call a named function and dispose the context. The [.ane package](https://airsdk.dev/docs/building/using-native-extensions) carries the descriptor, the script library and platform files. A plain SWF playing in Flash Player cannot install that package.

Here is the calling convention on AIR for an already installed extension implementing our contract. A failed operation returns null. Always release the context, even when a call throws.

```actionscript
import flash.external.ExtensionContext;

var c:ExtensionContext =
    ExtensionContext.createExtensionContext("org.flashvm.meter", null);
if (c != null) {
    try {
        trace(c.call("add", 7));
        trace(c.call("add", 5));
    } finally {
        c.dispose();
    }
}
```

## What runs in FlashVM?

FlashVM's [FRE adapter](../../flashVM/doc/FRE_ADAPTER.md) supports a subset of the native source interface. A trusted C host supplies a function pointer, creates a context and borrows a Function by name. That same Function can go to an [AS3 button](external-functions.md). The adapter neither binds the AIR class automatically nor loads arbitrary ANE binaries. The IDE's Run Movie command alone will not run this lab.

For a new module built directly around FlashVM's Lua-like C interface, start with [native C extensions](native-c-start.md). Here we use FRE because we want to reuse the shape of an AIR callback.

## First run

With CMake, C and C++ compilers and a POSIX shell, start at the repository root. This builds the supplied [C example](../../flashVM/tests/fre_example.c) in a sibling directory. The profile keeps optional media dependencies out of the lab.

```sh
ROOT="$PWD"
mkdir -p ../fre-lab
cd ../fre-lab
cmake -DFVM_DEFS_FILE="$ROOT/flashVM/cmake/profiles/minimal-jit.defs" \
  -DFVM_BUILD_TESTS=ON -DFVM_BUILD_EXAMPLES=OFF -DFVM_BUILD_STEPCODE=OFF \
  -DFVM_BUILD_MODELIO=OFF -DFVM_BUILD_DESKTOP_FRONTEND=OFF "$ROOT/flashVM"
cmake --build . --target flashvm_tests_fre_example
./flashvm_tests_fre_example
```

Look for `count(10, 20) = 2` and `Revoked count returned FVM_NOT_FOUND.` This example counts arguments. Our own method will remember their sum across calls. Keep this build directory for the [package exercise](fre-c-package.md).

[Next](fre-c-package.md)
