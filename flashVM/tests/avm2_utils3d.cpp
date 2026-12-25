/* Copyright (c) 2026 bhgv
 * EN: Check Utils3D reference coordinates and real SWF 10 projection calls in both engines.
 * RU: Сверить эталонные координаты Utils3D и реальные вызовы проекции SWF 10 в обоих движках.
 */
#include "avm2_fixture.hpp"
#include "flashvm/exception.h"
#include "flashvm/execution_mode.h"
#include "flashvm/jit.h"
#include "../src/avm2/utils3d.hpp"
#include <cstdio>
#include <limits>

namespace
{
using namespace avm2_test;
using fvm_avm2::Matrix3DData;
using fvm_avm2::Vector3DData;
using fvm_avm2::project_point;


/* EN: Check the recorded Ruffle utils3d reference coordinates and zero-depth IEEE results.
 * RU: Проверить записанные эталонные координаты Ruffle utils3d и результаты IEEE при нулевой глубине. */
bool numeric()
{
    Matrix3DData matrix;
    for (size_t i = 0; i < 16; ++i)
    {
        matrix.values[i] = static_cast<float>(100 * (i + 1));
    }
    const Vector3DData point = {1, 2, 3, 4};
    const Vector3DData expected = {0.7083333730697632, 0.8055555820465088, 0.9027777910232544, 7200};
    const Vector3DData first = {100, 200, 300, 1};
    const Vector3DData second = {400, 500, 600, 1};
    const Vector3DData a = project_point(matrix, first);
    const Vector3DData b = project_point(matrix, second);
    if (!project_point(matrix, point).equals(expected, true) ||
        a.x != 0.6789529919624329 || a.y != 0.7859686613082886 || 1.0 / a.w != 0.0000017806267806267806 ||
        b.x != 0.6486423015594482 || b.y != 0.7657615542411804 || 1.0 / b.w != 7.802746566791511e-7)
    {
        return false;
    }
    Matrix3DData singular;
    singular.values[15] = 0;
    const Vector3DData zero = {1, -1, 0, 7};
    const Vector3DData divided = project_point(singular, zero);
    return divided.w == 0 && divided.x == std::numeric_limits<double>::infinity() &&
        divided.y == -std::numeric_limits<double>::infinity() && divided.z != divided.z;
}


/* EN: Name the indices shared by ABC strings and qualified names.
 * RU: Задать общие индексы строк и квалифицированных имён ABC. */
enum Name
{
    Log = 1, Utils, Matrix, Point, Vec, Number, Raw, X, Y, Z, W, Length, Fixed, Push,
    Project, Batch, QualifiedName, Numbers, Late, UtilityPackage
};


/* EN: Build one document with a projection matrix where homogeneous w equals input z.
 * RU: Собрать документ с матрицей проекции, где однородная координата w равна исходной z. */
Bytes image(const unsigned char *tail, size_t count)
{
    const unsigned char header[] = {16, 0, 46, 0, 0, 0, 0};
    Bytes abc(header, header + sizeof(header));
    const char *names[] = {"trace", "Utils3D", "Matrix3D", "Vector3D", "Vector", "Number", "rawData",
        "x", "y", "z", "w", "length", "fixed", "push", "projectVector", "projectVectors",
        "getQualifiedClassName", "flash.geom", "__AS3__.vec", "flash.utils"};
    u30(abc, sizeof(names) / sizeof(*names) + 1);
    for (size_t i = 0; i < sizeof(names) / sizeof(*names); ++i)
    {
        string(abc, names[i]);
    }
    const unsigned char spaces[] = {5, 0x16, 0, 0x16, Numbers, 0x16, Late, 0x16, UtilityPackage, 2, 1, 1};
    abc.insert(abc.end(), spaces, spaces + sizeof(spaces));
    u30(abc, Late + 1);
    for (unsigned int i = 1; i < Numbers; ++i)
    {
        const unsigned char space = i >= Utils && i <= Point ? 2 : i == Vec ? 3 : i == QualifiedName ? 4 : 1;
        const unsigned char qname[] = {7, space, static_cast<unsigned char>(i)};
        abc.insert(abc.end(), qname, qname + sizeof(qname));
    }
    const unsigned char script[] = {
        0x1d, Vec, 1, Number, 0x1b, 1, /* Vector.<Number>, public MultinameL. */
        1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1
    };
    abc.insert(abc.end(), script, script + sizeof(script));
    const unsigned char prefix[] = {
        0xd0, 0x30, 0x60, Matrix, 0x42, 0, 0xd5,
        0xd1, 0x66, Raw, 0xd6,
        0xd2, 0x24, 11, 0x24, 1, 0x61, Late,
        0xd2, 0x24, 15, 0x24, 0, 0x61, Late,
        0xd1, 0xd2, 0x61, Raw,
        0x60, Numbers, 0x42, 0, 0xd6,
        0xd2, 0x24, 3, 0x24, 5, 0x24, 2, 0x24, 255, 0x24, 2, 0x24, 252, 0x4f, Push, 6,
        0x60, Numbers, 0x42, 0, 0xd7,
        0x60, Numbers, 0x42, 0, 0x63, 4
    };
    Bytes code(prefix, prefix + sizeof(prefix));
    code.insert(code.end(), tail, tail + count);
    code.push_back(0x47);
    body(abc, 0, 10, 5, 0, 1, &code[0], code.size());
    return movie(abc, 0, false, 10);
}


/* EN: Test the Utils3D gate alone, independent of Matrix3D and Vector names.
 * RU: Проверить версионную границу Utils3D отдельно от имён Matrix3D и Vector. */
bool admission()
{
    const unsigned char header[] = {16, 0, 46, 0, 0, 0, 0, 3};
    Bytes abc(header, header + sizeof(header));
    string(abc, "flash.geom");
    string(abc, "Utils3D");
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
        stats.native_entries == (native ? 1U : 0U) && stats.interpreter_entries == (native ? 0U : 1U) &&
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
        std::fprintf(stderr, "Utils3D mode %d status %d, expected error %d\n", mode, status, error);
        for (size_t i = 0; i < output.lines.size(); ++i)
        {
            std::fprintf(stderr, "%s\n", output.lines[i].c_str());
        }
    }
    fvm_context_destroy(context);
    return ok;
}


