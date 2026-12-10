# Selected Clutter3D library source / Выбранная библиотека Clutter3D

Source: **https://github.com/bhgv/Inferno-OS_Android-Clutter3d**.
Pinned revision: **2a616b264f0045a3ba00ce77aa1930ca905956ea**.
The workspace can build a compact SDK from the pinned fork on Linux. An
explicit prepared SDK is also supported. The upstream library is independent of
the Inferno client. Both source profiles exclude its executable and libraries.

## FlashVM Linux profile / Профиль FlashVM для Linux

In the root `build-menu.py`, choose **FlashVM → Clutter3D**, then **OpenGL / GLX**
or **OpenGL ES 2 / EGL**. The first build fetches the pinned Git object and
exports only the two library trees and upstream license files. Later builds reuse
the SDK under `build/workspace/clutter3d-sdk`. The workspace requires a build
path without whitespace for the managed SDK, following upstream Autotools.
For offline builds from a local Git repository containing the pinned revision,
set `FVM_CLUTTER3D_SOURCE_REPOSITORY`. A prepared SDK can be selected in the same menu.

The [Linux profile patch](patches/linux-flashvm-profile.patch) omits Cally/ATK
accessibility and Cogl file-image decoding (both GdkPixbuf and the stb_image
fallback). FlashVM provides decoded RGBA textures. The build also disables
Cogl's Cairo atlas debugging and skips building Cogl's examples and tests.
Clutter still uses Cairo-GObject, Pango and JSON-GLib for canvas, text and scene
support. The builder compiles [JSON-GLib from the bundled sources](../json-glib/README.md)
and installs its static archive and pkg-config data into the same SDK.
FlashVM's own AGG/Cairo rasterizer supplies the pixels for SWF layers.
Cogl handles transforms, blending, depth testing and shader execution. Mesa
can execute the same GL paths on the CPU. The Linux framebuffer output
copies rasterized pixels and has no GL or independent software 3D renderer.

Build prerequisites are Git, patch, Python 3.6+, CMake 3.10+, a C/C++ toolchain, make, pkg-config, autoconf,
automake, libtool, gettext/autopoint, gtk-doc-tools, autotools-dev, and
development files for GLib/GIO 2.54+ (including `glib-mkenums`), Pango, Cairo-GObject and X11
(including Xext, Xfixes, Xdamage, Xcomposite, Xrandr and Xi). Install OpenGL/GLX
development files for GLX, or EGL/GLES2 for the GLES profile. The package
examples below also list ATK and GdkPixbuf for the full SDK.

В корневом `build-menu.py` выберите **FlashVM → Clutter3D**, затем
**OpenGL / GLX** или **OpenGL ES 2 / EGL**. Первая сборка загружает закреплённую
ревизию из Git и извлекает только исходники двух библиотек и лицензии. SDK
переиспользуется из `build/workspace/clutter3d-sdk`. Для сборки SDK Autotools
требует путь без пробелов. Для сборки без сети укажите репозиторий с нужной
ревизией в `FVM_CLUTTER3D_SOURCE_REPOSITORY`. В этом же меню можно выбрать
готовый SDK.

Из компактного профиля исключены Cally/ATK и декодирование файлов изображений
через GdkPixbuf и stb_image. FlashVM передаёт готовые RGBA-текстуры. Сборка также
отключает отладочную выгрузку атласов Cogl через Cairo и пропускает сборку
примеров и тестов Cogl. Clutter использует Cairo-GObject, Pango и JSON-GLib для
холста, текста и сцен. Сборщик готовит [статическую JSON-GLib из включённых
исходников](../json-glib/README.ru.md) и устанавливает её вместе с данными pkg-config
в тот же SDK. AGG/Cairo в FlashVM растеризует слои SWF. Cogl выполняет
преобразования, смешивание, проверку глубины и шейдеры. Mesa может выполнять
тот же GL-код на CPU. Прямой вывод в Linux framebuffer копирует готовые
пиксели, без GL и отдельного программного 3D-растеризатора.

Для сборки нужны Git, patch, Python 3.6+, CMake 3.10+, инструменты C/C++, make,
pkg-config, autoconf, automake, libtool, gettext/autopoint, gtk-doc-tools,
autotools-dev и пакеты разработки GLib/GIO 2.54+ (включая `glib-mkenums`),
Pango, Cairo-GObject, X11 с перечисленными выше расширениями и
OpenGL/GLX или EGL/GLES2. ATK и GdkPixbuf из списка ниже нужны полному SDK.

## Prepare the full SDK manually / Ручная подготовка полного SDK

Needs Git, patch and Python 3.6+. The exporter copies regular files and
directories and preserves executable bits. The explicit local Git repository
can be a no-checkout partial clone; the exporter reads only the
pinned library/glue paths and root license files. It refuses a nonempty output.

```sh
git clone --filter=blob:none --no-checkout https://github.com/bhgv/Inferno-OS_Android-Clutter3d.git /absolute/clutter3d-git
python3 external/clutter3d/prepare_sources.py --repository /absolute/clutter3d-git --output /absolute/clutter3d-src
```

