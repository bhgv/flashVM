# Graphics provider choices: Clutter3D, Cogl and Stage3D

**0.2915** · [R17 · Automatic GPU selection and Stage3D checks](STAGE3D_GLES.md). Baseline and baselineConstrained can use GLES 3 with CPU fallback. The probe and two-scene comparison passed on software Mesa. No physical adapter was available. Physical Linux, Android and Windows runs and measurements of frame time and resources are outstanding.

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
| [bgfx](https://bkaradzic.github.io/bgfx/) | Cross-API rendering library with C interface | Accepted optional lower-level provider for the common Cogl adapter and Stage3D. C99 API; implementation is C++20 at the selected pin. |
| [Diligent Engine](https://github.com/DiligentGraphics/DiligentEngine) | Modern rendering abstraction | Ideas for layouts, barriers and resource management; do not add the whole dependency yet. |
| [ANGLE](https://chromium.googlesource.com/angle/angle) | GLES/EGL implementation over other APIs | Accepted optional GLES-compatible translation path, including Vulkan where built and supported. Does not expose a general Vulkan/desktop GL abstraction to Cogl. |
| [Zink](https://docs.mesa3d.org/drivers/zink.html) | Mesa Gallium OpenGL driver over Vulkan | Transparent platform GL driver choice; not a new FlashVM command interface. |

## Extend Cogl once

Preserve the public C Cogl API: CoglRenderer, CoglContext, CoglFramebuffer,
CoglTexture, CoglPipeline and CoglBuffer. Clutter remains the scene layer.
Keep existing GL/GLES drivers; ANGLE replaces the EGL/GLES implementation,
not the Clutter scene. Zink, where provided, replaces the platform GL driver.
For bgfx, build **one** new command/resource adapter instead of separate
Cogl implementations of Vulkan, Metal and Direct3D. Do not assume it is
equivalent to GL: Cogl has GL-specific snippets, pipeline caches and direct
GL calls. First separate common resource/render-pass/shader/synchronization
operations, retain GL-only extensions conditionally and probe actual caps.

### Backend selection policy (planned)

Keep working native Cogl GL/GLES paths first; do not route them through bgfx
merely for uniformity. A future native Cogl Vulkan driver may take the same
role after validation. The bgfx adapter is opt-in at build time (modern
C++ is needed only for that provider), and useful where the native Cogl
driver is unavailable or unsuitable, for example on a supported platform
with Direct3D, Metal or Vulkan. This is a graphics API/driver coverage
decision, not a CPU architecture restriction: the linked provider must
also support the target architecture. ANGLE is a separate optional
EGL/GLES fallback when native GLES is unsuitable. Choose among compiled
providers by requested features, device/context creation and capability
tests. Allow explicit provider selection for testing; do not silently
choose a different provider when an explicit request fails. With no
admitted GPU path, keep the independent CPU provider. The optional
providers and this runtime selection policy are not implemented yet.

One AGAL path: validated common IR to GLSL/ESSL or the provider's target
shader format. Reuse useful ideas from other libraries: pipeline caches,
descriptor bindings, barriers and lifetimes; reuse licensed sources with
provenance only when actually needed. Consider SPIRV-Tools/SPIRV-Cross
and Vulkan Memory Allocator optionally for the respective provider, not a
second engine for one algorithm. The existing FlashVM CPU provider is the
independent reference; bgfx NOP is not a software renderer. C-only
consumers must still build without the C++ runtime; modern C++ stays
inside explicitly chosen providers.

## Source-first builds

[Independent ModelIO](../../common/modelio/README.md) is a separate C-only mesh exchange layer; see the [format/scene/CAD design](../../common/modelio/doc/ARCHITECTURE.md). It starts with native STL import/export, not a graphics backend or AS viewer.

[Common graphics source group](../../external/graphics/README.md).
Pin Cogl/Clutter, bgfx/bx/bimg, ANGLE and necessary transitive dependencies
under external as ordinary editable files in the main repository, not
permanent Git submodules. Keep exact source provenance and licenses, omit
actual binary assets. The necessary printable upstream shader headers,
including hexadecimal arrays, are explicitly allowed. Directly vendored
bgfx/bx/bimg cores link in a separate Noop profile; include additional
dependencies only as required by a selected backend. Build from sources under the common
CMake 3.10 driver;
no default installed SDK discovery or build-time downloads. The old Cogl
Autotools and ANGLE GN/Ninja steps must be isolated under CMake orchestration,
not general VM requirements. The compatible bgfx C99 interface and static C++20 Noop core have been
linked separately, not to the FlashVM GPU runtime. ANGLE is planned, not compiled or linked; include its
selected source dependency closure before introducing a working provider. System GL/EGL/Vulkan drivers and platform SDKs
remain the host boundary; probe devices at startup and then choose a
provider, never infer success from loader presence alone.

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
