# Host-side MovieClip composition

[Русская версия](HOST_LAYERS.ru.md) · [Presentation hosts](HOST_BACKENDS.md) · [Clutter3D tutorial](../examples/frontends/clutter3d/LAYERS.md)

The optional owner-thread cache produces ordered clip-local RGBA images and
finite local-to-stage matrices. The VM copies immutable paint inputs and
compares them byte for byte with the previous frame at the same painter slot.
Matching inputs keep the last pixels and revision. The host can move, scale,
hide or fade the texture by writing actor state. A new revision means that
slot needs fresh texture pixels. This still records commands during updates.
Software rasterization is skipped on cache hits.

The first profile accepts up to 32 direct children and 32 MiB of RGBA pixels per
frame, further limited by the runtime memory configuration. An update can
briefly own pixels for both frames. A widened scale reuses the same sampled
image. Higher-quality vector scaling requires a different capture resolution.
The VM owns shape hit tests and applies authored transforms exactly once.

## Independent plane roots

The [DesktopIDE rendering rules](../../ide/AGENTS.md#event-driven-ide-rendering)
set the target for Clutter3D and SDL3. Each independently composited plane
has its own display tree root and background coordinator. Changing a node
invalidates its ancestors only up to that root. Dirty planes and independent
dirty branches inside them run in parallel. The compositor uses the latest
complete texture for each plane and waits only for real dependencies between
them, such as a mask that samples a separate plane.

In Clutter3D, the plane's texture is presented by its actor on the Clutter
owner thread. The existing SDL3 example uses a GPU-backed `SDL_Renderer`.
CPU rasterization can run in background workers while the main thread uploads
finished textures, composites them and presents the window. SDL3 GPU also
allows a worker to prepare an offscreen command buffer and submit it on the
same thread. The window thread acquires the swapchain and handles presentation.
[SDL renderer](https://wiki.libsdl.org/SDL3/SDL_RenderPresent) ·
[Command buffers](https://wiki.libsdl.org/SDL3/SDL_AcquireGPUCommandBuffer) ·
[Swapchain](https://wiki.libsdl.org/SDL3/SDL_AcquireGPUSwapchainTexture).

The layer API and examples below currently update their caches synchronously
on the owner. The independent coordinators are a target for their integration.

## C89 reference

- [Create a cache](host_layers/create.md)
- [Update the entire frame](host_layers/update.md)
- [Read a layer](host_layers/get.md)
- [Destroy the cache](host_layers/destroy.md)
