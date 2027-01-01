/* Copyright (c) 2026 bhgv
 * EN: Check camera reference coefficients and real SWF 10 camera calls in both engines.
 * RU: Сверить эталонные коэффициенты камеры и реальные вызовы SWF 10 в обоих движках.
 */
#include "avm2_fixture.hpp"
#include "../src/core/runtime.hpp"
#include "flashvm/exception.h"
#include "flashvm/execution_mode.h"
#include "flashvm/jit.h"
#include "../src/avm2/perspective.hpp"
#include "../src/avm2/matrix3d_math.hpp"
#include <cstdio>
#include <cmath>

namespace
{
using namespace avm2_test;

using fvm_avm2::Matrix3DData;
using fvm_avm2::ProjectionData;


/* EN: Reference focal lengths from the independent perspective_projection trace.
 * RU: Эталонные фокусные расстояния из независимой трассы perspective_projection. */
bool numeric()
{
    ProjectionData camera;
    const double angles[] = {55, 1, 100, 179};
    const double focuses[] = {480.24554443359375, 28647.1640625, 209.77491760253906, 2.1817169189453125};
    if (camera.degrees != 55 || camera.x != 250 || camera.y != 250)
    {
        return false;
    }
    camera.x = -12.75;
    camera.y = 34.25;
    for (size_t i = 0; i < sizeof(angles) / sizeof(*angles); ++i)
    {
        camera.degrees = angles[i];
        Matrix3DData matrix;
        camera.matrix(matrix);
        const double focal = matrix.values[0];
        if (std::fabs(focal - focuses[i]) > focuses[i] * 1e-6 ||
            matrix.values[5] != focal || matrix.values[10] != 1 ||
            matrix.values[11] != 1 || matrix.values[15] != 0)
        {
            return false;
        }
        for (size_t j = 0; j < 16; ++j)
        {
            if (j != 0 && j != 5 && j != 10 && j != 11 && matrix.values[j] != 0)
            {
                return false;
            }
        }
    }
    return true;
}


/* EN: Name the shared ABC pool indices.
 * RU: Именовать общие индексы пула ABC. */
enum Name
{
    Log = 1, Camera, Center, Field, Focus, Matrix, X, Y, Point, Raw, Late, Geometry
};


/* EN: Build a SWF initializer with one standalone camera.
 * RU: Собрать инициализатор SWF с отдельной камерой. */
Bytes image(const unsigned char *tail, size_t count)
{
    const unsigned char header[] = {16, 0, 46, 0, 0, 0, 0};
    Bytes abc(header, header + sizeof(header));
    const char *names[] = {"trace", "PerspectiveProjection", "projectionCenter", "fieldOfView",
        "focalLength", "toMatrix3D", "x", "y", "Point", "rawData", "late", "flash.geom"};
    u30(abc, sizeof(names) / sizeof(*names) + 1);
    for (size_t i = 0; i < sizeof(names) / sizeof(*names); ++i)
    {
        string(abc, names[i]);
    }
    const unsigned char spaces[] = {3, 0x16, 0, 0x16, Geometry, 2, 1, 1};
    abc.insert(abc.end(), spaces, spaces + sizeof(spaces));
    u30(abc, Late + 1);
    for (unsigned int i = 1; i < Late; ++i)
    {
        const unsigned char space = i == Camera || i == Point ? 2 : 1;
        const unsigned char qname[] = {7, space, static_cast<unsigned char>(i)};
        abc.insert(abc.end(), qname, qname + sizeof(qname));
    }
    const unsigned char script[] = {0x1b, 1, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1};
    abc.insert(abc.end(), script, script + sizeof(script));
    const unsigned char prefix[] = {0xd0, 0x30, 0x60, Camera, 0x42, 0, 0xd5};
    Bytes code(prefix, prefix + sizeof(prefix));
    code.insert(code.end(), tail, tail + count);
    code.push_back(0x47);
    body(abc, 0, 8, 4, 0, 1, &code[0], code.size());
    return movie(abc, 0, false, 10);
}
/* EN: Test the PerspectiveProjection gate independently of Matrix3D.
 * RU: Проверить версионную границу PerspectiveProjection независимо от Matrix3D. */
bool admission()
{
    const unsigned char header[] = {16, 0, 46, 0, 0, 0, 0, 3};
    Bytes abc(header, header + sizeof(header));
    string(abc, "flash.geom");
    string(abc, "PerspectiveProjection");
    const unsigned char pool[] = {2, 0x16, 1, 1, 2, 7, 1, 2, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1};
    abc.insert(abc.end(), pool, pool + sizeof(pool));
    const unsigned char code[] = {0xd0, 0x30, 0x60, 1, 0x29, 0x47};
    body(abc, 0, 1, 1, 0, 1, code, sizeof(code));
    const Bytes old = movie(abc, 0, false, 9);
    const Bytes current = movie(abc, 0, false, 10);
    FVM_SWFInfo info;
    info.struct_size = sizeof(info);
    return fvm_swf_inspect(&old[0], old.size(), &info) == FVM_UNSUPPORTED &&
        fvm_swf_inspect(&current[0], current.size(), &info) == FVM_OK;
}


/* EN: Require an actual interpreter or JIT entry and compare the selected trace or exception.
 * RU: Требовать фактического входа в интерпретатор или JIT и сверить трассу либо исключение. */
bool verify(FVM_Runtime *runtime, FVM_ExecutionMode mode, const unsigned char *code, size_t count,
            int error, const char *const *expected = 0, size_t lines = 0)
{
    const Bytes swf = image(code, count);
    FVM_Context *context = 0;
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    const bool native = mode == FVM_EXECUTION_JIT && fvm_jit_available();
    Trace output;
    FVM_Result status = FVM_ERROR;
    bool ok = fvm_context_create(runtime, &context) == FVM_OK &&
        fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        (status = first_frame(swf, output, context)) == (error ? FVM_EXCEPTION : FVM_OK) &&
        fvm_execution_get_stats(context, &stats) == FVM_OK && !stats.fallbacks &&
        stats.native_entries == (native ? 1U + context->execution_mode.abc_register_regions : 0U) &&
        stats.interpreter_entries == (native ? 0U : 1U) &&
        output.lines.size() == lines;
    if (ok && error)
    {
        FVM_Value exception, id;
        ok = fvm_exception_get(context, &exception) == FVM_OK && exception.type == FVM_VALUE_OBJECT &&
            fvm_object_get(context, exception.object, "errorID", &id) == FVM_OK &&
            id.type == FVM_VALUE_NUMBER && id.number == error;
    }
    for (size_t i = 0; ok && i < lines; ++i)
    {
        ok = output.lines[i] == expected[i];
    }
    if (!ok)
    {
        std::fprintf(stderr, "PerspectiveProjection mode %d status %d, expected error %d\n", mode, status, error);
        for (size_t i = 0; i < output.lines.size(); ++i)
        {
            std::fprintf(stderr, "%s\n", output.lines[i].c_str());
        }
    }
    fvm_context_destroy(context);
    return ok;
}



/* EN: Exercise both reads and writes, matrix ownership, bound calls and errors.
 * RU: Проверить чтение и запись, владение матрицами, привязанные вызовы и ошибки. */
bool run(FVM_Runtime *runtime, FVM_ExecutionMode mode)
{
    const unsigned char code[] = {
        0x5d, Log, 0xd1, 0x66, Field, 0xd1, 0x66, Center, 0x66, X,
        0xd1, 0x66, Center, 0x66, Y, 0x4f, Log, 3,
        0x60, Point, 0x24, 253, 0x24, 7, 0x42, 2, 0xd6,
        0xd1, 0xd2, 0x61, Center,
        0xd2, 0x24, 33, 0x61, X,
        0xd1, 0x66, Center, 0xd7,
        0xd3, 0x24, 88, 0x61, Y,
        0x5d, Log, 0xd1, 0x66, Center, 0x66, X, 0xd1, 0x66, Center, 0x66, Y, 0x4f, Log, 2,
        0xd1, 0x24, 90, 0x61, Field,
        0x5d, Log, 0xd1, 0x66, Focus, 0x4f, Log, 1,
        0xd1, 0x46, Matrix, 0, 0xd6,
        0xd1, 0x24, 100, 0x61, Focus,
        0xd1, 0x66, Matrix, 0x20, 0x41, 0, 0xd7,
        0x5d, Log, 0xd2, 0x66, Raw, 0x24, 0, 0x66, Late,
        0xd3, 0x66, Raw, 0x24, 0, 0x66, Late,
        0xd2, 0xd3, 0xac, 0x4f, Log, 3
    };
    const char *expected[] = {"55 250 250", "-3 7", "250", "250 100 false"};
    const unsigned char null_center[] = {0xd1, 0x20, 0x61, Center};
    const unsigned char wrong_center[] = {0xd1, 0x24, 1, 0x61, Center};
    const unsigned char zero_angle[] = {0xd1, 0x24, 0, 0x61, Field};
    const unsigned char zero_focus[] = {0xd1, 0x24, 0, 0x61, Focus};
    const unsigned char bad_call[] = {0xd1, 0x24, 1, 0x4f, Matrix, 1};
    const unsigned char bad_new[] = {0x60, Camera, 0x24, 1, 0x42, 1, 0x29};
    return verify(runtime, mode, code, sizeof(code), 0, expected, sizeof(expected) / sizeof(*expected)) &&
        verify(runtime, mode, null_center, sizeof(null_center), 2007) &&
        verify(runtime, mode, wrong_center, sizeof(wrong_center), 1034) &&
        verify(runtime, mode, zero_angle, sizeof(zero_angle), 2182) &&
        verify(runtime, mode, zero_focus, sizeof(zero_focus), 2186) &&
        verify(runtime, mode, bad_call, sizeof(bad_call), 1063) &&
        verify(runtime, mode, bad_new, sizeof(bad_new), 1063);
}
}
/* EN: Exercise both engines and numeric cases. / RU: Проверить оба движка и числовые случаи. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (!numeric() || !admission() || fvm_config_init(&config) != FVM_OK ||
        fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        std::fprintf(stderr, "PerspectiveProjection numeric reference, version gate or startup failed\n");
        return 1;
    }
    const bool ok = run(runtime, FVM_EXECUTION_INTERPRETER) && run(runtime, FVM_EXECUTION_JIT);
    fvm_runtime_destroy(runtime);
    if (ok)
    {
        std::printf("PASS PerspectiveProjection numeric, version, 4 traces and 6 faults per mode%s\n",
            fvm_jit_available() ? ", native JIT" : ", interpreter");
    }
    return ok ? 0 : 1;
}
