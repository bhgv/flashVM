# cgltf (vendored reader)

[Русский](README.ru.md) · [ModelIO glTF](../../doc/GLTF.md)

Unmodified MIT-licensed `cgltf.h` from bgfx commit
[`991098b5e9bd56d09c09c8d97ed144b098557d86`](https://github.com/bkaradzic/bgfx/blob/991098b5e9bd56d09c09c8d97ed144b098557d86/3rdparty/cgltf/cgltf.h),
Git blob `316a11dfd89e1ff69348a3cacb21709ad1e29bd8`. Original license and
copyright are in the [header](cgltf.h). No build-time network access.
The C99 bridge compiles the implementation in one translation unit with private
symbol prefixes, a tracking memory allocator, bounded integer conversion
and denied file access. Only the JSON metadata parser is invoked; payloads are
checked and read by ModelIO, not cgltf's generic accessor readers. The allocation
boundary aborts the C parser on allocation failure, because upstream cleanup
can dereference partial arrays. No vendor edits; no glTF writer or meshoptimizer
admission yet. The vendored header is not a public ModelIO API.
