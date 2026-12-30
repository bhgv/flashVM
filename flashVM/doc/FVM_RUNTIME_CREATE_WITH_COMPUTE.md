# fvm_runtime_create_with_compute

[Русский](FVM_RUNTIME_CREATE_WITH_COMPUTE.ru.md) · [Provider architecture](COMPUTE_PROVIDER.md)

```c
#include "flashvm/compute_provider.h"
FVM_Result fvm_runtime_create_with_compute(const FVM_Config *config,
    const FVM_ComputeProvider *provider, FVM_Runtime **out_runtime);
```

Create a runtime with ordinary configuration and optional trusted host
accelerator callbacks. config and out_runtime are required. The optional
provider points to a table with exact struct_size, offered HOST_FFT and/or
HOST_DMA bits, required probe, appropriate callback and copy threshold
0..1048576 bytes (values below 65536 use 65536). Unknown bits, null required
callbacks, or malformed sizes return [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47). As for ordinary
creation, unsupported config features return [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48); allocation
failure of runtime returns [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46). A valid runtime can be returned
even when all accelerator probes fail. out_runtime is nulled on failure.
On success the caller owns runtime and must destroy after its contexts.

The provider table is copied; host userdata remains borrowed throughout
runtime lifetime. Probe executes before publication of runtime; FFT and copy
can execute on multiple VM owner threads. Callbacks must be synchronous,
thread-safe or explicitly refuse, must not reenter VM or throw, and must
not retain any buffers. Startup numerical/memory tests execute real callbacks
before admission; failed operations fall back, not guest-visible errors.
No hardware grant or device is inferred from host claims alone.

See [full table/FFT/DMA contracts](COMPUTE_PROVIDER.md) and
[compute_provider.cpp](../tests/compute_provider.cpp). Declaration:
[compute_provider.h](../include/flashvm/compute_provider.h).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ComputeProvider` | struct | [include/flashvm/compute_provider.h:52](../include/flashvm/compute_provider.h#L52) |
| `FVM_Config` | struct | [include/flashvm/flashvm.h:55](../include/flashvm/flashvm.h#L55) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_Runtime` | struct | [src/core/runtime.hpp:289](../src/core/runtime.hpp#L289) |
| `fvm_runtime_create_with_compute` | function | [include/flashvm/compute_provider.h:72](../include/flashvm/compute_provider.h#L72) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
