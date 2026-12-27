# Optional dedicated FFT and DMA adapters

[Русский](COMPUTE_PROVIDER.ru.md) · [CPU fallback](COMPUTE_ACCELERATION.md) · [Native tutorial](../examples/embedding/compute_acceleration/README.md)

The normal runtime now automatically probes an optional system OpenCL loader
after CPU selection. It does not infer a device from a library name. The
adapter enumerates up to eight platforms and sixteen GPU/accelerator devices
per platform (not CPU devices), checks available compiler, hardware FP64,
local memory and work-group limits, creates a context and queue, compiles the
original radix-2 kernel, and allocates four private device buffers. It admits
only FFT lengths which pass forward/inverse comparison to the CPU reference.
An unavailable loader, no GPU, unsupported FP64, compile/driver error or
failed numerical check leaves the CPU FFT available. The runtime exposes
admitted length bits, not an assurance of every later device call.

## Build and startup

The optional source adapter is built when `FVM_ENABLE_OPENCL_COMPUTE=ON`
(default). The [pinned core Khronos declarations](../external/opencl/README.md)
are bundled in source form: no installed development SDK is needed.
For an explicit SDK override:
```sh
cmake -S . -B build -DFVM_OPENCL_HEADERS=/path/to/OpenCL-Headers
cmake --build build
```
Only headers are necessary; the OpenCL library is not a link-time
dependency. The implementation opens the standard OS loader dynamically:
Linux libOpenCL.so.1, Android libOpenCL.so (if available in its namespace),
Windows system OpenCL.dll, macOS system OpenCL framework. The GPU driver and
permissions are platform dependencies. A build with no headers or OFF
retains a no-device implementation. This works independently of FFmpeg.

The device kernel uses one 64-item work-group and local split-complex
arrays, synchronized at each butterfly stage, with normalized IFFT.
Persistent device buffers are private to the runtime. Calls are synchronous;
a contended per-device try-lock or driver failure takes the CPU route.
A failed device is retired until a new runtime starts. No FFT host buffer
is mapped or retained after return. GPU submission and driver compilation
may cost more than CPU SIMD at short lengths; there is no guarantee of
speed or a hard real-time deadline. Test latency on the target device.

## Trusted host adapters (DSP and DMA)

A host can create a runtime via [fvm_runtime_create_with_compute](FVM_RUNTIME_CREATE_WITH_COMPUTE.md)
instead of the ordinary create API. The copied C89 table [`FVM_ComputeProvider`](../include/flashvm/compute_provider.h#L52)
has a startup probe and optional FFT/DMA functions; the host retains userdata
ownership and guarantees callback synchrony/concurrency and no VM reentry.

- HOST_FFT: split-complex FP64 transform with immutable input arrays,
  separate outputs, normalized inverse, sizes 2..2048 power-of-two.
  Only verified lengths are admitted. At runtime a plan reserves output
  scratch during configuration; failed or incomplete device output is
  discarded and the original input is transformed by CPU.
- HOST_DMA: provider verifies the driver and mapping/cache coherency, then
  must complete *all* device access before returning, including failure.
  Only disjoint ranges above the configured threshold (minimum 65536 bytes)
  are offered. The startup test exercises actual unaligned heap buffers,
  validates all source and destination bytes and guard bytes. If an adapter
  cannot register/map arbitrary host buffers, it must refuse. On failure,
  CPU repeats the whole copy; on overlap, small size or unadmitted provider,
  only CPU/libc is used. No generic access to physical addresses, DMA register
  programming, privileged device opening or kernel driver is invented.

The VM never gives native pointers to ActionScript. Trusted providers may use
an OS DSP/NPU/driver or vendor SDK; the callback is deliberately not a generic
DMA emulator. Missing DMA hardware or permissions means CPU fallback, not an
error from the script. The test provider uses ordinary CPU code and is solely
a contract fixture, not evidence of physical hardware.

| Admission bit | Meaning |
| --- | --- |
| 1 | HOST_FFT |
| 2 | HOST_DMA |
| 4 | OPENCL_FFT |

[fvm_runtime_compute_info](FVM_RUNTIME_COMPUTE_INFO.md) reports the mask and
FFT lengths (bit log2(length)); [CPU selection](FVM_RUNTIME_ACCELERATION.md)
and [copy selection](FVM_RUNTIME_COPY_BACKEND.md) remain available for fallback.

See [compute_provider.cpp](../tests/compute_provider.cpp) for executable
admission/refusal, invalid-table, per-length FFT fallback and failed-transfer
replay fixtures. Actual GPU and DMA require a suitable real device. Reference
API: [Khronos device enumeration](https://registry.khronos.org/OpenCL/specs/unified/refpages/man/html/clGetDeviceIDs.html),
[work-group submission](https://registry.khronos.org/OpenCL/specs/unified/refpages/man/html/clEnqueueNDRangeKernel.html).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ComputeProvider` | struct | [include/flashvm/compute_provider.h:52](../include/flashvm/compute_provider.h#L52) |
| `fvm_runtime_compute_info` | function | [include/flashvm/compute_provider.h:82](../include/flashvm/compute_provider.h#L82) |
| `fvm_runtime_create_with_compute` | function | [include/flashvm/compute_provider.h:72](../include/flashvm/compute_provider.h#L72) |
<!-- source-links:end -->
