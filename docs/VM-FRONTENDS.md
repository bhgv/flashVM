# FlashVM build frontends

[Русская версия](VM-FRONTENDS.ru.md) · [Workspace](../README.md)

From the repository root, select the VM frontend with `--frontend`. The default
`--frontend sdl` builds the SDL2 SWF player. Initialize the pinned submodules
once with `git submodule update --init --recursive` before the first SDL build.

```sh
./build-workspace.sh --projects vm
./build-workspace.sh --projects vm --frontend clutter3d --clutter-sdk /absolute/clutter3d-sdk
./build-workspace.sh --projects vm --frontend fb
./build-workspace.sh --projects vm --frontend none
```

| Value | Build product | Requirements |
| --- | --- | --- |
| `sdl` | `flashvm_player` | Bundled SDL2 or the existing `SDL2_DIR` override. |
| `clutter3d` | `flashvm_example_clutter3d`, `flashvm_example_clutter3d_layers` | Prepared Clutter/Cogl fork SDK, supplied via `--clutter-sdk` or `FVM_CLUTTER3D_SDK`. [Prepare the SDK](../flashVM/external/clutter3d/README.md). |
| `fb` | `flashvm_example_linux_fb` | Linux framebuffer and input kernel ABI. [Device setup](../flashVM/examples/frontends/linux_fb/README.md). |
| `none` | `flashvm-console` | Console SWF runner and embedding library. |

Clutter3D demonstrates input and retained MovieClip composition. The framebuffer
demo writes a raster region directly to the configured fbdev display and accepts
one input source. These two alternatives currently package the host demos
alongside `flashvm-console`. The graphical player for arbitrary SWF files is
available through `sdl`. [Clutter3D layer demo](../flashVM/examples/frontends/clutter3d/LAYERS.md)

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
so switching between those modes and SDL leaves all three caches available.
For example `--vm-profiles player` produces `vm-player`, `vm-player-clutter3d` or
`vm-player-fb` under `build/workspace`. Configuration messages can still appear
on a repeat build. Recompilation should follow changed inputs and build flags.
Use `--no-install` to skip copying the resulting local packages.
