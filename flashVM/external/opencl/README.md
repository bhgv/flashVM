# Khronos OpenCL core declarations

[Русский](README.ru.md) · [Provenance](PROVENANCE.json) · [Runtime compute provider](../../doc/COMPUTE_PROVIDER.md)

Three exact C header blobs and the original Apache-2.0 license from
KhronosGroup/OpenCL-Headers commit `7bb4d0f409b4f8087e1a978f67f508d6fe9f2e7f`.
Original notices and byte hashes are preserved. No OpenCL loader, driver,
kernel binary or SDK library is shipped. FlashVM requests OpenCL 1.2 core
declarations and dynamically resolves the system driver at startup.

Standard CMake source builds select this directory even in a cross-compiler
sysroot; no installed development SDK is required. Override with
`-DFVM_OPENCL_HEADERS=/path/to/OpenCL-Headers` or disable with
`-DFVM_ENABLE_OPENCL_COMPUTE=OFF`. A missing loader/device or failed FP64
admission retains CPU fallback. Detached distributions must include this
directory to retain the default probe without an external SDK.
