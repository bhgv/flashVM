# Graphics provider choices: Clutter3D, Cogl and Stage3D

[Русский](GRAPHICS_BACKEND_CHOICES.ru.md) · [Device ABI](GRAPHICS_DEVICE.md) ·
[Roadmap R12–R18](SWF13_3D_ROADMAP.md) ·
[Clutter3D frontend](../examples/frontends/clutter3d/README.md)

## Proposed boundaries (not implemented GPU support)

Keep the existing renderer behind a C89/C++98 callable graphics-device seam.
Native Context3D and untrusted guest data use that seam, not GL/Vulkan handles.
Keep the CPU provider as the portable oracle; choose a provider only after
probing capabilities and completing actual context/device creation.

The user's [Clutter3D fork](https://github.com/bhgv/Inferno-OS_Android-Clutter3d)
contains Cogl with GL, GL3, GLES1 and GLES2 driver choices in
[cogl-renderer.h](https://github.com/bhgv/Inferno-OS_Android-Clutter3d/blob/2322da779e869cd8c0fa5832daefa27f9eb8b5af/sources/cogl-android/cogl/cogl-renderer.h).
It does not expose a native Vulkan driver. For a Clutter frontend, the first
candidate is Cogl GL3 on compatible desktop drivers and Cogl GLES2 on Android
or embedded platforms, falling back only when the actual compiled Cogl build
and window system support it. GLES1 lacks programmable shaders; use it only
for a limited existing 2D path, never to claim full Stage3D.

| Choice | Layer | Appropriate FlashVM use |
| --- | --- | --- |
| [OpenGL](https://www.khronos.org/opengl/) | Desktop GPU API | Direct desktop adapter, or through Cogl GL3. |
| [OpenGL ES](https://www.khronos.org/opengles/) | Embedded/mobile GPU API | Android/embedded programmable path; actual versions/extensions must be probed. |
| [Vulkan](https://www.khronos.org/vulkan/) | Explicit GPU API | A separately tested advanced provider; owns synchronization, resources and presentation. |
| [Cogl](https://gitlab.gnome.org/Archive/cogl) | Graphics abstraction used by Clutter | Natural first choice for the existing Clutter3D frontend; reuse its context and resource ownership. |
| [bgfx](https://bkaradzic.github.io/bgfx/) | Cross-API rendering library with C interface | Candidate independent Stage3D GPU provider for OpenGL, GLES, Vulkan and other backends; validate its native build and shader toolchain separately. |
| [Diligent Engine](https://github.com/DiligentGraphics/DiligentEngine) | Modern rendering abstraction | Candidate if advanced explicit GPU features justify its modern C++ dependency/build; wrap, do not impose modern C++ on the VM. |
| [ANGLE](https://chromium.googlesource.com/angle/angle) | GLES/EGL implementation over other APIs | Optional GLES-compatible translation path, including Vulkan where built and supported. Does not expose a general Vulkan/desktop GL abstraction to Cogl. |
| [Zink](https://docs.mesa3d.org/drivers/zink.html) | Mesa Gallium OpenGL driver over Vulkan | Transparent platform GL driver choice; not a new FlashVM command interface. |

## Integration rules

Do not create a second independently managed context just to draw into a Cogl
actor. First decide how the provider publishes a texture or an image and how
the host obtains the corresponding presentation lifetime. Only the owner
thread accesses context resources. Backend capabilities, formats, depth,
MSAA and shader translation must be tested separately; a successful GL/Vulkan
loader probe alone is not evidence that the rendering feature works.

Keep a vendor-independent bounded transfer path. A backend may choose
GPU-native resources and synchronization after admitting those capabilities,
without changing guest resources, AGAL validation or CPU reference tests.
No dependency is mandatory for headless builds.

The table describes candidates and design choices only, not performance
benchmarks or tested GPU support. The current native provider remains CPU.
