/* Copyright (c) 2026 bhgv
 * EN: Source-only ABC test for retained model upload, camera, depth and renderer policy.
 * RU: Тест ABC из исходников: сохранённая модель, камера, глубина и политика вывода.
 */
#include "avm2_fixture.hpp"
#include "../src/avm2/bitmap_model_wire.hpp"
#include "../src/core/runtime.hpp"
#include "flashvm/execution_mode.h"
#include "flashvm/stage3d_renderer.h"
#include "flashvm/jit.h"
#include <cstdio>
#include <cstdlib>

namespace
{
using namespace avm2_test;

#include "avm2_model_wire.inc"


/* EN: Create an eager SWF 9 without ASC, with two overlapping colored triangles.
 * RU: Собрать SWF 9 без ASC с двумя перекрывающимися цветными треугольниками. */
Bytes preview_movie()
{
    const unsigned char header[] = {16,0,46,0,3,0x80,0x80,0xfc,0x07,0x80,0xfe,0x03,1,1};
    Bytes abc(header, header+sizeof(header));
    const char *names[] = {"trace","BitmapData","setModel3D","drawModel3D","getPixel","getPixel32","flash.display","clone"};
    u30(abc, sizeof(names)/sizeof(*names)+1);
    for (size_t i = 0; i < sizeof(names)/sizeof(*names); ++i)
    {
        string(abc, names[i]);
    }
    const unsigned char declarations[] = {
        3, 0x16,0, 0x16,7, 0, /* Public and flash.display namespaces. */
        8, 7,1,1, 7,2,2, 7,1,3, 7,1,4, 7,1,5, 7,1,6, 7,1,8,
        1,0,0,0,0, 0,0,1,0,0,1 /* One eager script. */
    };
    abc.insert(abc.end(), declarations, declarations+sizeof(declarations));
    const unsigned char code[] = {
        0xd0,0x30,
        0x60,2,0x24,32,0x24,32,0x26,0x24,0,0x42,4,0xd5, /* image=new BitmapData(32,32,true,0) */
        0x5d,1,0xd1,
        0x24,0xff,0x24,0xff,0x24,0,0x56,3,
        0x24,1,0x24,0xff,0x24,0,0x56,3,
        0x24,0,0x24,1,0x24,0,0x56,3,
        0x24,0xff,0x24,0xff,0x24,1,0x56,3,
        0x24,1,0x24,0xff,0x24,1,0x56,3,
        0x24,0,0x24,1,0x24,1,0x56,3,0x56,6, /* points */
        0x24,0,0x24,1,0x24,2,0x2d,1,0x56,4, /* red */
        0x24,3,0x24,4,0x24,5,0x2d,2,0x56,4, /* green */
        0x24,0,0x24,1,0x24,2,0x2d,1,0x56,4,
        0x24,3,0x24,4,0x24,5,0x2d,2,0x56,4,0x56,4, /* Shared indices; same visible faces. */
        0x46,3,2,0x4f,1,1, /* trace setModel3D */
        0x5d,1,0xd1,0x24,0,0x24,0,0x24,8,0x24,16,0x24,16,0x56,5,0x46,4,1,0x4f,1,1,
        0x5d,1,0xd1,0x24,16,0x24,16,0x46,5,2,0x4f,1,1, /* nearer green */
        0x5d,1,0xd1,0x24,0,0x24,0,0x46,6,2,0x4f,1,1, /* transparent corner */
        0x5d,1,0xd1,0x24,0,0x24,0,0x24,8,0x24,24,0x24,16,0x56,5,0x46,4,1,0x4f,1,1,
        0x5d,1,0xd1,0x24,24,0x24,16,0x46,5,2,0x4f,1,1, /* pan without upload */
        0x5d,1,0xd1,0x24,8,0x24,16,0x46,6,2,0x4f,1,1, /* old position clear */
        0x5d,1,0xd1,0x56,0,0x24,0,0x56,1,0x46,3,2,0x4f,1,1, /* invalid model */
        0x5d,1,0xd1,0x24,0,0x24,0,0x24,0,0x24,16,0x24,16,0x56,5,0x46,4,1,0x4f,1,1,
        0x5d,1,0xd1,0x24,24,0x24,16,0x46,5,2,0x4f,1,1, /* invalid camera leaves pixels */
        0x5d,1,0xd1,0x24,0,0x24,0,0x24,8,0x24,24,0x24,16,0x56,5,0x26,0x46,4,2,0x4f,1,1, /* wire */
        0x5d,1,0xd1,0x24,24,0x24,16,0x46,5,2,0x4f,1,1, /* clear on GL, unchanged CPU */
        0x5d,1,0xd1,0x24,0,0x24,0,0x24,8,0x24,24,0x24,16,0x56,5,0x27,0x46,4,2,0x4f,1,1, /* explicit solid */
        0x5d,1,0xd1,0x24,24,0x24,16,0x46,5,2,0x4f,1,1,
        0xd1,0x46,7,0,0xd6, /* clone shares revision until new upload */
        0x5d,1,0xd2,0x24,0,0x24,0,0x24,8,0x24,24,0x24,16,0x56,5,0x46,4,1,0x4f,1,1,
        0x5d,1,0xd2,0x24,24,0x24,16,0x46,5,2,0x4f,1,1,
        0x5d,1,0xd2,
        0x24,0xff,0x24,0xff,0x24,0,0x56,3,
        0x24,1,0x24,0xff,0x24,0,0x56,3,
        0x24,0,0x24,1,0x24,0,0x56,3,
        0x24,0xff,0x24,0xff,0x24,1,0x56,3,
        0x24,1,0x24,0xff,0x24,1,0x56,3,
        0x24,0,0x24,1,0x24,1,0x56,3,0x56,6,
        0x24,0,0x24,1,0x24,2,0x2d,2,0x56,4,
        0x24,3,0x24,4,0x24,5,0x2d,1,0x56,4,0x56,2, /* red now near */
        0x46,3,2,0x4f,1,1,
        0x5d,1,0xd2,0x24,0,0x24,0,0x24,8,0x24,24,0x24,16,0x56,5,0x46,4,1,0x4f,1,1,
        0x5d,1,0xd2,0x24,24,0x24,16,0x46,5,2,0x4f,1,1,
        0x5d,1,0xd1,0x24,0,0x24,0,0x24,8,0x24,24,0x24,16,0x56,5,0x46,4,1,0x4f,1,1,
        0x5d,1,0xd1,0x24,24,0x24,16,0x46,5,2,0x4f,1,1, /* original green */
        0x5d,1,0xd1,0x56,0,0x56,0,0x46,3,2,0x4f,1,1, /* release */
        0x5d,1,0xd1,0x24,0,0x24,0,0x24,8,0x24,16,0x24,16,0x56,5,0x46,4,1,0x4f,1,1,
        0x47
    };
    body(abc, 0, 20, 3, 0, 1, code, sizeof(code));
    return movie(abc, 0);
}


/* EN: Run the same bytecode on each available engine and renderer. Pixel shade
 * may differ by one RGB level across floating point implementations.
 * RU: Выполнить один ABC обоими движками и рендерерами. Допустить один уровень RGB. */
bool verify(FVM_Runtime *runtime, FVM_ExecutionMode mode, int policy, const char *path)
{
    FVM_Context *context = 0;
    if (fvm_context_create(runtime, &context) != FVM_OK)
    {
        return false;
    }
    Trace trace;
    const Bytes swf = preview_movie();
    const bool ready = fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        fvm_stage3d_set_renderer(context, policy) == FVM_OK;
    const FVM_Result result = ready ? first_frame(swf, trace, context) : FVM_ERROR;
    FVM_Stage3DRendererInfo info = {};
    info.struct_size = sizeof(info);
    const bool cpu = policy == FVM_STAGE3D_CPU;
    const char *expected[] = {"true",path,"57344","0",path,"57344","0","false","0","57344",
        cpu ? "0" : path,cpu ? "57344" : "0",path,"57344",path,"57344","true",path,"14680064",path,"57344","true","0"};
    bool ok = result == FVM_OK && trace.lines.size() == sizeof(expected)/sizeof(*expected);
    for (size_t i = 0; ok && i < trace.lines.size(); ++i)
    {
        if (i == 2 || i == 5 || i == 9 || (cpu && i == 11) || i == 13 || i == 15 || i == 20)
        {
            const unsigned long pixel = std::strtoul(trace.lines[i].c_str(), 0, 10);
            ok = pixel >= 57088UL && pixel <= 57600UL && pixel % 256UL == 0;
        }
        else if (i == 18)
        {
            const unsigned long pixel = std::strtoul(trace.lines[i].c_str(), 0, 10);
            ok = pixel >= 223UL*65536UL && pixel <= 225UL*65536UL && pixel % 65536UL == 0;
        }
        else
        {
            ok = trace.lines[i] == expected[i];
        }
    }
    if (ok)
    {
        ok = fvm_stage3d_mesh_renderer_info(context, &info) == FVM_OK &&
            (policy == FVM_STAGE3D_CPU ? info.cpu_draws == 6 && !info.gles_draws :
             info.gles_draws == 7 && !info.cpu_draws);
    }
    if (ok)
    {
        FVM_Stage3DHostState &host = context->stage3d_host;
        ok = host.preview_revision == 2 &&
            (cpu ? !host.preview_rgba_growths && !host.preview_rgba.capacity() :
             host.preview_rgba_growths == 1 && host.preview_rgba.size() == 32U*32U*4U);
        ok = ok && fvm_stage3d_set_renderer(context, FVM_STAGE3D_AUTO) == FVM_OK &&
            !host.preview_rgba.capacity();
        const size_t growths = host.preview_rgba_growths;
        host.prepare_preview_rgba(16);
        const unsigned char *scratch = host.preview_rgba.begin();
        host.prepare_preview_rgba(16);
        ok = ok && host.preview_rgba.begin() == scratch && host.preview_rgba_growths == growths+1;
        host.prepare_preview_rgba(4);
        ok = ok && host.preview_rgba.size() == 4 && host.preview_rgba.capacity() == 4 &&
            host.preview_rgba_growths == growths+2;
        host.release_preview_rgba();
        host.preview_revision = static_cast<uint64_t>(-1)-1;
        ok = ok && host.next_preview_revision() == static_cast<uint64_t>(-1) &&
            host.next_preview_revision() == 0 && host.next_preview_revision() == 0;
    }
    if (!ok)
    {
        std::fprintf(stderr, "Preview mode %d policy %d result %d\n", mode, policy, result);
        for (size_t i = 0; i < trace.lines.size(); ++i)
        {
            std::fprintf(stderr, "%s\n", trace.lines[i].c_str());
        }
    }
    else
    {
        std::printf("Preview mode %d: %s (%s), GPU=%lu CPU=%lu\n",
            mode, info.renderer, info.status, info.gles_draws, info.cpu_draws);
    }
    fvm_context_destroy(context);
    return ok;
}
}


/* EN: Always test reference; exercise actual EGL even when it is software.
 * RU: Всегда проверить CPU; проверить настоящий EGL даже на программном драйвере. */
int main()
{
    if (!wire_pixels())
    {
        std::fprintf(stderr, "CPU wire clipping or pixel mismatch\n");
        return 1;
    }
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    FVM_Stage3DRendererInfo info = {};
    info.struct_size = sizeof(info);
    const bool gl = fvm_stage3d_probe_renderer(FVM_STAGE3D_ALLOW_SOFTWARE_GL, &info) == FVM_OK && info.gles;
    const FVM_ExecutionMode modes[] = {FVM_EXECUTION_INTERPRETER,FVM_EXECUTION_JIT};
    bool ok = true;
    for (unsigned int i = 0; ok && i < (fvm_jit_available() ? 2U : 1U); ++i)
    {
        ok = verify(runtime, modes[i], FVM_STAGE3D_CPU, "1");
        if (ok && gl)
        {
            ok = verify(runtime, modes[i], FVM_STAGE3D_ALLOW_SOFTWARE_GL, info.hardware ? "3" : "2");
        }
    }
    fvm_runtime_destroy(runtime);
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
