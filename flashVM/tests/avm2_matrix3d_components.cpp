/* Copyright (c) 2026 bhgv
 * EN: Exercise Matrix3D component conversion and Orientation3D with SWF 10 bytecode.
 * RU: Проверить преобразование компонент Matrix3D и Orientation3D байткодом SWF 10.
 */
#include "avm2_fixture.hpp"
#include "flashvm/exception.h"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/jit.h"
#include "../src/avm2/domain_resource.hpp"
#include "../src/avm2/matrix3d_components.hpp"
#include "../src/avm2/vector3d.hpp"
#include "../src/avm2/vector_value.hpp"
#include "../src/core/runtime.hpp"
#include <cmath>
#include <cstdio>

namespace
{
using namespace avm2_test;
using fvm_avm2::Matrix3DData;
using fvm_avm2::Matrix3DComponents;
using fvm_avm2::Vector3DData;


/* EN: Check all homogeneous coefficients including the translation and last row.
 * RU: Сверить все однородные коэффициенты, включая перенос и последнюю строку. */
bool equal(const Matrix3DData &first, const Matrix3DData &second)
{
    for (size_t i = 0; i < 16; ++i)
    {
        if (!(std::fabs(first.values[i] - second.values[i]) < 1e-5))
        {
            return false;
        }
    }
    return true;
}


/* EN: Rebuild a reference transform in every style and compare its full effect.
 * RU: Восстановить эталонное преобразование в каждой форме и сравнить все коэффициенты. */
bool round_trip(const Matrix3DData &reference)
{
    const fvm_avm2::OrientationStyle styles[] = {
        fvm_avm2::EulerAngles, fvm_avm2::AxisAngle, fvm_avm2::Quaternion
    };
    for (size_t i = 0; i < 3; ++i)
    {
        Matrix3DComponents components;
        Matrix3DData rebuilt;
        matrix3d_decompose(reference, styles[i], components);
        if (!matrix3d_recompose(rebuilt, styles[i], components) || !equal(reference, rebuilt))
        {
            std::fprintf(stderr, "Matrix3D round trip failed for orientation %lu\n", static_cast<unsigned long>(i));
            return false;
        }
    }
    return true;
}


/* EN: Check radians, column scales, reflection, gimbal lock, collapse and quaternion recovery.
 * RU: Проверить радианы, масштабы, отражение, совпадение осей, вырождение и восстановление. */
bool numeric()
{
    const Matrix3DComponents parts = {{-1.25, 4.125, 7.5, 5}, {4, 5, 6, 0}, {7, 8, 9, 0}};
    const double spatial[] = {1.9065481, -0.5548173, 6.7124701, 4.1133842, -6.643084, -1.7174101,
        7.3196278, 4.9637079, -1.6687258};
    Matrix3DData matrix;
    if (!matrix3d_recompose(matrix, fvm_avm2::EulerAngles, parts) || !round_trip(matrix))
    {
        return false;
    }
    for (size_t i = 0; i < 9; ++i)
    {
        if (!(std::fabs(matrix.values[i / 3 * 4 + i % 3] - spatial[i]) < 1e-5))
        {
            return false;
        }
    }
    const Vector3DData origin = {0, 0, 0, 0};
    const Vector3DData axes[] = {{1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 1, 0}, {2, -3, 5, 0}};
    const Vector3DData scale = {-2.5, 0.25, 4.5, 0};
    const Vector3DData expected = {2.5, 0.25, -4.5, 0};
    const double angles[] = {0, -90, 90, 180, -179.9, 47.25};
    for (size_t a = 0; a < 4; ++a)
    {
        for (size_t r = 0; r < 6; ++r)
        {
            Matrix3DData reference;
            reference.scale(scale, false);
            reference.rotate(angles[r], axes[a], origin, false);
            reference.set_position(parts.position);
            Matrix3DComponents actual;
            matrix3d_decompose(reference, fvm_avm2::EulerAngles, actual);
            if (!actual.scale.near_equals(expected, 1e-5, false) ||
                !actual.position.equals(parts.position, false) || actual.position.w != 0 || !round_trip(reference))
            {
                return false;
            }
        }
    }
    const Vector3DData collapsed[] = {{0, 0, 0, 0}, {0, -2, 1.5, 0}, {2, 0, -1, 0}, {2, 1, 0, 0}};
    for (size_t i = 0; i < 4; ++i)
    {
        Matrix3DData reference;
        reference.scale(collapsed[i], false);
        reference.rotate(73, axes[3], origin, false);
        if (!round_trip(reference))
        {
            return false;
        }
    }
    Matrix3DData shear;
    shear.rotate(1, axes[1], origin, false);
    const Vector3DData factors = {0.5, 3, 2, 0};
    shear.scale(factors, false);
    Matrix3DComponents extracted;
    matrix3d_decompose(shear, fvm_avm2::EulerAngles, extracted);
    if (std::fabs(extracted.scale.x - 0.50114089) > 1e-6 ||
        std::fabs(extracted.scale.z - 1.99544692) > 1e-6 || std::fabs(extracted.rotation.y - 0.06970713) > 1e-6)
    {
        return false;
    }
    Matrix3DData raw;
    raw.scale(origin, false);
    const Vector3DData zero_block = {0, 0, 1, 0};
    if (!matrix3d_raw_quaternion(raw).equals(zero_block, true))
    {
        return false;
    }
    Matrix3DComponents invalid = parts;
    invalid.rotation = origin;
    const Matrix3DData saved = matrix;
    if (matrix3d_recompose(matrix, fvm_avm2::Quaternion, invalid) || !equal(saved, matrix))
    {
        return false;
    }
    invalid.rotation.w = 1;
    return matrix3d_recompose(matrix, fvm_avm2::Quaternion, invalid) && matrix.determinant() == 504;
}


/* EN: Name the fixed indices of the independent ABC fixture.
 * RU: Обозначить фиксированные индексы независимого тестового ABC. */
enum Name
{
    Log = 1, Matrix, Point, Vec, Orientation, Euler, Axis, Quat, Split, Join, Scale, Translate, Rotate,
    AxisZ, X, Y, Z, W, Length, Det, Position, Identity, Transform, Holder, Bad, Spatial, Late
};


/* EN: Build one initializer with a Vector.<Vector3D> global and a public variable name.
 * RU: Создать инициализатор с глобальным Vector.<Vector3D> и открытым вычисляемым именем. */
Bytes image(const unsigned char *instructions, size_t count)
{
    const unsigned char header[] = {16, 0, 46, 0, 0, 0, 0};
    Bytes abc(header, header + sizeof(header));
    const char *names[] = {"trace", "Matrix3D", "Vector3D", "Vector", "Orientation3D",
        "EULER_ANGLES", "AXIS_ANGLE", "QUATERNION", "decompose", "recompose", "appendScale",
        "appendTranslation", "appendRotation", "Z_AXIS", "x", "y", "z", "w", "length",
        "determinant", "position", "identity", "transformVector", "holder", "EulerAngles",
        "flash.geom", "__AS3__.vec"};
    u30(abc, sizeof(names) / sizeof(*names) + 1);
    for (size_t i = 0; i < sizeof(names) / sizeof(*names); ++i)
    {
        string(abc, names[i]);
    }
    const unsigned char spaces[] = {4, 0x16, 0, 0x16, Spatial, 0x16, Late, 2, 1, 1};
    abc.insert(abc.end(), spaces, spaces + sizeof(spaces));
    u30(abc, Late + 1);
    for (unsigned int i = 1; i < Spatial; ++i)
    {
        const unsigned char space = i == Matrix || i == Point || i == Orientation ? 2 : i == Vec ? 3 : 1;
        const unsigned char qname[] = {7, space, static_cast<unsigned char>(i)};
        abc.insert(abc.end(), qname, qname + sizeof(qname));
    }
    const unsigned char script[] = {
        0x1d, Vec, 1, Point, 0x1b, 1,
        1, 0, 0, 0, 0,
        0, 0, 1, 0, 1,
        Holder, 0, 1, Spatial, 0,
        1
    };
    abc.insert(abc.end(), script, script + sizeof(script));
    const unsigned char prefix[] = {0xd0, 0x30};
    Bytes code(prefix, prefix + sizeof(prefix));
    code.insert(code.end(), instructions, instructions + count);
    code.push_back(0x47);
    body(abc, 0, 10, 4, 0, 1, &code[0], code.size());
    return movie(abc, 0, false, 10);
}


/* EN: Isolate the Orientation3D version gate without Vector or Vector3D names.
 * RU: Проверить версионную границу Orientation3D без имён Vector и Vector3D. */
bool admission()
{
    const unsigned char header[] = {16, 0, 46, 0, 0, 0, 0, 3};
    Bytes abc(header, header + sizeof(header));
    string(abc, "flash.geom");
    string(abc, "Orientation3D");
    const unsigned char pool[] = {2, 0x16, 1, 1, 2, 7, 1, 2, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1};
    abc.insert(abc.end(), pool, pool + sizeof(pool));
    const unsigned char code[] = {0xd0, 0x30, 0x60, 1, 0x29, 0x47};
    body(abc, 0, 1, 1, 0, 1, code, sizeof(code));
    const Bytes old = movie(abc, 0, false, 9), current = movie(abc, 0, false, 10);
    FVM_SWFInfo info;
    info.struct_size = sizeof(info);
    return fvm_swf_inspect(&old[0], old.size(), &info) == FVM_UNSUPPORTED &&
        fvm_swf_inspect(&current[0], current.size(), &info) == FVM_OK;
}


/* EN: Check one actual engine entry, forbidding fallback when JIT is supported.
 * RU: Проверить фактический вход в выбранный движок без fallback при наличии JIT. */
bool engine(FVM_Context *context, FVM_ExecutionMode mode)
{
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    return fvm_execution_get_stats(context, &stats) == FVM_OK && !stats.fallbacks &&
        (mode == FVM_EXECUTION_JIT && fvm_jit_available() ?
            stats.native_entries == 1U + context->execution_mode.abc_register_regions && !stats.interpreter_entries :
            stats.interpreter_entries == 1 && !stats.native_entries);
}


/* [GC:] EN: Verify that the component vector retains all three managed snapshots.
 * RU: Проверить, что вектор компонент удерживает все три управляемые копии. */
bool retained(FVM_Context *context, FVM_Object *root)
{
    const FVM_AVM2Movie *movie = fvm_avm2_domain_plan(fvm_avm2_bound_domain(root->resource_result.object));
    if (!movie || movie->entries.size() != 1 || movie->entries[0].state.values.size() != 2 ||
        fvm_gc_collect(context, 0) != FVM_OK)
    {
        return false;
    }
    const fvm_avm2::VectorValue *v = fvm_avm2::vector_value(context, movie->entries[0].state.values[1]);
    if (!v || v->type != fvm_avm2::VectorSpatialType || v->elements.size() != 3)
    {
        return false;
    }
    for (size_t i = 0; i < 3; ++i)
    {
        if (!fvm_avm2::vector3d_value(context, v->elements[i]))
        {
            return false;
        }
    }
    return fvm_avm2::vector3d_snapshot(*v->elements[0].object).x == -2.5 &&
        fvm_avm2::vector3d_snapshot(*v->elements[2].object).z == -4;
}


/* EN: Exercise default, explicit and computed styles, independent snapshots and recovery.
 * RU: Проверить стили по умолчанию, явные и вычисляемые имена, независимые копии и восстановление. */
bool playback(FVM_Runtime *runtime, FVM_ExecutionMode mode)
{
    const unsigned char code[] = {
        0x5d, Log, 0x60, Orientation, 0x66, Euler, 0x4f, Log, 1,
        0x5d, Log, 0x60, Orientation, 0x2c, Axis, 0x66, Late, 0x4f, Log, 1,
        0x5d, Log, 0x60, Orientation, 0x66, Quat, 0x4f, Log, 1,
        0x60, Matrix, 0x42, 0, 0xd5,
        0xd1, 0x24, 2, 0x24, 3, 0x24, 252, 0x4f, Scale, 3,
        0xd1, 0x24, 90, 0x60, Point, 0x66, AxisZ, 0x4f, Rotate, 2,
        0xd1, 0x24, 251, 0x24, 2, 0xa3, 0x24, 9, 0x24, 4, 0xa3, 0x24, 249, 0x24, 2, 0xa3, 0x4f, Translate, 3,
        0xd1, 0x46, Split, 0, 0xd6,
        0x5d, Log, 0xd2, 0xb2, Spatial, 0x4f, Log, 1,
        0x5d, Log, 0xd2, 0x66, Length, 0x4f, Log, 1,
        0x5d, Log, 0xd2, 0x24, 0, 0x66, Late, 0x70, 0x4f, Log, 1,
        0x5d, Log, 0xd2, 0x24, 2, 0x66, Late, 0x70, 0x4f, Log, 1,
        0xd2, 0x24, 0, 0x66, Late, 0x24, 7, 0x61, X,
        0x5d, Log, 0xd1, 0x66, Position, 0x66, X, 0x4f, Log, 1,
        0x60, Matrix, 0x42, 0, 0xd7,
        0x5d, Log, 0xd3, 0xd2, 0x46, Join, 1, 0x4f, Log, 1,
        0x5d, Log, 0xd3, 0x66, Position, 0x66, X, 0x4f, Log, 1,
        0x5d, Log, 0xd3, 0x66, Det, 0x4f, Log, 1,
        0xd1, 0x60, Orientation, 0x66, Axis, 0x46, Split, 1, 0xd6,
        0x5d, Log, 0xd2, 0x24, 1, 0x66, Late, 0x66, Z, 0x4f, Log, 1,
        0x5d, Log, 0xd2, 0x24, 1, 0x66, Late, 0x66, W, 0x24, 1, 0xaf, 0x4f, Log, 1,
        0x5d, Log, 0xd3, 0xd2, 0x60, Orientation, 0x66, Axis, 0x46, Join, 2, 0x4f, Log, 1,
        0x5d, Log, 0xd3, 0x60, Point, 0x24, 0, 0x24, 1, 0x42, 2, 0x46, Transform, 1, 0x66, X, 0x4f, Log, 1,
        0xd1, 0x60, Orientation, 0x66, Quat, 0x46, Split, 1, 0xd6,
        0x5d, Log, 0xd2, 0x24, 1, 0x66, Late, 0x66, W, 0x24, 0, 0xaf, 0x4f, Log, 1,
        0x5d, Log, 0xd3, 0xd2, 0x60, Orientation, 0x66, Quat, 0x46, Join, 2, 0x4f, Log, 1,
        0x5d, Log, 0xd3, 0x60, Point, 0x24, 0, 0x24, 1, 0x42, 2, 0x46, Transform, 1, 0x66, X, 0x4f, Log, 1,
        0x5d, Holder, 0xd2, 0x68, Holder,
        /* A short or null component retains the prior matrix. A zero scale is allowed. */
        0x5d, Log, 0xd3, 0x60, Spatial, 0x24, 2, 0x42, 1, 0x46, Join, 1, 0x4f, Log, 1,
        0x5d, Log, 0xd3, 0x60, Spatial, 0x24, 3, 0x42, 1, 0x46, Join, 1, 0x4f, Log, 1,
        0x5d, Log, 0xd3, 0x66, Det, 0x4f, Log, 1,
        0xd1, 0x46, Split, 0, 0xd6,
        0xd2, 0x24, 2, 0x66, Late, 0x24, 0, 0x61, X,
        0x5d, Log, 0xd3, 0xd2, 0x46, Join, 1, 0x4f, Log, 1,
        0x5d, Log, 0xd3, 0x66, Det, 0x4f, Log, 1,
        0xd2, 0x24, 2, 0x66, Late, 0x24, 2, 0x61, X,
        0x5d, Log, 0xd3, 0xd2, 0x60, Orientation, 0x66, Euler, 0x46, Join, 2, 0x4f, Log, 1,
        0x5d, Log, 0xd3, 0x66, Det, 0x4f, Log, 1,
        0x5d, Log, 0xd3, 0x66, Split, 0x66, Length, 0x4f, Log, 1,
        0x5d, Log, 0xd3, 0x66, Join, 0x66, Length, 0x4f, Log, 1
    };
    const char *expected[] = {"eulerAngles", "axisAngle", "quaternion", "true", "3",
        "Vector3D(-2.5, 2.25, -3.5)", "Vector3D(2, 3, -4)", "-2.5", "true", "7", "-24", "1",
        "true", "true", "-5.5", "true", "true", "-5.5", "false", "false", "-24", "true", "0",
        "true", "-24", "1", "2"};
    const Bytes swf = image(code, sizeof(code));
    FVM_Context *context = 0;
    Trace output;
    FVM_Result status = FVM_ERROR;
    bool ok = fvm_context_create(runtime, &context) == FVM_OK &&
        fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        (status = first_frame(swf, output, context)) == FVM_OK && engine(context, mode) &&
        output.lines.size() == sizeof(expected) / sizeof(*expected) && retained(context, output.root);
    for (size_t i = 0; ok && i < output.lines.size(); ++i)
    {
        ok = output.lines[i] == expected[i];
    }
    if (!ok)
    {
        std::fprintf(stderr, "Matrix3D components playback mode %d status %d, %lu traces\n",
            mode, status, static_cast<unsigned long>(output.lines.size()));
        for (size_t i = 0; i < output.lines.size(); ++i)
        {
            std::fprintf(stderr, "%lu: %s\n", static_cast<unsigned long>(i), output.lines[i].c_str());
        }
    }
    fvm_context_destroy(context);
    return ok;
}


/* EN: Verify the exact error ID and engine path of an invalid operation.
 * RU: Проверить точный код ошибки и движок для некорректной операции. */
bool fault(FVM_Runtime *runtime, FVM_ExecutionMode mode, const unsigned char *code, size_t count, int expected)
{
    const Bytes swf = image(code, count);
    FVM_Context *context = 0;
    Trace output;
    FVM_Value error, id;
    FVM_Result status = FVM_ERROR;
    const bool ok = fvm_context_create(runtime, &context) == FVM_OK &&
        fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        (status = first_frame(swf, output, context)) == FVM_EXCEPTION &&
        fvm_exception_get(context, &error) == FVM_OK && error.type == FVM_VALUE_OBJECT &&
        fvm_object_get(context, error.object, "errorID", &id) == FVM_OK &&
        id.type == FVM_VALUE_NUMBER && id.number == expected && engine(context, mode);
    if (!ok)
    {
        std::fprintf(stderr, "Matrix3D components expected error %d mode %d status %d\n", expected, mode, status);
    }
    fvm_context_destroy(context);
    return ok;
}


/* EN: Check required arguments, style spelling, immutable options and quaternion validation.
 * RU: Проверить обязательные аргументы, имя стиля, неизменяемые константы и корректность кватерниона. */
bool faults(FVM_Runtime *runtime, FVM_ExecutionMode mode)
{
    const unsigned char style[] = {0x60, Matrix, 0x42, 0, 0x2c, Bad, 0x4f, Split, 1};
    const unsigned char empty[] = {0x60, Matrix, 0x42, 0, 0x20, 0x4f, Join, 1};
    const unsigned char null_style[] = {0x60, Matrix, 0x42, 0, 0x20, 0x4f, Split, 1};
    const unsigned char bad_style[] = {0x60, Matrix, 0x42, 0, 0x60, Spatial, 0x42, 0, 0x2c, Bad, 0x4f, Join, 2};
    const unsigned char wrong[] = {0x60, Matrix, 0x42, 0, 0x60, Point, 0x42, 0, 0x4f, Join, 1};
    const unsigned char missing[] = {0x60, Matrix, 0x42, 0, 0x4f, Join, 0};
    const unsigned char constant[] = {0x60, Orientation, 0x20, 0x61, Euler};
    const unsigned char quaternion[] = {0x60, Matrix, 0x42, 0, 0x2a, 0x46, Split, 0,
        0x60, Orientation, 0x66, Quat, 0x4f, Join, 2};
    return fault(runtime, mode, style, sizeof(style), 2187) &&
        fault(runtime, mode, empty, sizeof(empty), 2007) &&
        fault(runtime, mode, null_style, sizeof(null_style), 2007) &&
        fault(runtime, mode, bad_style, sizeof(bad_style), 2187) &&
        fault(runtime, mode, wrong, sizeof(wrong), 1034) &&
        fault(runtime, mode, missing, sizeof(missing), 1063) &&
        fault(runtime, mode, constant, sizeof(constant), 1074) &&
        fault(runtime, mode, quaternion, sizeof(quaternion), 2004);
}
}


/* EN: Validate all styles in both execution modes and exercise numeric edge cases.
 * RU: Проверить все стили в обоих режимах и особые числовые случаи. */
int main()
{
    const bool arithmetic = numeric(), supported = admission();
    if (!arithmetic || !supported)
    {
        std::fprintf(stderr, "Matrix3D components arithmetic %d admission %d\n", arithmetic, supported);
        return 1;
    }
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return 1;
    }
    const bool ok = playback(runtime, FVM_EXECUTION_INTERPRETER) && faults(runtime, FVM_EXECUTION_INTERPRETER) &&
        playback(runtime, FVM_EXECUTION_JIT) && faults(runtime, FVM_EXECUTION_JIT);
    fvm_runtime_destroy(runtime);
    if (ok)
    {
        std::printf("PASS SWF 10 Matrix3D components, 3 styles, 27 traces, 8 faults/mode, GC, admission%s\n",
            fvm_jit_available() ? ", native JIT" : ", interpreter");
    }
    return ok ? 0 : 1;
}
