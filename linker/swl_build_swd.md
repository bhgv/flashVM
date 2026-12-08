# swl_build_swd

[Русский](swl_build_swd.ru.md) · [Linker](README.md) · [Scene linking](swl_link_scene.md)

[`swl_build_swd`](include/swl.h) attaches a DebugID to the uncompressed movie
produced by the scene linker and emits the corresponding SWD. Link `swl_core`
and include `swl.h`. Call it from a [scene writer](swl_link_scene.md) while the
FWS buffer is available.

```c
int swl_build_swd(const void *fws, size_t fws_size,
    const char *manifest, size_t manifest_size,
    SwlDebugWriter writer, void *user, char *error, size_t capacity);
```

- `fws` and `fws_size` are the final uncompressed scene and its byte count, up
  to 4 MiB including the inserted tag. The input must be a scene before
  DebugID insertion.
- `manifest` and `manifest_size` hold up to 2 MiB of source rows. Each row
  contains a positive decimal View unit ID, a space, lowercase hex encoding
  of its source bytes and a newline. The final newline is optional. Pass
  `NULL, 0` for a scene without source information.
- `writer` receives `user` and the borrowed FWS and SWD buffers once after
  success. The callback must copy any data it retains. Without source markers
  it receives the original FWS and a null, zero-length SWD.
- Return 1 after the writer accepts the result. Return 0 for an invalid
  input, malformed or conflicting source markers, allocation failure, or
  writer refusal. The optional `error` buffer receives a diagnostic bounded by
  `capacity` bytes. Pass `NULL, 0` to omit the diagnostic.

Source offsets refer to the uncompressed FWS ActionPush records. SWL scans
frame actions and sprite timelines, including nested function bodies emitted
by View. It maintains no shared mutable state and does no file I/O. See
[implementation](src/scene_debug.c) and the [regression](tests/scene_debug.c).
