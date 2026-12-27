# CPU compute acceleration and bulk transfer (C89)

[Русский](README.ru.md) · [Source](main.c) · [Design](../../../doc/COMPUTE_ACCELERATION.md)

Build a VM with `FVM_BUILD_EXAMPLES=ON`, then build and run:

```sh
cmake --build . --target flashvm_examples_embedding_compute_acceleration_main
./flashvm_examples_embedding_compute_acceleration_main
```

The example initializes a runtime (no context, window or audio device). It
prints numeric FFT and copy backends, then checks a 1024-byte disjoint copy and
an overlapping move. The output depends on the CPU/OS and the bounded copy
calibration, e.g. FFT 2 / copy 0 on an AVX2 host with faster libc. 0 does not
mean that libc lacks SIMD. Exit code 0 means both copies match; no DMA or GPU
is implied.

| Function | Contract |
| --- | --- |
| [fvm_runtime_acceleration](../../../doc/FVM_RUNTIME_ACCELERATION.md) | Read the immutable CPU FFT backend. Borrow live runtime; write only to caller's output on success, without allocation. |
| [fvm_runtime_copy_backend](../../../doc/FVM_RUNTIME_COPY_BACKEND.md) | Query the startup copy decision. Same lifetime; 0 means use libc. |
| [fvm_runtime_copy_bytes](../../../doc/FVM_RUNTIME_COPY_BYTES.md) | Synchronous memmove-like copy of caller-owned accessible ranges; zero size accepts null, overlap uses libc. |

Destroy the runtime after all queries/transfers. No platform SDK is necessary.
[Dedicated device adapters](../../../doc/COMPUTE_PROVIDER.md): the example also queries [fvm_runtime_compute_info](../../../doc/FVM_RUNTIME_COMPUTE_INFO.md), which copies the immutable admission flags and FFT-size mask. No real GPU/DMA is implied when the mask is zero.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_runtime_acceleration` | function | [include/flashvm/acceleration.h:26](../../../include/flashvm/acceleration.h#L26) |
| `fvm_runtime_compute_info` | function | [include/flashvm/compute_provider.h:82](../../../include/flashvm/compute_provider.h#L82) |
| `fvm_runtime_copy_backend` | function | [include/flashvm/acceleration.h:33](../../../include/flashvm/acceleration.h#L33) |
| `fvm_runtime_copy_bytes` | function | [include/flashvm/acceleration.h:44](../../../include/flashvm/acceleration.h#L44) |
<!-- source-links:end -->
