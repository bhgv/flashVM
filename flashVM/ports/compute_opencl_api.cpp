/* Copyright (c) 2026 bhgv
 * EN: Resolve the system OpenCL implementation without a link-time dependency.
 * RU: Разрешить системную OpenCL без зависимости при линковке.
 */
#ifdef FVM_COMPUTE_OPENCL
#include "compute_opencl_api.hpp"


/* EN/RU: See compute_opencl_api.hpp / См. compute_opencl_api.hpp. */
bool FVM_OpenCLApi::open()
{
#ifdef _WIN32
    /* EN: Explicit system directory, no current-directory DLL search.
     * RU: Явный системный каталог, без поиска DLL в рабочем каталоге. */
    wchar_t path[MAX_PATH];
    const UINT length = GetSystemDirectoryW(path, MAX_PATH);
    const wchar_t suffix[] = L"\\OpenCL.dll";
    if (!length || length + sizeof(suffix) / sizeof(suffix[0]) > MAX_PATH)
    {
        return false;
    }
    std::memcpy(path + length, suffix, sizeof(suffix));
    library = LoadLibraryW(path);
#elif defined(__APPLE__)
    library = dlopen("/System/Library/Frameworks/OpenCL.framework/OpenCL", RTLD_NOW | RTLD_LOCAL);
#elif defined(__ANDROID__)
    library = dlopen("libOpenCL.so", RTLD_NOW | RTLD_LOCAL);
#else
    library = dlopen("libOpenCL.so.1", RTLD_NOW | RTLD_LOCAL);
#endif
    if (!library)
    {
        return false;
    }
#define FVM_BIND(name) bind(name, #name)
    return FVM_BIND(clGetPlatformIDs) && FVM_BIND(clGetDeviceIDs) &&
        FVM_BIND(clGetDeviceInfo) && FVM_BIND(clCreateContext) &&
        FVM_BIND(clCreateCommandQueue) && FVM_BIND(clCreateProgramWithSource) &&
        FVM_BIND(clBuildProgram) && FVM_BIND(clCreateKernel) &&
        FVM_BIND(clGetKernelWorkGroupInfo) && FVM_BIND(clCreateBuffer) &&
        FVM_BIND(clSetKernelArg) && FVM_BIND(clEnqueueWriteBuffer) &&
        FVM_BIND(clEnqueueReadBuffer) && FVM_BIND(clEnqueueNDRangeKernel) &&
        FVM_BIND(clFinish) && FVM_BIND(clReleaseMemObject) &&
        FVM_BIND(clReleaseKernel) && FVM_BIND(clReleaseProgram) &&
        FVM_BIND(clReleaseCommandQueue) && FVM_BIND(clReleaseContext);
#undef FVM_BIND
}
#endif
