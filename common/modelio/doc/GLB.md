# GLB 2.0 container

[Русский](GLB.ru.md) · [Architecture](ARCHITECTURE.md) · [Header](../include/modelio/glb.h) · [Example](../examples/glb_roundtrip/README.md)

ModelIO reads and writes a single complete memory-resident GLB 2.0 container. See [Khronos specification, section 4](https://registry.khronos.org/glTF/specs/2.0/glTF-2.0.html#glb-file-format-specification).

- [modelio_glb_probe](modelio_glb_probe.md): validate little-endian lengths, version, aligned chunks and the syntax of one UTF-8 JSON object; return borrowed payload offsets and sizes including padding.
- [modelio_glb_encode](modelio_glb_encode.md): create an exact-size container with the mandatory JSON and optional BIN, space/zero padding, no trailing NUL.
- [modelio_glb_free_bytes](modelio_glb_free_bytes.md): release the result.

The JSON scanner permits standard JSON whitespace, literals, numbers without numerical conversion, escaped characters, Unicode scalar values and paired escaped surrogates. It rejects a BOM, invalid UTF-8, surrogate scalars and unpaired escapes; maximum nesting is 128 objects/arrays including the root. Duplicate JSON keys and semantic number ranges are **not** checked. Unknown chunk types after JSON and optional BIN are counted and skipped without interpretation. Probe cannot infer which trailing whitespace or zeros are payload versus padding without semantic data. There is no filesystem access, global state, allocation during probe or renderer dependency.

This is not a full glTF implementation. Asset version, schema, extensionsRequired, buffers/accessors, scene graphs, meshes, PBR, image payloads, animation and resource URI policies remain open. No external resources are opened. Writing a syntactically valid container is not certification of a glTF asset. Do not feed the returned spans to a renderer without semantic validation. The writer emits only JSON/BIN; to preserve unknown chunks retain the original input. The intended scene implementation remains cgltf plus optional meshoptimizer; this small framing layer does not replace them.

[Native regression](../tests/glb_test.c) · [Limit register](../../../docs/LIMITS.md).

[Embedded triangle extraction](GLTF.md) is a separate operation over the checked container.
