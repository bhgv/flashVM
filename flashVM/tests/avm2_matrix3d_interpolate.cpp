/* Copyright (c) 2026 bhgv
 * EN: Check Matrix3D interpolation numerically and with SWF 10 calls in both engines.
 * RU: Проверить интерполяцию Matrix3D численно и вызовами SWF 10 в обоих движках.
 */
#include "avm2_fixture.hpp"
#include "flashvm/exception.h"
#include "flashvm/execution_mode.h"
#include "flashvm/jit.h"
#include "../src/avm2/matrix3d.hpp"
#include "../src/core/runtime.hpp"
#include <cmath>
#include <cstdio>
#include <limits>

namespace
{
using namespace avm2_test;
using fvm_avm2::Matrix3DData;
using fvm_avm2::Vector3DData;
using fvm_avm2::matrix3d_interpolate;


/* EN: Match all coefficients of matrix to a unit Z rotation with the expected cosine and sine.
 * RU: Сверить все элементы matrix с поворотом вокруг Z по ожидаемым косинусу и синусу. */
bool rotation(const Matrix3DData &matrix, double cosine, double sine)
{
    const double expected[] = {cosine, sine, 0, 0, -sine, cosine, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
    for (size_t i = 0; i < sizeof(expected) / sizeof(*expected); ++i)
    {
        if (!(std::fabs(matrix.values[i] - expected[i]) < 0.000001))
        {
            return false;
        }
    }
    return true;
}


/* EN: Check the recorded matrix3d_interpolate midpoints, shortest arc and singular basis.
 * RU: Сверить эталонные середины matrix3d_interpolate, короткую дугу и вырожденный базис. */
bool numeric()
{
    const Vector3DData z = {0, 0, 1, 0};
    const Vector3DData origin = {0, 0, 0, 0};
    const Vector3DData scale = {3, 5, 7, 0};
    const Vector3DData two = {2, 2, 2, 0};
    const Vector3DData four = {4, 4, 4, 0};
    Matrix3DData a, b, out;
    b.scale(scale, false);
    if (!matrix3d_interpolate(a, b, 0.5, out) || !rotation(out, 1, 0))
    {
        return false;
    }
    b = Matrix3DData();
    b.rotate(90, z, origin, false);
    if (!matrix3d_interpolate(a, b, 0.5, out) || !rotation(out, 0.707107, 0.707107) ||
        !matrix3d_interpolate(a, b, 1, out) || !rotation(out, 0, 1))
    {
        return false;
    }
    a.scale(two, false);
    b.scale(four, false);
    if (!matrix3d_interpolate(a, b, 0.5, a) || !rotation(a, 0.529999, 0.847998))
    {
        return false;
    }
    a = Matrix3DData();
    b = Matrix3DData();
    a.rotate(179, z, origin, false);
    b.rotate(-179, z, origin, false);
    if (!matrix3d_interpolate(a, b, 0.5, b) || !rotation(b, -1, 0))
    {
        return false;
    }
    a = Matrix3DData();
    b = Matrix3DData();
    a.rotate(100, z, origin, false);
    b.rotate(-100, z, origin, false);
    if (!matrix3d_interpolate(a, b, 0.5, out) || !rotation(out, -1, 0))
    {
        return false;
    }
    for (size_t i = 0; i < FVM_MATRIX3D_ELEMENTS; ++i)
    {
        a.values[i] = 0;
    }
    return matrix3d_interpolate(a, a, 0.5, a) && std::fabs(a.determinant() - 1) < 0.000001 &&
        !matrix3d_interpolate(a, b, std::numeric_limits<double>::quiet_NaN(), out) && rotation(out, -1, 0);
}


/* EN: Share the indices of names and constant strings in the ABC pool.
 * RU: Использовать общие индексы имён и строк констант ABC. */
enum Name
{
    Log = 1,    /* trace */
    Matrix,     /* flash.geom.Matrix3D */
    Interp,     /* interpolate */
    To,         /* interpolateTo */
    Translate,  /* appendTranslation */
    Position,   /* position */
    Length,     /* length */
    Package     /* flash.geom */
};


/* EN: Set up source and target matrices before count bytes of tail in a SWF 10 script.
 * RU: Подготовить обе матрицы перед count байтами tail в сценарии SWF 10. */
Bytes image(const unsigned char *tail, size_t count)
{
    const unsigned char header[] = {16, 0, 46, 0, 0, 0, 0};
    Bytes abc(header, header + sizeof(header));
    const char *names[] = {"trace", "Matrix3D", "interpolate", "interpolateTo", "appendTranslation",
        "position", "length", "flash.geom"};
    u30(abc, sizeof(names) / sizeof(*names) + 1);
    for (size_t i = 0; i < sizeof(names) / sizeof(*names); ++i)
    {
        string(abc, names[i]);
    }
    const unsigned char spaces[] = {3, 0x16, 0, 0x16, Package, 1, Package};
    abc.insert(abc.end(), spaces, spaces + sizeof(spaces));
    for (unsigned int i = 1; i < Package; ++i)
    {
        const unsigned char space = i == Matrix ? 2 : 1;
        const unsigned char qname[] = {7, space, static_cast<unsigned char>(i)};
        abc.insert(abc.end(), qname, qname + sizeof(qname));
    }
    const unsigned char script[] = {1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1};
    abc.insert(abc.end(), script, script + sizeof(script));
    const unsigned char prefix[] = {
        0xd0, 0x30, 0x60, Matrix, 0x42, 0, 0xd5, 0x60, Matrix, 0x42, 0, 0xd6,
        0xd2, 0x24, 10, 0x24, 20, 0x24, 30, 0x4f, Translate, 3
    };
    Bytes code(prefix, prefix + sizeof(prefix));
    code.insert(code.end(), tail, tail + count);
    code.push_back(0x47);
    body(abc, 0, 8, 4, 0, 1, &code[0], code.size());
    return movie(abc, 0, false, 10);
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
        std::fprintf(stderr, "Matrix3D interpolation mode %d status %d, expected error %d\n", mode, status, error);
        for (size_t i = 0; i < output.lines.size(); ++i)
        {
            std::fprintf(stderr, "%s\n", output.lines[i].c_str());
        }
    }
    fvm_context_destroy(context);
    return ok;
}


/* EN: Compare bound and direct calls, aliasing and argument errors for mode on runtime.
 * RU: Сверить привязанные и прямые вызовы, совмещение и ошибки аргументов в режиме mode на runtime. */
bool run(FVM_Runtime *runtime, FVM_ExecutionMode mode)
{
    const unsigned char code[] = {
        0x5d, Log, 0x60, Matrix, 0x66, Interp, 0x66, Length, 0xd1, 0x66, To, 0x66, Length, 0x4f, Log, 2,
        0x60, Matrix, 0x66, Interp, 0x20, 0xd1, 0xd2, 0x24, 1, 0x24, 2, 0xa3, 0x41, 3, 0xd7,
        0x5d, Log, 0xd3, 0x66, Position, 0x70, 0xd3, 0xb2, Matrix, 0xd3, 0xd1, 0xac, 0xd3, 0xd2, 0xac, 0x4f, Log, 4,
        0x5d, Log, 0xd1, 0x66, Position, 0x70, 0xd2, 0x66, Position, 0x70, 0x4f, Log, 2,
        0x5d, Log, 0xd1, 0xd2, 0x24, 1, 0x24, 4, 0xa3, 0x46, To, 2, 0xd1, 0x66, Position, 0x70, 0x4f, Log, 2,
        0xd1, 0x66, To, 0x20, 0xd1, 0x24, 1, 0x41, 2, 0x29,
        0x5d, Log, 0xd1, 0x66, Position, 0x70, 0xd2, 0x66, Position, 0x70, 0x4f, Log, 2
    };
    const char *expected[] = {
        "3 2", "Vector3D(5, 10, 15) true false false", "Vector3D(0, 0, 0) Vector3D(10, 20, 30)",
        "undefined Vector3D(2.5, 5, 7.5)", "Vector3D(2.5, 5, 7.5) Vector3D(10, 20, 30)"
    };
    const unsigned char from[] = {0x60, Matrix, 0x20, 0xd2, 0x24, 0, 0x4f, Interp, 3};
    const unsigned char to[] = {0x60, Matrix, 0xd1, 0x20, 0x24, 0, 0x4f, Interp, 3};
    const unsigned char absent[] = {0xd1, 0x20, 0x24, 0, 0x4f, To, 2};
    const unsigned char wrong[] = {0xd1, 0x56, 0, 0x24, 0, 0x4f, To, 2};
    const unsigned char few[] = {0x60, Matrix, 0xd1, 0xd2, 0x4f, Interp, 2};
    const unsigned char many[] = {0xd1, 0xd2, 0x24, 1, 0x24, 1, 0x4f, To, 3};
    return verify(runtime, mode, code, sizeof(code), 0, expected, sizeof(expected) / sizeof(*expected)) &&
        verify(runtime, mode, from, sizeof(from), 2007) && verify(runtime, mode, to, sizeof(to), 2007) &&
        verify(runtime, mode, absent, sizeof(absent), 2007) && verify(runtime, mode, wrong, sizeof(wrong), 1034) &&
        verify(runtime, mode, few, sizeof(few), 1063) && verify(runtime, mode, many, sizeof(many), 1063);
}
}


/* EN: Report numeric failures or SWF 10 divergence in either engine.
 * RU: Сообщить о числовой ошибке либо расхождении SWF 10 в одном из движков. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (!numeric() || fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        std::fprintf(stderr, "Matrix3D interpolation numeric reference or startup failed\n");
        return 1;
    }
    const bool ok = run(runtime, FVM_EXECUTION_INTERPRETER) && run(runtime, FVM_EXECUTION_JIT);
    fvm_runtime_destroy(runtime);
    if (ok)
    {
        std::printf("PASS Matrix3D interpolation numeric, 5 traces and 6 faults per mode%s\n",
            fvm_jit_available() ? ", native JIT" : ", interpreter");
    }
    return ok ? 0 : 1;
}
