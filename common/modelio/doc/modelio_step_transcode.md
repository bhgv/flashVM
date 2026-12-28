# modelio_step_transcode

[Русский](modelio_step_transcode.ru.md) · [ModelIO](../README.md) · [C header](../include/modelio/step.h)

```c
modelio_step_status modelio_step_transcode(const void *data, size_t size,
    const modelio_step_limits *limits, void **out, size_t *out_size,
    modelio_step_info *info);
```

Link the optional `modelio_step` CMake target (STEPcode C++11 inside, C89
caller). The input is first inspected by [modelio_step_probe](modelio_step_probe.md).
The selected available schema registry reads HEADER and two DATA passes from
one memory snapshot. Strict parse diagnostics and record counts/boundaries
must succeed; the writer validates and emits canonical exchange bytes through
an output buffer capped by `limits->max_output_bytes`. Output structure is
checked for profile, count, largest ID and valid references before transfer.

`data`, `size`, `limits` have the probe contract. `out` and `out_size` are
required writable locations; success returns newly allocated bytes and exact
length, no NUL terminator. `info` is nullable and describes input structure.
All outputs remain unchanged on failure. `MODELIO_STEP_UNSUPPORTED` also
means the detected profile was disabled; query
[modelio_step_profile_enabled](modelio_step_profile_enabled.md). `MODELIO_STEP_CODEC`
means native parsing/serialization failed; `LIMIT`, `MEMORY`, `ARGUMENT`,
`MALFORMED` have the probe meanings. Release results with
[modelio_step_free](modelio_step_free.md).

Example (caller has admitted trusted bytes and a stable extent):

```c
modelio_step_limits limits = { 1048576, 2097152, 10000, 100000, 32, 4096 };
void *encoded = NULL;
size_t encoded_size = 0;
if (modelio_step_transcode(data, size, &limits, &encoded, &encoded_size, NULL)
        == MODELIO_STEP_OK) {
    /* Host consumes the exact encoded_size bytes. */
    modelio_step_free(encoded);
}
```

Synchronous, potentially CPU intensive, adapter-native calls serialized by
one mutex for their entire registry lifetime. No geo evaluation, editing,
guest authority, pathname reopening, or promise of complete expressive
semantics/lossless header/comments/lexical spellings. Requires trusted host
input and a normal C numeric locale; STEPcode internally uses C library and
global state, may emit diagnostics, and does not guarantee a hard total heap
or CPU limit. Direct concurrent raw STEPcode use is outside this lock. Do not
expose to arbitrary ActionScript or DisVM bytes until isolated admission and
resource accounting are implemented. The [C test](../tests/step_test.c) covers
exact geometry references, repeated canonical exchange, unavailable schemas,
limits and failure-atomic outputs.

The authored FILE_NAME timestamp is preserved. The adapter does not replace
it with the host's current time, so identical input does not depend on call time.
