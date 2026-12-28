# FlashVM build frontends

[Русская версия](VM-FRONTENDS.ru.md) · [Workspace](../README.md)

## UI ownership and roadmap scope

Widgets, controls, layout and interaction belong to FlashVM and its script
layer. The frontend is a thin platform host for the window/surface, frame
presentation, input/IME and OS/media services. The existing GTK3/Qt5 tutorials
are historical opt-in examples, not active work or R55 acceptance requirements.
Do not add toolkit dependencies; reconsider only after R55 at the user's
explicit request. See the [roadmap](../flashVM/doc/SWF13_3D_ROADMAP.md).

## Build menu

Run `python3 build-menu.py` from the repository root and select **FlashVM**.
Enter accepts **SDL2 with JIT**. The same list offers SDL2 with the interpreter,
both SDL2 variants, console, Clutter3D, Linux framebuffer and SDL3 GPU. In **Clutter3D**,
choose **OpenGL / GLX** (the default) or **OpenGL ES 2 / EGL**. The first
Linux build fetches the pinned Clutter/Cogl sources and builds a compact SDK
with the bundled JSON-GLib.
You can also enter a prepared SDK directory. If `FVM_CLUTTER3D_SDK` is set,
Enter accepts that path. [SDK prerequisites](../flashVM/external/clutter3d/README.md)

After installation the menu lists the available launch options. GLX and GLES2
Clutter3D builds have separate packages and launch entries. The framebuffer
entry asks for the device path and offers evdev, mousedev or display without
input. The console entry accepts the packaged `constant.swf` or your own file.
`python3 build_menu.py` opens the same menu.
With DesktopIDE selected, the build packages its SDL2 window host alongside the
selected graphical demo.

## Commands for automation

Pass `--frontend` to `build-workspace.sh` to choose a host. If the SDL2
submodule is empty, the first build downloads the pinned SDL2 release into the
build cache. Other source dependencies follow their documented setup.
On Linux, the bundled SDL2 build checks the host scanner against the target
Wayland headers. [Wayland SDK and scanner](../external/sdl2/README.md#wayland)

```sh
./build-workspace.sh --projects vm
./build-workspace.sh --projects vm --frontend sdl3-gpu
./build-workspace.sh --projects vm --frontend clutter3d
./build-workspace.sh --projects vm --frontend clutter3d --clutter-renderer gles2
./build-workspace.sh --projects vm --frontend fb
./build-workspace.sh --projects vm --frontend none
```

| Value | Build product | Requirements |
| --- | --- | --- |
| `sdl` | `flashvm_player` | Bundled SDL2 or the existing `SDL2_DIR` override. |
| `sdl3-gpu` | `flashvm_example_sdl3_gpu` | SDL 3.4 with the GPU renderer. On Linux, CMake 3.10+ builds the pinned SDL 3.4.22 sources. `SDL3_DIR` can select an installed static SDK. |
| `clutter3d` | `flashvm_example_clutter3d`, `flashvm_example_clutter3d_layers` | Linux build prerequisites, or a prepared Clutter/Cogl fork SDK via `--clutter-sdk` or `FVM_CLUTTER3D_SDK`. [Prepare the SDK](../flashVM/external/clutter3d/README.md). |
| `fb` | `flashvm_example_linux_fb` | Linux framebuffer and input kernel ABI. [Device setup](../flashVM/examples/frontends/linux_fb/README.md). |
| `none` | `flashvm-console` | Console SWF runner and embedding library. |

Clutter3D demonstrates input and retained MovieClip composition. The framebuffer
demo writes a raster region directly to the configured fbdev display and accepts
one input source. These two alternatives currently package the host demos
alongside `flashvm-console`. The graphical player for arbitrary SWF files is
available through `sdl`. [Clutter3D layer demo](../flashVM/examples/frontends/clutter3d/LAYERS.md)

## SDL3 GPU MovieClip demo

In the build menu, choose **FlashVM → SDL3 GPU**, then select its demo in the
launch menu. Drag the floating panel and scroll over it to resize it. The demo
opens an SDL3 window and uses SDL's GPU-backed 2D renderer to draw textured
triangles with affine transforms and alpha blending. FlashVM continues to
rasterize the local MovieClip images. The program reports the active GPU driver.
`flashvm_example_sdl3_gpu --smoke` checks four initial texture uploads, no additional
uploads after motion, scaling and opacity changes, and reads back a blended pixel.
This package contains the layer demo and console runner.

| System | SDL GPU backend with SDL 3.4 |
| --- | --- |
| Linux, including SteamOS | Vulkan driver |
| Windows | Vulkan or Direct3D 12 (Windows 10+ for D3D12) |
| macOS | Metal on compatible GPUs, macOS 10.14+ |
| Android | Vulkan on compatible devices |
| iOS and tvOS | Metal on real devices, iOS/tvOS 13+ and A9 or newer |
| Xbox One and Xbox Series X/S | Direct3D 12 via the Xbox GDK |
| Nintendo Switch | Vulkan via the separate Nintendo SDK port of SDL |

These are SDL platform capabilities. The FlashVM menu builds a native executable.
Mobile and console packaging require separate platform integration. On Linux
the source build requires development headers for a video backend
([SDL build dependencies](https://wiki.libsdl.org/SDL3/README-linux#build-dependencies)).
The supported driver features and platform minima are in the
[SDL GPU requirements](https://wiki.libsdl.org/SDL3/CategoryGPU#system-requirements).

For framebuffer, set device paths when launching the installed demo. Choose an
authorized Linux console and a node present on that system. `--evdev` opens one
`/dev/input/eventN`. `--mouse` reads the three-byte mousedev stream, usually
`/dev/input/mouse0` or `/dev/input/mice`. `/dev/mouse` can be used if the system
provides that stream there.

```sh
out/flashvm/agg-fb/flashvm_example_linux_fb --fb /dev/fb0 --evdev /dev/input/event3
out/flashvm/agg-fb/flashvm_example_linux_fb --fb /dev/fb0 --mouse /dev/mouse
```

`--vm-profiles` still chooses the raster and VM feature profile. A `NO_GRAPHICS`
profile stays console-only. `--frontend` applies to the FlashVM component.
`--no-player` also disables the optional paired SDL player used by DisVM.

## Repeat builds

Use the same build root, toolchain, configuration and VM profile to reuse object
files. The `clutter3d` and `fb` modes append their name to the VM build directory,
so switching between those modes leaves their caches available. With
`--vm-profiles player`, these include `vm-player`, `vm-player-clutter3d-glx`,
`vm-player-clutter3d-gles2` and `vm-player-fb` under `build/workspace`.
The SDK has its own cache in the build root and is reused until its source
version, patches or build recipe changes. Configuration messages can still appear
on a repeat build. Recompilation should follow changed inputs and build flags.
Use `--no-install` to skip copying the resulting local packages.
