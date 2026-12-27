/* Copyright (c) 2026 bhgv
 * EN: Dynamically resolved OpenCL 1.2 ABI. No linked driver dependency.
 * RU: Динамически разрешаемый ABI OpenCL 1.2, без линковки драйвера.
 */
#ifndef FVM_COMPUTE_OPENCL_API_HPP
#define FVM_COMPUTE_OPENCL_API_HPP
#define CL_TARGET_OPENCL_VERSION 120
#include <CL/cl.h>
#include <cstring>

#ifdef _WIN32
#include <windows.h>
#else
#include <dlfcn.h>
#endif


/* EN: Own loader and all necessary entry points; never copy.
 * RU: Владеть загрузчиком и необходимыми функциями; не копировать. */
struct FVM_OpenCLApi
{
#ifdef _WIN32
    HMODULE library; /* Loaded system ICD / Системная ICD. */
#else
    void *library; /* Loaded OpenCL loader / Загрузчик OpenCL. */
#endif

#define FVM_CL_FN(ret, name, args) ret (CL_API_CALL *name) args; /* Resolved driver function / Функция. */
    FVM_CL_FN(cl_int, clGetPlatformIDs, (cl_uint, cl_platform_id *, cl_uint *))
    FVM_CL_FN(cl_int, clGetDeviceIDs, (cl_platform_id, cl_device_type, cl_uint, cl_device_id *, cl_uint *))
    FVM_CL_FN(cl_int, clGetDeviceInfo, (cl_device_id, cl_device_info, size_t, void *, size_t *))
    FVM_CL_FN(cl_context, clCreateContext, (const cl_context_properties *, cl_uint, const cl_device_id *,
        void (CL_CALLBACK *)(const char *, const void *, size_t, void *), void *, cl_int *))
    FVM_CL_FN(cl_command_queue, clCreateCommandQueue, (cl_context, cl_device_id, cl_command_queue_properties, cl_int *))
    FVM_CL_FN(cl_program, clCreateProgramWithSource, (cl_context, cl_uint, const char **, const size_t *, cl_int *))
    FVM_CL_FN(cl_int, clBuildProgram, (cl_program, cl_uint, const cl_device_id *, const char *,
        void (CL_CALLBACK *)(cl_program, void *), void *))
    FVM_CL_FN(cl_kernel, clCreateKernel, (cl_program, const char *, cl_int *))
    FVM_CL_FN(cl_int, clGetKernelWorkGroupInfo, (cl_kernel, cl_device_id, cl_kernel_work_group_info, size_t, void *, size_t *))
    FVM_CL_FN(cl_mem, clCreateBuffer, (cl_context, cl_mem_flags, size_t, void *, cl_int *))
    FVM_CL_FN(cl_int, clSetKernelArg, (cl_kernel, cl_uint, size_t, const void *))
    FVM_CL_FN(cl_int, clEnqueueWriteBuffer, (cl_command_queue, cl_mem, cl_bool, size_t, size_t, const void *, cl_uint, const cl_event *, cl_event *))
    FVM_CL_FN(cl_int, clEnqueueReadBuffer, (cl_command_queue, cl_mem, cl_bool, size_t, size_t, void *, cl_uint, const cl_event *, cl_event *))
    FVM_CL_FN(cl_int, clEnqueueNDRangeKernel, (cl_command_queue, cl_kernel, cl_uint, const size_t *, const size_t *, const size_t *,
        cl_uint, const cl_event *, cl_event *))
    FVM_CL_FN(cl_int, clFinish, (cl_command_queue))
    FVM_CL_FN(cl_int, clReleaseMemObject, (cl_mem))
    FVM_CL_FN(cl_int, clReleaseKernel, (cl_kernel))
    FVM_CL_FN(cl_int, clReleaseProgram, (cl_program))
    FVM_CL_FN(cl_int, clReleaseCommandQueue, (cl_command_queue))
    FVM_CL_FN(cl_int, clReleaseContext, (cl_context))
#undef FVM_CL_FN


    /* EN: Prepare empty loader. / RU: Пустой загрузчик. */
    FVM_OpenCLApi() : library(0) {}

    /* EN: Close driver after all objects released. / RU: Закрыть после ресурсов. */
    ~FVM_OpenCLApi()
    {
        if (library)
        {
#ifdef _WIN32
            FreeLibrary(library);
#else
            dlclose(library);
#endif
        }
    }

    /* EN: Open only standard system loader and resolve its complete ABI.
     * RU: Открыть только системный загрузчик и разрешить полный ABI. */
    bool open();

private:
    /* EN: Resolve one symbol preserving platform function-pointer ABI.
     * RU: Разрешить один символ, сохраняя ABI указателя. */
    template<class T> bool bind(T &function, const char *name)
    {
#ifdef _WIN32
        FARPROC raw = GetProcAddress(library, name);
#else
        void *raw = dlsym(library, name);
#endif
        if (!raw || sizeof(raw) != sizeof(function))
        {
            return false;
        }
        std::memcpy(&function, &raw, sizeof(function));
        return true;
    }

    FVM_OpenCLApi(const FVM_OpenCLApi &); /* Noncopyable / Не копировать. */
    FVM_OpenCLApi &operator=(const FVM_OpenCLApi &);
};
#endif
