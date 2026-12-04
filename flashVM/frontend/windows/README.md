# Windows desktop launcher / Запуск в Windows

Source / Исходник: [main.c](main.c). Win32 `GetCommandLineW` and
`CommandLineToArgvW` retain Unicode filenames; `WideCharToMultiByte` converts each
argument to UTF-8 before shared parsing. Partial allocations and the native argv
array are released on every path. SDL's file adapter opens those UTF-8 paths.
This is a console executable with a real resizable SDL window, not a file association.

Install a Windows C/C++ toolchain and CMake and initialize the [bundled sources](../../../external/README.md).
Configure from `flashVM`:

```powershell
cmake -S . -B build-desktop -DFVM_BUILD_DESKTOP_FRONTEND=ON
cmake --build build-desktop --config Release --target flashvm_player
.\build-desktop\frontend\Release\flashvm_player.exe --help
.\build-desktop\frontend\Release\flashvm_player.exe --jit --speed 150% "C:\Movies\movie.swf"
```

SDL2 links statically by default. Set `SDL2_DIR` to opt into an existing SDK.
Visual Studio places the executable under Release or Debug. Single-config
generators place it directly in frontend.

По умолчанию SDL2 линкуется статически. Для сборки нужны Windows toolchain и
CMake. [Руководство](../../doc/DESKTOP_FRONTEND.ru.md).