/* EN: Check scalar projection, bound call, output growth, fixed destinations, aliases and errors.
 * RU: Проверить проекцию точки, привязанный вызов, рост, фиксированные буферы, совмещение и ошибки. */
bool run(FVM_Runtime *runtime, FVM_ExecutionMode mode)
{
    const unsigned char code[] = {
        0x5d, Log, 0x5d, QualifiedName, 0x60, Utils, 0x46, QualifiedName, 1, 0x4f, Log, 1,
        0x5d, Log, 0x60, Utils, 0x66, Project, 0x66, Length,
        0x60, Utils, 0x66, Batch, 0x66, Length, 0x4f, Log, 2,
        0x60, Utils, 0x66, Project, 0x20, 0xd1,
        0x60, Point, 0x24, 3, 0x24, 5, 0x24, 2, 0x24, 7, 0x42, 4, 0x41, 2, 0xd7,
        0x5d, Log, 0xd3, 0x66, X, 0xd3, 0x66, Y, 0xd3, 0x66, Z, 0xd3, 0x66, W,
        0xd3, 0xb2, Point, 0x4f, Log, 5,
        0x60, Numbers, 0x42, 0, 0xd7,
        0x5d, Log, 0x60, Utils, 0xd1, 0xd2, 0xd3, 0x62, 4, 0x46, Batch, 4, 0x4f, Log, 1,
        0x5d, Log, 0xd3, 0x70, 0x62, 4, 0x70, 0x4f, Log, 2,
        0xd3, 0x24, 44, 0x4f, Push, 1,
        0xd3, 0x26, 0x61, Fixed,
        0x60, Numbers, 0x42, 0, 0x63, 4,
        0x62, 4, 0x24, 10, 0x24, 11, 0x24, 0, 0x24, 12, 0x24, 13, 0x24, 0, 0x24, 99, 0x4f, Push, 7,
        0x62, 4, 0x26, 0x61, Fixed,
        0x60, Utils, 0xd1, 0xd2, 0xd3, 0x62, 4, 0x4f, Batch, 4,
        0x5d, Log, 0xd3, 0x70, 0x62, 4, 0x70, 0x4f, Log, 2,
        0x60, Utils, 0xd1, 0xd2, 0xd2, 0x62, 4, 0x4f, Batch, 4,
        0x5d, Log, 0xd2, 0x70, 0x4f, Log, 1
    };
    const char *expected[] = {
        "flash.geom::Utils3D", "2 4", "1.5 2.5 1 2 true", "undefined",
        "1.5,2.5,0.25,-0.5 0,0,0.5,0,0,-0.25",
        "1.5,2.5,0.25,-0.5,44 10,11,0.5,12,13,-0.25,99", "1.5,2.5,0.25,-0.5,2,-4"
    };
    const unsigned char missing[] = {0x60, Utils, 0xd1, 0x4f, Project, 1};
    const unsigned char absent[] = {0x60, Utils, 0xd1, 0x20, 0x4f, Project, 2};
    const unsigned char wrong[] = {0x60, Utils, 0xd1, 0xd2, 0xd3, 0x56, 0, 0x4f, Batch, 4};
    const unsigned char fixed[] = {0xd3, 0x26, 0x61, Fixed, 0x60, Utils, 0xd1, 0xd2, 0xd3, 0x62, 4, 0x4f, Batch, 4};
    const unsigned char construct[] = {0x60, Utils, 0x42, 0, 0x29};
    return verify(runtime, mode, code, sizeof(code), 0, expected, sizeof(expected) / sizeof(*expected)) &&
        verify(runtime, mode, missing, sizeof(missing), 1063) && verify(runtime, mode, absent, sizeof(absent), 2007) &&
        verify(runtime, mode, wrong, sizeof(wrong), 1034) && verify(runtime, mode, fixed, sizeof(fixed), 1126) &&
        verify(runtime, mode, construct, sizeof(construct), 2012);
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
        std::fprintf(stderr, "Utils3D numeric reference, version gate or startup failed\n");
        return 1;
    }
    const bool ok = run(runtime, FVM_EXECUTION_INTERPRETER) && run(runtime, FVM_EXECUTION_JIT);
    fvm_runtime_destroy(runtime);
    if (ok)
    {
        std::printf("PASS Utils3D numeric, version, 7 traces and 5 faults per mode%s\n",
            fvm_jit_available() ? ", native JIT" : ", interpreter");
    }
    return ok ? 0 : 1;
}
