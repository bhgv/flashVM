/* Copyright (c) 2026 bhgv
 * EN: Probe FP64 GPU/accelerator, compile one FFT kernel, execute synchronously.
 * RU: Поиск FP64 GPU/accelerator, сборка FFT и синхронное выполнение.
 */
#include "compute_opencl.h"
#ifdef FVM_COMPUTE_OPENCL
#include "compute_opencl_api.hpp"
#include "channel_sync.h"
#include <new>

namespace
{
const unsigned int PlatformLimit = 8U; /* Bounded enumeration / Лимит платформ. */
const unsigned int DeviceLimit = 16U; /* Bounded devices per platform / Лимит устройств. */
const size_t Lanes = 64U; /* Work-group width / Ширина группы. */
const size_t BufferBytes = FVM_COMPUTE_FFT_MAX * sizeof(double); /* Each split array / Размер. */
const char KernelSource[] = /* Original readable OpenCL source / Исходник. */
#include "compute_opencl_kernel.inc"
;
}


/* EN: One private device queue; try-lock avoids blocking other contexts.
 * RU: Одна очередь устройства; try-lock не блокирует другие контексты. */
struct FVM_OpenCLCompute
{
    FVM_OpenCLApi api; /* Owns the system ICD / Владелец ICD. */
    cl_context context; /* GPU context / Контекст. */
    cl_command_queue queue; /* In-order commands / Очередь. */
    cl_program program; /* Runtime-compiled source / Программа. */
    cl_kernel kernel; /* One FFT work-group / Ядро. */
    cl_mem buffers[4]; /* Input/output split device arrays / Массивы GPU. */
    FVM_PortSync *sync; /* Per-device admission lock / Мьютекс. */
    bool healthy; /* Permanently retire after driver error / Исправность. */

    /* EN: Initialize partial ownership safely. / RU: Пустое владение. */
    FVM_OpenCLCompute() : context(0), queue(0), program(0), kernel(0), sync(0), healthy(false)
    {
        for (unsigned int i = 0; i < 4U; ++i)
        {
            buffers[i] = 0;
        }
    }

    /* EN: Release a partially initialized session, keeping loader for retry.
     * RU: Освободить частичную сессию, сохранить загрузчик для повтора. */
    void clear()
    {
        if (queue)
        {
            api.clFinish(queue);
        }
        for (unsigned int i = 0; i < 4U; ++i)
        {
            if (buffers[i])
            {
                api.clReleaseMemObject(buffers[i]);
                buffers[i] = 0;
            }
        }
        if (kernel)
        {
            api.clReleaseKernel(kernel);
            kernel = 0;
        }
        if (program)
        {
            api.clReleaseProgram(program);
            program = 0;
        }
        if (queue)
        {
            api.clReleaseCommandQueue(queue);
            queue = 0;
        }
        if (context)
        {
            api.clReleaseContext(context);
            context = 0;
        }
        if (sync)
        {
            fvm_port_sync_destroy(sync);
            sync = 0;
        }
        healthy = false;
    }

    /* EN: Runtime destruction after all contexts. / RU: После контекстов. */
    ~FVM_OpenCLCompute() { clear(); }
};