Exported: sources/clutter-android, sources/cogl-android,
sources/glib-android, fake-android-application and root COPYING/LICENSE.
Nothing under inferno-os is extracted. The SDK manifest records repository,
revision, exported/excluded paths and applied patch SHA-256. Prepared sources
remain LGPL/upstream licensed as stated by their own COPYING; preparation does
not relabel third-party code as FlashVM MIT or modify the source Git repository.

Русский: выполняется экспорт именно библиотечных исходников вашего Git,
а не подмена системной версией. Клиент исключён физически из дерева SDK.
Выходной каталог должен быть новым/пустым. Manifest хранит revision и hash
патча; Git-оригинал не переписывается. Лицензии сохраняются.

## Full Linux SDK build / Сборка полного SDK под Linux

Provide a native C/C++ toolchain, make, pkg-config, autoconf, automake ≥1.11,
libtool, gettext/autopoint, gtk-doc-tools, autotools-dev, CMake 3.10+ and SDKs for
GLib/GObject/GIO 2.54+, Pango/PangoFT2, Cairo, ATK, GdkPixbuf, Fontconfig/FreeType,
X11/Xext/Xfixes/Xdamage/Xcomposite/Xrandr/Xi and OpenGL/GLX. On Ubuntu/Debian,
packages include build-essential, autoconf, automake, libtool, gettext,
autopoint, gtk-doc-tools, autotools-dev, pkg-config, libglib2.0-dev,
libpango1.0-dev, libcairo2-dev, libatk1.0-dev,
libgdk-pixbuf-2.0-dev, libgl-dev, libx11-dev, libxext-dev, libxfixes-dev,
libxdamage-dev, libxcomposite-dev, libxrandr-dev and libxi-dev. Use your
distribution's matching versions; no dependency is fetched implicitly by CMake.
For a private SDK export its pkg-config/include/library paths explicitly.

```sh
sh external/clutter3d/build_linux.sh /absolute/clutter3d-src /absolute/clutter3d-sdk 4
cmake -S . -B build-clutter -DFVM_BUILD_EXAMPLES=ON -DFVM_EXAMPLE_CLUTTER3D=ON -DFVM_CLUTTER3D_SDK=/absolute/clutter3d-sdk
cmake --build build-clutter --target flashvm_example_clutter3d
./build-clutter/examples/frontends/flashvm_example_clutter3d --smoke
```

The script builds **fork Cogl, fork Clutter and bundled JSON-GLib statically**,
using these SDK copies to link the demos. Host libraries such as GLib and GIO
use their ordinary pkg-config link flags. If the host's shared GIO uses
libmount or libselinux, the system loader resolves those runtime dependencies.
The default is a Linux
X11/OpenGL/GLX profile; v0.601 also adds the separate EGL/GLES2 profile below.
Neither is a certified static-all-dependencies release or Android build. Failure aborts immediately; only a successful pair gets the
SDK provenance marker accepted by the example's default CMake route.

Демо связывается со статическими Cogl, Clutter и JSON-GLib из SDK. Для системных
GLib и GIO используются обычные флаги pkg-config. Если системная динамическая
GIO использует libmount или libselinux, их загружает системный загрузчик.

For an explicitly auxiliary system-SDK compatibility test only, set
FVM_CLUTTER3D_SYSTEM_TEST_SDK=ON without FVM_CLUTTER3D_SDK. It is OFF by default.
Do not present that run as the selected fork or silently mix its SDK files.
Use a fresh CMake build directory when switching providers.

## Compatibility fixes / Исправления

[linux-android-config.patch](patches/linux-android-config.patch) changes only
upstream configure.ac for this Linux/Android SDK profile:

1. Initialize AC_PROG_CXX before LT_INIT on **all** platforms. Optional Android
   C++ sources make Automake choose CXXLINK even for Linux. Previously C++
   libtool initialization ran only in the Android branch; on Linux the CXX
   archive command could be empty, returning success without producing a library.
2. Stop unconditionally generating clutter/config.h.win32 from its **missing**
   input template. It is unused by Linux/Android, yet blocked modern autoreconf.
   This narrowed SDK profile does not supply or claim a Windows Clutter build;
   a future Windows SDK must restore its actual template explicitly.

The existing Android AC_PROG_CXX invocation is harmless after unconditional
initialization. Upstream source/API/ownership rules and copyright notices are
preserved. Modern gettext/automake regeneration changes are build output and
are not included in this patch.

Русский: исправлены безусловная настройка C++-тега libtool и ненужная генерация
отсутствующего Win32-шаблона. Профиль предназначен для Linux/Android; это не
исправление Windows-порта. Исходники и зависимости библиотеки принадлежат
отдельному SDK, не соседнему inferno-os.

### Subpixel actor fix (v0.601)

