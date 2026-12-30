# C 1. Call a function from FlashVM

[Русский](native-c-start.ru.md)

Suppose a drawing tool needs to scale a measurement. You already have the calculation in C. Give the VM a function called `scale` so the caller can ask for `scale(6, 7)` without knowing a C address. Start with a tiny program that owns the VM, installs the calculation and checks the result. No SWF or window is needed.

![The host supplies 6 and 7. The callback pushes 42. A return count of 1 selects it.](images/native-c-start.svg)

**Choose a calling convention.** The Lua-inspired part is the way C sees arguments on a temporary stack and reports how many values to return. The values, objects and runtime belong to FlashVM. A Lua binary cannot be loaded here. This approach suits a built-in utility callable by name, including AVM1 ActionCallFunction. Lessons 2–4 cover errors, properties and a versioned API. Lessons 5–6 move the calculation into a library that can be closed while an AS3 Function still exists.

For an AIR extension using ExtensionContext and FREObject, choose the [Flash/Flex C course](fre-c-start.md). For an existing button that accepts a Function, see [C and DisVM](external-functions.md).

## 1. Prepare the host

Use a complete checkout, a C89 compiler, the C++ toolchain for FlashVM, Python 3 and CMake 3.10 or later. These shell commands target Linux. From the repository root, create `native-lab` beside `flashVM`. Save this file as `native-lab/main.c`.

```c
/* Copyright (c) 2026 bhgv
 * EN: Host a C callback. RU: Вызов функции C из хоста.
 */
#include "flashvm/native_api.h"
#include <stdio.h>


/* EN: Multiply two borrowed arguments. Return one result or an error.
 * RU: Умножить два аргумента стека. Вернуть один результат либо ошибку. */
static int scale(FVM_Stack *s)
{
    double x;
    double factor;
    FVM_Result rc;
    if (fvm_stack_size(s) != 2)
    {
        return FVM_INVALID_ARGUMENT;
    }
    rc = fvm_stack_checknumber(s, 1, &x);
    if (rc == FVM_OK)
    {
        rc = fvm_stack_checknumber(s, 2, &factor);
    }
    if (rc == FVM_OK)
    {
        rc = fvm_stack_pushnumber(s, x * factor);
    }
    return rc == FVM_OK ? 1 : rc;
}


/* EN: Bind scale for the life of vm. RU: Связать scale на время жизни vm. */
static FVM_Result install(FVM_Context *vm)
{
    return fvm_stack_register_cfunction(vm, "scale", scale, NULL);
}


/* EN: Verify the call in the owning thread. Return zero on success.
 * RU: Проверить вызов в потоке владельца. При успехе вернуть ноль. */
int main(void)
{
    FVM_Config cfg;
    FVM_Runtime *rt = NULL;
    FVM_Context *vm = NULL;
    FVM_Value args[2];
    FVM_Value result;
    int failed = 1;
    if (fvm_config_init(&cfg) != FVM_OK ||
        fvm_runtime_create(&cfg, &rt) != FVM_OK)
    {
        return 1;
    }
    if (fvm_context_create(rt, &vm) == FVM_OK)
    {
        fvm_value_number(&args[0], 6);
        fvm_value_number(&args[1], 7);
        if (install(vm) == FVM_OK &&
            fvm_call(vm, "scale", 2, args, &result) == FVM_OK &&
            result.type == FVM_VALUE_NUMBER && result.number == 42)
        {
            printf("scale(6, 7) = %.0f\n", result.number);
            failed = 0;
        }
        fvm_context_destroy(vm);
    }
    fvm_runtime_destroy(rt);
    return failed;
}
```

**Read from main upward.** The configuration supplies defaults. The runtime owns the context in which the name will exist. The two calls to `fvm_value_number` produce typed values in an ordinary C array starting at zero. The test short-circuits on failure so it never reads an invalid result. Release the context before the runtime, including on a failed check.

**Read the callback downward.** The final NULL in `install` means no captured object. At entry, slot 1 holds the measurement and slot 2 the multiplier. Check the arity before reading either. Each next step needs the previous step to succeed. The last push places 42 on top. The C return value is the count 1. Returning 42 there would request 42 results.

## 2. Link one executable

Save `native-lab/CMakeLists.txt`. The VM subdirectory supplies the headers and transitive libraries through the `flashvm` target. Compile the lesson as C90 and let the C++ linker resolve the runtime. LESSON lets us switch host files in lesson 6.

```cmake
# Copyright (c) 2026 bhgv
# EN: Build one C lesson. RU: Собрать урок на C.
cmake_minimum_required(VERSION 3.10)
project(NativeLesson C CXX)
set(LESSON main.c CACHE STRING "Host source")
add_subdirectory("${VM_SOURCE}" vm EXCLUDE_FROM_ALL)
add_executable(native-lesson "${LESSON}")
set_target_properties(native-lesson PROPERTIES C_STANDARD 90
    C_EXTENSIONS OFF LINKER_LANGUAGE CXX)
target_link_libraries(native-lesson PRIVATE flashvm)
```

Run from the repository root. The minimal profile selects a headless VM without fonts, image codecs or multimedia. The other switches skip the desktop frontend, required rendering, examples, tests and model libraries. The build directory keeps the source tree separate from generated files.

```sh
mkdir -p native-lab/build
cd native-lab/build
cmake -DVM_SOURCE="$PWD/../../flashVM" -DFVM_BUILD_TESTS=OFF \
 -DFVM_ENABLE_RENDER=OFF -DFVM_BUILD_DESKTOP_FRONTEND=OFF \
 -DFVM_BUILD_EXAMPLES=OFF -DFVM_BUILD_MODELIO=OFF \
 -DFVM_BUILD_STEPCODE=OFF \
 -DFVM_DEFS_FILE="$PWD/../../flashVM/cmake/profiles/minimal-jit.defs" \
 -DLESSON=main.c ..
cmake --build . --target native-lesson
./native-lesson
```

**Checkpoint.** You should see `scale(6, 7) = 42` and exit status 0. If configuration asks for FFmpeg, check the path to minimal-jit.defs in a fresh build directory. If the program exits with 1, check registration and the status of the call separately before inspecting the number. Keep this terminal in `native-lab/build` for lessons 2–4.

[Next · Invalid inputs](native-c-stack.md) · [API · Register a callback](native-c-api-callback.md) · [Stack model](../../flashVM/doc/LUA_STYLE_API.md) · [Complete repository example](../../flashVM/examples/extending/lua_style/main.c) · [Host value API](../../flashVM/include/flashvm/value.h) · [Implementation](../../flashVM/src/capi/stack_c.cpp)
