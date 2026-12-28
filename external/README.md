# Bundled dependencies / Встроенные зависимости

Optional graphics source group / Необязательная графическая группа: [EN](graphics/README.md) · [RU](graphics/README.ru.md). No default GPU dependency.

Native STEP exchange (on by default in FlashVM) / Нативный обмен STEP (в FlashVM по умолчанию включён): [EN](stepcode/README.md) · [RU](stepcode/README.ru.md). Included source, no CAD kernel or GPU dependency.

Obtain the pinned source trees once from the repository root to configure and
build offline. If the SDL2, libarchive or libgit2 submodule is empty, the build
can download and verify its pinned source archive in the build cache. If CMake 3.10
was built without HTTPS, its resolver optionally retries via an installed system
`curl` (HTTPS only, certificate verification and the same pinned SHA-256). A
verified cached archive or initialized submodule needs neither downloader.

```sh
git submodule update --init --recursive
mkdir -p build-player
(cd build-player && cmake ../flashVM -DCMAKE_BUILD_TYPE=Release \
  -DFVM_BUILD_DESKTOP_FRONTEND=ON -DFVM_ENABLE_SDL_AUDIO=ON -DFVM_PLAYER_HTTP=ON)
cmake --build build-player --config Release --target flashvm_player
```

Add the CMake toolchain arguments for the target to either build below. The
bundled player HTTP(S)/RTMP profiles use the CMake 3.10 baseline and the native or cross SDK.
[Network build and tests (EN)](NETWORK_BUILD.md) · [RU](NETWORK_BUILD.ru.md).
The DisVM runtime and standalone volume libraries build with CMake 3.10+.
Source-built `MEDIA` uses CMake 3.10+, a POSIX shell and GNU Make. The GitHub workflow builds the
player and volume libraries for Linux, Windows, macOS and Android arm64.

| Sources | Profile |
| --- | --- |
| [SQLite 3.50.4](sqlite/PROVENANCE.json) | Static amalgamation shared by FlashVM and DisVM |
| [SDL2 2.32.10](sdl2/upstream) | Desktop audio and window host. Android packages the in-tree shared SDL2 with its Java activity |
| [libcurl 8.23.0](curl/upstream) | HTTP(S). Windows uses Schannel, macOS uses the system trust store, Linux and Android use AWS-LC for TLS |
| [AWS-LC 1.73.0](aws-lc/upstream) | TLS for curl where selected, native socket HTTPS and Linux RTMPS |
| [librtmp](librtmp/upstream) | Linux persistent RTMP sessions. The host supplies verified RTMPS |
| [libarchive 3.8.11](libarchive/upstream) | DisVM ZIP, TAR, gzip and ISO9660 drivers |
| [libgit2 1.9.7](libgit2/upstream) | DisVM local Git object database, including packed objects |
| [FFmpeg 6.1.6](ffmpeg/upstream) | Default `MEDIA` profile, [configure and cross-build instructions](../flashVM/external/ffmpeg/README.md) |

Build the volume libraries independently from the repository root:

```sh
mkdir -p build-volumes
(cd build-volumes && cmake ../external -DCMAKE_BUILD_TYPE=Release)
cmake --build build-volumes --config Release
```

The DisVM runtime that consumes
them currently targets Linux64. The libraries use the same source-built zlib
as the [FlashVM core dependencies](../flashVM/external/README.md).

The commit records each submodule revision. Upstream license files come with
the checkout. A GitHub source ZIP contains the pins but omits their source
trees. The build does not use a system SDL2 by default. An explicit `SDL2_DIR`
still selects an existing SDK. The legacy `FVM_PLAYER_RTMP_LOOPBACK` loader
requires a libcurl SDK exposing RTMP. The bundled Linux RTMP and RTMPS profiles
use `FVM_PLAYER_RTMP_SESSIONS` instead.

Для сборки без сети сначала выполните `git submodule update --init --recursive` из корня.
Если подмодуль SDL2, libarchive или libgit2 пуст, сборка может загрузить
закреплённый архив исходников и проверить его в каталоге сборки. Если CMake 3.10
собран без HTTPS, резолвер может повторить запрос через уже установленный
`curl` (только HTTPS, проверка сертификата и тот же SHA-256). Проверенный кэш
или заполненный подмодуль не требуют загрузчиков. Для Linux, Windows и macOS
нужен целевой C/C++ toolchain. Для Android добавьте
`-DCMAKE_TOOLCHAIN_FILE="$NDK/build/cmake/android.toolchain.cmake"`,
`-DANDROID_ABI=arm64-v8a` и `-DANDROID_PLATFORM=android-23`.
[Сборка APK](../flashVM/frontend/android/README.md).

Сетевые профили HTTP(S)/RTMP/RTMPS также используют CMake 3.10.
[Сборка и проверка сети](NETWORK_BUILD.ru.md).
Библиотеки для томов и рантайм DisVM собираются на CMake 3.10+. Для отдельной
сборки библиотек используйте команды выше с тем же целевым toolchain.
Сам рантайм DisVM использует их в Linux64. Для оконных
и звуковых бэкендов SDL под Linux нужны заголовки соответствующей подсистемы.
Опциональные адаптеры прямого ALSA и распознавания Vosk по-прежнему используют
свои SDK. Они включаются отдельно.