[actor-subpixel.patch](patches/actor-subpixel.patch) preserves floating-point
stage input and allocation dimensions in clutter_actor_transform_stage_point.
The fork previously cast both to integers before evaluating its inverse
homography. Under a Y-rotated actor, projected local point (40,25) returned
world (79.0787,48.4229) instead of (80,50). The patch removes those truncations;
the fixture also checks fractional allocations and a real 25-degree 3D rotation.
It changes no public ABI or ownership. Both patch hashes are recorded in the
prepared source manifest; CMake requires the actor-fix hash so it cannot silently
use an old SDK with the known loss. Re-export/rebuild a pre-v0.601 SDK.

Русский: исправлены потери дробной части координат события и размеров actor в
обратной гомографии. Поворот вокруг Y делал ошибку заметной. Патч не меняет ABI;
проверка SDK требует hash исправления. Старый SDK нужно подготовить заново.

## Android / GLES

The export retains the fork's clutter/android backend, its native glue,
Cogl Android winsys and glib-android sources. An Android SDK must cross-build
the required GLib-Android/dependencies for the exact NDK ABI/API, configure Cogl
for EGL/GLES and Clutter with --enable-android-backend (disable desktop X11),
and link the application's actual native_app_glue/Android/log/EGL/GLES
libraries. The Linux script deliberately does not invent an Android toolchain
or reuse desktop libraries in an APK. Follow the fork's Android build options
and integrate with the shell-owned application ready/surface lifecycle as in
[the tutorial](../../examples/frontends/clutter3d/README.md#android-shell-integration--подключение-к-android-оболочке).
No client library from inferno-os is part of that integration. Native Android
build/run, context-loss recovery and phone/GLES acceptance remain open.

## Executed validation (v0.600)

A clean pinned export, including the patch above, built both Cogl 1.14.1 and
Clutter 1.14.1 static archives with GCC 13 on Linux x64. The C89 example linked
those archives, without a dynamic libclutter/libcogl dependency. Under Xvfb/Mesa
software GLX, its real SDK fixture checked RGBA texture readback, first-contact
selection/cancellation, native deactivation and projected actor coordinates;
normal and touch-only smoke runs each completed 120 uploads. The host/VM fixture
also passed ASan/UBSan (SDK uninstrumented, leak detection disabled). The system
Clutter 1.26 compatibility run was separate auxiliary evidence. No actual Android,
EGL/GLES backend, physical GPU or full static-dependency release is claimed.

## Linux EGL/GLES2 profile (v0.601)

Use a **separate newly prepared source directory and SDK prefix** for a different
renderer: Autotools does not track every compiler-option change in old objects.
Provide EGL and GLESv2 development headers/libraries in addition to the Linux
dependencies above (Ubuntu/Debian examples: libegl-dev and libgles-dev).

```sh
python3 external/clutter3d/prepare_sources.py --repository /absolute/clutter3d-git --output /absolute/clutter3d-src-gles2
sh external/clutter3d/build_linux.sh /absolute/clutter3d-src-gles2 /absolute/clutter3d-sdk-gles2 4 gles2
cmake -S . -B build-clutter-gles2 -DFVM_EXAMPLE_CLUTTER3D=ON -DFVM_CLUTTER3D_SDK=/absolute/clutter3d-sdk-gles2
cmake --build build-clutter-gles2 --target flashvm_example_clutter3d flashvm_example_clutter3d_input
COGL_RENDERER=egl_xlib COGL_DRIVER=gles2 CLUTTER_BACKEND=x11 ./build-clutter-gles2/examples/frontends/flashvm_example_clutter3d --smoke --touch-only
```

The fourth script argument chooses glx (default) or gles2. The latter disables
desktop GL/GLX, enables the fork's Xlib-EGL winsys and GLES2 driver, and disables
the unrelated public Cogl-GLES2 frontend library. The script refuses source/prefix renderer mismatches to prevent stale object reuse.
A build marker records which
Linux renderer was installed. Runtime selection is explicit; no substitution
with a system Clutter provider or silent GLX fallback is intended.

Русский: для GLES2 используйте новый исходный каталог и отдельный SDK prefix,
чтобы не смешивать старые Autotools-объекты. Четвёртый аргумент выбирает glx или
gles2; для второго нужны EGL/GLESv2 SDK. Это Linux X11/EGL/GLES2, не Android: ABI,
ANativeWindow и жизненный цикл Activity по-прежнему проверяются отдельно.

### Executed GLES2 validation

Both selected-fork static SDKs rebuilt with actor-subpixel.patch. The actual
C89 regression passed under GLX and under explicit COGL_RENDERER=egl_xlib,
COGL_DRIVER=gles2 on Linux Xvfb/Mesa. It reads RGBA back from the Cogl texture
and inverts a real 25-degree Y rotation with fractional allocation. The GLES2
SDK has desktop GL/GLX disabled; its touch-only smoke completed 120 uploads.
The GLX host/VM regression also passed ASan/UBSan with the uninstrumented SDK
and leak detection disabled. Renderer-mismatch rejection was exercised before
rebuilding/overwriting an SDK. This remains software Linux validation, not
Android or physical GPU acceptance.
