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

## C89 reference

- [Create a cache](host_layers/create.md)
- [Update the entire frame](host_layers/update.md)
- [Read a layer](host_layers/get.md)
- [Destroy the cache](host_layers/destroy.md)
