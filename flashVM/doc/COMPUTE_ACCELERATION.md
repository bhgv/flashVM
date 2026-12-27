# Runtime compute acceleration

[Русский](COMPUTE_ACCELERATION.ru.md) · [C89 tutorial](../examples/embedding/compute_acceleration/README.md)

A runtime checks the compiled and actually usable CPU instruction sets at
creation, independent of interpreter/JIT choice. On x86 GCC/Clang, CPUID
and OSXSAVE/XGETBV must admit XMM and YMM state before AVX2 can be executed.
A GCC/Clang x86 fallback checks SSE2; MSVC x64 uses its required SSE2 ABI.
AArch64 GCC/Clang selects Advanced SIMD, with Linux/Android HWCAP ASIMD
checking; other builds use baseline code. Individual target functions carry
ISA attributes, not global compiler flags. This section describes hardware CPU SIMD. Optional dedicated
[GPU and DMA adapters](COMPUTE_PROVIDER.md) are probed independently.

## FFT

[Microphone band separation](MICROPHONE_SPECTRAL.md) and
`SoundMixer.computeSpectrum` use the same [split-complex plan](../src/core/fft_plan.hpp).
The plan caches bit reversal and stage-contiguous sine/cosine values, handles
powers of two 2–2048, dispatches every stage to the selected kernel, and
normalizes inverse FFT. SSE2 and AArch64 NEON calculate two FP64 butterflies
at a time; AVX2 calculates four. Small and remaining stages use baseline or
narrower vectors. FFT does not allocate during microphone block processing;
the mixer allocates a plan only for spectral requests. No AS3 profile or
sampling-rate contract changes.

## Copy

The native C89 transfer has memmove semantics for overlapping ranges and
uses optimized libc for small/large or unprofitable transfers. For
disjoint 256–8192 byte transfers, SSE2/AVX2/NEON explicit kernels are selected
only when a small bounded startup calibration beats libc by 10% at three
sizes, repeated in reverse order. A timer failure or uncertain result
retains libc. This is not a universal performance guarantee; libc may use
SIMD/ERMS itself. ByteArray readBytes/writeBytes use the same transfer after
existing work charging and range checks. No extra memory access, copying
past an end, asynchronous callback or script access to pointers is added.

| Backend | Value |
| --- | ---: |
| PORTABLE (CPU fallback, or libc for copy) | 0 |
| SSE2 | 1 |
| AVX2 | 2 |
| NEON AArch64 | 3 |

- [fvm_runtime_acceleration](FVM_RUNTIME_ACCELERATION.md)
- [fvm_runtime_copy_backend](FVM_RUNTIME_COPY_BACKEND.md)
- [fvm_runtime_copy_bytes](FVM_RUNTIME_COPY_BYTES.md)

A dedicated accelerator is not inferred from processor family or presence of
a library. [Dedicated accelerator adapters](COMPUTE_PROVIDER.md) validate capability,
numerics, synchrony, buffer ownership and failure fallback before selecting
them. Ordinary virtual addresses cannot be handed to DMA without a trusted
driver or registered mappings. The CPU route remains available when no device is admitted.

The original synthetic FFT tests compare all lengths against scalar and
independent DFT, with complex round trips. Copy tests cover boundaries,
unaligned buffers and overlap. Linux x86-64 AVX2 and SSE2 were exercised;
ARM64 and MSVC source paths still require real target tests.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_runtime_acceleration` | function | [include/flashvm/acceleration.h:26](../include/flashvm/acceleration.h#L26) |
| `fvm_runtime_copy_backend` | function | [include/flashvm/acceleration.h:33](../include/flashvm/acceleration.h#L33) |
| `fvm_runtime_copy_bytes` | function | [include/flashvm/acceleration.h:44](../include/flashvm/acceleration.h#L44) |
<!-- source-links:end -->