namespace
{
/* EN: Check hardware type, available device compiler and native FP64/local size.
 * RU: Проверить тип устройства, компилятор, аппаратный FP64 и local memory. */
bool suitable(FVM_OpenCLApi &api, cl_device_id device)
{
    cl_device_fp_config fp = 0;
    cl_bool available = CL_FALSE, compiler = CL_FALSE;
    cl_ulong local = 0;
    size_t group = 0;
    return api.clGetDeviceInfo(device, CL_DEVICE_AVAILABLE, sizeof(available), &available, 0) == CL_SUCCESS &&
        available && api.clGetDeviceInfo(device, CL_DEVICE_COMPILER_AVAILABLE, sizeof(compiler), &compiler, 0) == CL_SUCCESS &&
        compiler && api.clGetDeviceInfo(device, CL_DEVICE_DOUBLE_FP_CONFIG, sizeof(fp), &fp, 0) == CL_SUCCESS &&
        (fp & CL_FP_ROUND_TO_NEAREST) && !(fp & CL_FP_SOFT_FLOAT) &&
        api.clGetDeviceInfo(device, CL_DEVICE_LOCAL_MEM_SIZE, sizeof(local), &local, 0) == CL_SUCCESS &&
        local >= 2U * BufferBytes &&
        api.clGetDeviceInfo(device, CL_DEVICE_MAX_WORK_GROUP_SIZE, sizeof(group), &group, 0) == CL_SUCCESS &&
        group >= Lanes;
}


/* EN: Allocate one private in-order queue and persistent device buffers.
 * RU: Создать очередь и постоянные буферы устройства. */
bool initialize(FVM_OpenCLCompute &state, cl_device_id device)
{
    FVM_OpenCLApi &api = state.api;
    cl_int error = CL_SUCCESS;
    state.context = api.clCreateContext(0, 1, &device, 0, 0, &error);
    if (!state.context || error != CL_SUCCESS)
    {
        return false;
    }
    state.queue = api.clCreateCommandQueue(state.context, device, 0, &error);
    if (!state.queue || error != CL_SUCCESS)
    {
        return false;
    }
    const char *source = KernelSource;
    state.program = api.clCreateProgramWithSource(state.context, 1, &source, 0, &error);
    if (!state.program || error != CL_SUCCESS ||
        api.clBuildProgram(state.program, 1, &device, "-cl-std=CL1.2", 0, 0) != CL_SUCCESS)
    {
        return false;
    }
    state.kernel = api.clCreateKernel(state.program, "fvm_fft", &error);
    if (!state.kernel || error != CL_SUCCESS)
    {
        return false;
    }
    size_t group = 0;
    if (api.clGetKernelWorkGroupInfo(state.kernel, device, CL_KERNEL_WORK_GROUP_SIZE,
        sizeof(group), &group, 0) != CL_SUCCESS || group < Lanes)
    {
        return false;
    }
    for (cl_uint i = 0; i < 4U; ++i)
    {
        state.buffers[i] = api.clCreateBuffer(state.context, i < 2U ? CL_MEM_READ_ONLY : CL_MEM_WRITE_ONLY,
            BufferBytes, 0, &error);
        if (!state.buffers[i] || error != CL_SUCCESS ||
            api.clSetKernelArg(state.kernel, i, sizeof(cl_mem), &state.buffers[i]) != CL_SUCCESS)
        {
            return false;
        }
    }
    state.sync = fvm_port_sync_create();
    state.healthy = state.sync != 0;
    return state.healthy;
}


/* EN: Execute checked work in an in-order queue using blocking I/O.
 * RU: Выполнить проверенную работу в очереди, блокирующие ввод/вывод. */
bool execute(FVM_OpenCLCompute &state, unsigned int length, int inverse,
    const double *real, const double *imag, double *out_real, double *out_imag)
{
    FVM_OpenCLApi &api = state.api;
    const size_t bytes = length * sizeof(double);
    const cl_uint n = length, inv = inverse ? 1U : 0U;
    return api.clSetKernelArg(state.kernel, 4, sizeof(n), &n) == CL_SUCCESS &&
        api.clSetKernelArg(state.kernel, 5, sizeof(inv), &inv) == CL_SUCCESS &&
        api.clEnqueueWriteBuffer(state.queue, state.buffers[0], CL_TRUE, 0, bytes, real, 0, 0, 0) == CL_SUCCESS &&
        api.clEnqueueWriteBuffer(state.queue, state.buffers[1], CL_TRUE, 0, bytes, imag, 0, 0, 0) == CL_SUCCESS &&
        api.clEnqueueNDRangeKernel(state.queue, state.kernel, 1, 0, &Lanes, &Lanes, 0, 0, 0) == CL_SUCCESS &&
        api.clEnqueueReadBuffer(state.queue, state.buffers[2], CL_TRUE, 0, bytes, out_real, 0, 0, 0) == CL_SUCCESS &&
        api.clEnqueueReadBuffer(state.queue, state.buffers[3], CL_TRUE, 0, bytes, out_imag, 0, 0, 0) == CL_SUCCESS;
}
}


/* EN/RU: See compute_opencl.h / См. compute_opencl.h. */
FVM_OpenCLCompute *fvm_opencl_compute_start()
{
    FVM_OpenCLCompute *state = new (std::nothrow) FVM_OpenCLCompute;
    if (!state || !state->api.open())
    {
        delete state;
        return 0;
    }
    FVM_OpenCLApi &api = state->api;
    cl_platform_id platforms[PlatformLimit];
    cl_uint count = 0;
    if (api.clGetPlatformIDs(PlatformLimit, platforms, &count) == CL_SUCCESS)
    {
        if (count > PlatformLimit)
        {
            count = PlatformLimit;
        }
        for (cl_uint p = 0; p < count; ++p)
        {
            cl_device_id devices[DeviceLimit];
            cl_uint found = 0;
            if (api.clGetDeviceIDs(platforms[p], CL_DEVICE_TYPE_GPU | CL_DEVICE_TYPE_ACCELERATOR,
                DeviceLimit, devices, &found) != CL_SUCCESS)
            {
                continue;
            }
            if (found > DeviceLimit)
            {
                found = DeviceLimit;
            }
            for (cl_uint d = 0; d < found; ++d)
            {
                if (suitable(api, devices[d]) && initialize(*state, devices[d]))
                {
                    return state;
                }
                state->clear();
            }
        }
    }
    delete state;
    return 0;
}


/* EN/RU: See compute_opencl.h / См. compute_opencl.h. */
void fvm_opencl_compute_stop(FVM_OpenCLCompute *state)
{
    delete state;
}


/* EN/RU: See compute_opencl.h / См. compute_opencl.h. */
FVM_Result fvm_opencl_compute_fft(FVM_OpenCLCompute *state, unsigned int length,
    int inverse, const double *real, const double *imag, double *out_real, double *out_imag)
{
    if (!state || length < 2U || length > FVM_COMPUTE_FFT_MAX ||
        (length & (length - 1U)) || !real || !imag || !out_real || !out_imag)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!fvm_port_sync_try_lock(state->sync))
    {
        return FVM_NOT_FOUND;
    }
    const bool success = state->healthy && execute(*state, length, inverse, real, imag, out_real, out_imag);
    if (!success && state->healthy)
    {
        state->api.clFinish(state->queue);
        state->healthy = false;
    }
    fvm_port_sync_unlock(state->sync);
    return success ? FVM_OK : FVM_UNSUPPORTED;
}
#else
/* EN: Build without OpenCL headers keeps the ordinary CPU fallback.
 * RU: Сборка без заголовков OpenCL сохраняет CPU fallback. */
FVM_OpenCLCompute *fvm_opencl_compute_start() { return 0; }

/* EN: No resource exists in this build. / RU: Ресурса нет. */
void fvm_opencl_compute_stop(FVM_OpenCLCompute *) {}

/* EN: Report unavailable, never claim a device. / RU: Нет устройства. */
FVM_Result fvm_opencl_compute_fft(FVM_OpenCLCompute *, unsigned int,
    int, const double *, const double *, double *, double *)
{
    return FVM_UNSUPPORTED;
}
#endif
