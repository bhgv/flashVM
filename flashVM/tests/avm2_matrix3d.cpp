/* Copyright (c) 2026 bhgv
 * EN: Check Matrix3D numeric references and SWF 10 execution through the interpreter and JIT.
 * RU: Сверить числовые эталоны Matrix3D и исполнение SWF 10 интерпретатором и JIT.
 */
#include "avm2_fixture.hpp"
#include "flashvm/exception.h"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/jit.h"
#include "../src/avm2/domain_resource.hpp"
#include "../src/avm2/matrix3d.hpp"
#include "../src/core/runtime.hpp"
#include <cmath>
#include <cstdio>

namespace
{
using namespace avm2_test;
using fvm_avm2::Matrix3DData;
using fvm_avm2::Vector3DData;


/* EN: Check all entries against the identity within the binary32 rounding allowance.
 * RU: Проверить все компоненты единичной матрицы с учётом округления binary32. */
bool identity(const Matrix3DData &matrix)
{
    const Matrix3DData unit;
    for (size_t i = 0; i < 16; ++i)
    {
        if (!(std::fabs(matrix.values[i] - unit.values[i]) < 1e-5))
        {
            return false;
        }
    }
    return true;
}


/* EN: Exercise non-affine inversion, aliasing and singular matrices without script conversion.
 * RU: Проверить проективное обращение, совпадение операндов и вырожденность без приведения AS3. */
bool numeric()
{
    Matrix3DData original;
    const float raw[] = {0, 0, 0.5f, 0, 0, -3, 0, 0, 2, 0, 1, 1, -1, 4, -2, 0.5f};
    std::memcpy(original.values, raw, sizeof(raw));
    Matrix3DData inverse = original;
    if (original.determinant() != 3 || !inverse.invert())
    {
        return false;
    }
    Matrix3DData left = original, right = original;
    left.compose(inverse, true);
    right.compose(inverse, false);
    const Vector3DData input = {2, -0.5, 0.25, 99};
    const Vector3DData point = {-0.5, 5.5, -0.75, 0.75};
    const Vector3DData delta = {0.5, 1.5, 1.25, 0.25};
    if (!identity(left) || !identity(right) || !original.transform(input, false).equals(point, true) ||
        !original.transform(input, true).equals(delta, true))
    {
        return false;
    }
    Matrix3DData square = original;
    square.compose(square, true);
    if (square.determinant() != 9 || square.values[15] != -1.75f)
    {
        return false;
    }
    Matrix3DData singular = original;
    for (size_t i = 0; i < 4; ++i)
    {
        singular.values[i] = singular.values[i + 4];
    }
    const Matrix3DData before = singular;
    if (singular.determinant() != 0 || singular.invert() || std::memcmp(singular.values, before.values, sizeof(raw)))
    {
        return false;
    }
    const Vector3DData axis = {0, 0, 3, 0};
    const Vector3DData pivot = {2, -1, 0, 0};
    const Vector3DData rotated = {1.5, -1, 0.25, 1};
    Matrix3DData rotation;
    rotation.rotate(90, axis, pivot, false);
    const Vector3DData result = rotation.transform(input, false);
    const Vector3DData tiny = {1.00000001, 2, 3, 9};
    const Matrix3DData unit;
    return result.near_equals(rotated, 1e-5, false) && result.w == 1 &&
        unit.transform(tiny, false).x == 1 && unit.transform(tiny, false, true).x == tiny.x;
}


/* EN: Use named indices for a hand-assembled ABC constant pool.
 * RU: Использовать именованные индексы для собранного вручную пула ABC. */
enum Name
{
    Log = 1, Matrix, Point, Vec, Number, Raw, Position, Determinant, X, Y, Z, W, Length, Fixed,
    Clone, Identity, Invert, Transpose, Append, Prepend, Scale, PreScale, Translate, PreTranslate,
    Rotate, PreRotate, Transform, Delta, Batch, AxisZ, Push, NameOf, Holder, Unknown, Numbers, Late, Utils
};


/* EN: Build one eager initializer with a Matrix3D slot and a Vector.<Number> TypeName.
 * RU: Собрать инициализатор со слотом Matrix3D и TypeName для Vector.<Number>. */
Bytes image(const unsigned char *instructions, size_t count)
{
    const unsigned char header[] = {16, 0, 46, 0, 0, 0, 0};
    Bytes abc(header, header + sizeof(header));
    const char *names[] = {"trace", "Matrix3D", "Vector3D", "Vector", "Number", "rawData", "position",
        "determinant", "x", "y", "z", "w", "length", "fixed", "clone", "identity", "invert", "transpose",
        "append", "prepend", "appendScale", "prependScale", "appendTranslation", "prependTranslation",
        "appendRotation", "prependRotation", "transformVector", "deltaTransformVector", "transformVectors",
        "Z_AXIS", "push", "getQualifiedClassName", "holder", "other", "flash.geom", "__AS3__.vec", "flash.utils"};
    u30(abc, sizeof(names) / sizeof(*names) + 1);
    for (size_t i = 0; i < sizeof(names) / sizeof(*names); ++i)
    {
        string(abc, names[i]);
    }
    const unsigned char spaces[] = {5, 0x16, 0, 0x16, Numbers, 0x16, Late, 0x16, Utils, 2, 1, 1};
    abc.insert(abc.end(), spaces, spaces + sizeof(spaces));
    u30(abc, Late + 1);
    for (unsigned int i = 1; i < Numbers; ++i)
    {
        const unsigned char space = i == Matrix || i == Point ? 2 : i == Vec ? 3 : i == NameOf ? 4 : 1;
        const unsigned char qname[] = {7, space, static_cast<unsigned char>(i)};
        abc.insert(abc.end(), qname, qname + sizeof(qname));
    }
    const unsigned char script[] = {
        0x1d, Vec, 1, Number, 0x1b, 1, /* Vector.<Number> and public MultinameL. */
        1, 0, 0, 0, 0,
        0, 0, 1, 0, 1,
        Holder, 0, 1, Matrix, 0,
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


/* EN: Isolate the Matrix3D version gate without Vector or Vector3D names.
 * RU: Проверить версионную границу Matrix3D без имён Vector и Vector3D. */
bool admission()
{
    const unsigned char header[] = {16, 0, 46, 0, 0, 0, 0, 3};
    Bytes abc(header, header + sizeof(header));
    string(abc, "flash.geom");
    string(abc, "Matrix3D");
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


/* [GC:] EN: Read the matrix retained solely by the script slot after collection.
 * RU: Прочитать матрицу после сборки мусора, когда её удерживает только слот скрипта. */
bool retained(FVM_Context *context, FVM_Object *root)
{
    const FVM_AVM2Movie *movie = fvm_avm2_domain_plan(fvm_avm2_bound_domain(root->resource_result.object));
    if (!movie || movie->entries.size() != 1 || movie->entries[0].state.values.size() != 2 ||
        fvm_gc_collect(context, 0) != FVM_OK)
    {
        return false;
    }
    const Matrix3DData *matrix = fvm_avm2::matrix3d_value(context, movie->entries[0].state.values[1]);
    return matrix && matrix->determinant() == -24 && matrix->position().x == 9;
}


/* EN: Verify live AS3 values, rawData copying, transform order, aliases and singular inversion.
 * RU: Проверить значения AS3, копии rawData, порядок операций, общие данные и отказ обращения. */
bool playback(FVM_Runtime *runtime, FVM_ExecutionMode mode)
{
    const unsigned char code[] = {
        0x5d, Matrix, 0x4a, Matrix, 0, 0xd5,
        0x5d, Holder, 0xd1, 0x68, Holder,
        0x5d, Log, 0x60, Holder, 0xb2, Matrix, 0x4f, Log, 1,
        0x5d, Log, 0x5d, NameOf, 0xd1, 0x46, NameOf, 1, 0x4f, Log, 1,
        0x5d, Log, 0x60, Matrix, 0x66, Length, 0x4f, Log, 1,
        0x5d, Log, 0xd1, 0x66, Determinant, 0x4f, Log, 1,
        0xd1, 0x24, 3, 0x24, 254, 0x24, 7, 0x4f, Translate, 3,
        0xd1, 0x24, 2, 0x24, 253, 0x24, 4, 0x4f, Scale, 3,
        0x5d, Log, 0xd1, 0x66, Position, 0x70, 0x4f, Log, 1,
        0x5d, Log, 0xd1, 0x66, Determinant, 0x4f, Log, 1,
        0x60, Point, 0x24, 2, 0x24, 255, 0x24, 3, 0x24, 7, 0x42, 4, 0xd6,
        0xd1, 0xd2, 0x46, Transform, 1, 0xd7,
        0x5d, Log, 0xd3, 0x70, 0x4f, Log, 1,
        0x5d, Log, 0xd3, 0x66, W, 0x4f, Log, 1,
        0xd1, 0xd2, 0x46, Delta, 1, 0xd7,
        0x5d, Log, 0xd3, 0x70, 0x4f, Log, 1,
        0x5d, Log, 0xd3, 0x66, W, 0x4f, Log, 1,
        0xd1, 0xd2, 0x61, Position,
        0xd2, 0x24, 8, 0x61, X,
        0x5d, Log, 0xd1, 0x66, Position, 0x66, X, 0x4f, Log, 1,
        0xd1, 0x66, Raw, 0xd6,
        0x5d, Log, 0xd2, 0xb2, Numbers, 0x4f, Log, 1,
        0x5d, Log, 0xd2, 0x66, Length, 0x4f, Log, 1,
        0xd2, 0x24, 12, 0x24, 9, 0x61, Late,
        0x5d, Log, 0xd1, 0x66, Raw, 0x24, 12, 0x66, Late, 0x4f, Log, 1,
        0xd1, 0x2c, Raw, 0xd2, 0x61, Late,
        0x60, Matrix, 0xd2, 0x42, 1, 0xd7,
        0xd2, 0x24, 12, 0x24, 255, 0x61, Late,
        0x5d, Log, 0xd1, 0x2c, Position, 0x66, Late, 0x66, X, 0x4f, Log, 1,
        0xd3, 0x4f, Transpose, 0,
        0x5d, Log, 0xd3, 0x66, Raw, 0x24, 3, 0x66, Late, 0x4f, Log, 1,
        0xd3, 0x4f, Transpose, 0,
        0x5d, Log, 0xd3, 0x46, Invert, 0, 0x4f, Log, 1,
        0x5d, Log, 0xd3, 0x66, Position, 0x66, X, 0x4f, Log, 1,
        /* Clone the original and compose a local transform with an external translation. */
        0xd1, 0x46, Clone, 0, 0xd5,
        0xd1, 0x4f, Identity, 0,
        0xd1, 0x24, 2, 0x24, 3, 0x24, 4, 0x4f, PreScale, 3,
        0xd1, 0x24, 1, 0x24, 2, 0x24, 3, 0x4f, PreTranslate, 3,
        0x5d, Log, 0xd1, 0x66, Position, 0x70, 0x4f, Log, 1,
        0x60, Matrix, 0x20, 0x42, 1, 0xd6,
        0xd2, 0x24, 1, 0x24, 1, 0x24, 1, 0x4f, Translate, 3,
        0xd1, 0x46, Clone, 0, 0xd7,
        0xd3, 0xd2, 0x4f, Append, 1,
        0xd1, 0xd2, 0x4f, Prepend, 1,
        0x5d, Log, 0xd3, 0x66, Position, 0x66, X, 0x4f, Log, 1,
        0x5d, Log, 0xd1, 0x66, Position, 0x66, X, 0x4f, Log, 1,
        0xd1, 0x4f, Identity, 0,
        0xd1, 0x24, 90, 0x60, Point, 0x66, AxisZ, 0xd2, 0x66, Position, 0x4f, Rotate, 3,
        0x5d, Log, 0xd1, 0x66, Position, 0x66, X, 0x4f, Log, 1,
        0xd2, 0x24, 90, 0x60, Point, 0x66, AxisZ, 0x4f, PreRotate, 2,
        0x5d, Log, 0xd2, 0x66, Transform, 0x20, 0x60, Point, 0x24, 1, 0x42, 1, 0x41, 1, 0x66, Y, 0x4f, Log, 1,
        /* A rejected rawData length leaves the receiver untouched. */
        0x60, Numbers, 0x24, 15, 0x42, 1, 0xd6,
        0x60, Matrix, 0xd2, 0x42, 1, 0xd5,
        0x5d, Log, 0xd1, 0x66, Determinant, 0x4f, Log, 1,
        0xd1, 0x60, Numbers, 0x24, 16, 0x42, 1, 0x61, Raw,
        0xd1, 0x60, Point, 0x24, 5, 0x42, 1, 0x61, Position,
        0xd1, 0xd2, 0x61, Raw,
        0xd1, 0x20, 0x61, Position,
        0x5d, Log, 0xd1, 0x66, Determinant, 0x4f, Log, 1,
        0x5d, Log, 0xd1, 0x46, Invert, 0, 0x4f, Log, 1,
        0x5d, Log, 0xd1, 0x66, Position, 0x66, X, 0x4f, Log, 1,
        /* Packed vertices, an incomplete trailing coordinate and in-place transformation. */
        0xd1, 0x4f, Identity, 0,
        0xd1, 0x24, 2, 0x24, 3, 0x24, 4, 0x4f, Translate, 3,
        0x60, Numbers, 0x42, 0, 0xd6,
        0xd2, 0x24, 1, 0x24, 2, 0x24, 3, 0x24, 252, 0x24, 251, 0x24, 250, 0x24, 77, 0x4f, Push, 7,
        0x60, Numbers, 0x42, 0, 0xd7,
        0xd1, 0xd2, 0xd3, 0x4f, Batch, 2,
        0x5d, Log, 0xd3, 0x66, Length, 0x4f, Log, 1,
        0x5d, Log, 0xd3, 0x24, 0, 0x66, Late, 0x4f, Log, 1,
        0x5d, Log, 0xd3, 0x24, 5, 0x66, Late, 0x4f, Log, 1,
        0xd2, 0x26, 0x61, Fixed,
        0xd1, 0xd2, 0xd2, 0x4f, Batch, 2,
        0x5d, Log, 0xd2, 0x24, 1, 0x66, Late, 0x4f, Log, 1,
        0x5d, Log, 0xd2, 0x24, 6, 0x66, Late, 0x4f, Log, 1
    };
    const char *expected[] = {"true", "flash.geom::Matrix3D", "1", "1", "Vector3D(6, 6, 28)", "-24",
        "Vector3D(10, 9, 40)", "1", "Vector3D(4, 3, 12)", "0", "2", "true", "16", "2", "9", "9",
        "true", "-4.5", "Vector3D(2, 6, 12)", "3", "4", "2", "2", "1", "0", "false", "5",
        "6", "3", "-2", "5", "77"};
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
        std::fprintf(stderr, "Matrix3D playback mode %d status %d, %lu traces\n",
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
        std::fprintf(stderr, "Matrix3D expected error %d mode %d status %d\n", expected, mode, status);
    }
    fvm_context_destroy(context);
    return ok;
}


/* EN: Cover type, arity, null, sealed, scale and fixed-vector failures.
 * RU: Проверить ошибки типов, арности, null, закрытых свойств, масштаба и фиксированной длины. */
bool faults(FVM_Runtime *runtime, FVM_ExecutionMode mode)
{
    const unsigned char ctor[] = {0x60, Matrix, 0x20, 0x20, 0x42, 2, 0x29};
    const unsigned char raw[] = {0x60, Matrix, 0x42, 0, 0x60, Point, 0x42, 0, 0x61, Raw};
    const unsigned char det[] = {0x60, Matrix, 0x42, 0, 0x24, 1, 0x61, Determinant};
    const unsigned char extra[] = {0x60, Matrix, 0x42, 0, 0x24, 1, 0x61, Unknown};
    const unsigned char axis[] = {0x60, Matrix, 0x42, 0, 0x24, 90, 0x20, 0x4f, Rotate, 2};
    const unsigned char scale[] = {0x60, Matrix, 0x42, 0, 0x24, 1, 0x24, 0, 0x24, 1, 0x4f, Scale, 3};
    const unsigned char invalid[] = {0x60, Matrix, 0x42, 0, 0x20, 0x4f, Transform, 1};
    const unsigned char locked[] = {0x60, Matrix, 0x42, 0, 0x60, Numbers, 0x24, 3, 0x42, 1,
        0x60, Numbers, 0x24, 2, 0x26, 0x42, 2, 0x4f, Batch, 2};
    return fault(runtime, mode, ctor, sizeof(ctor), 1063) &&
        fault(runtime, mode, raw, sizeof(raw), 1034) &&
        fault(runtime, mode, det, sizeof(det), 1074) &&
        fault(runtime, mode, extra, sizeof(extra), 1056) &&
        fault(runtime, mode, axis, sizeof(axis), 2007) &&
        fault(runtime, mode, scale, sizeof(scale), 2183) &&
        fault(runtime, mode, invalid, sizeof(invalid), 2007) &&
        fault(runtime, mode, locked, sizeof(locked), 1126);
}
}


/* EN: Run independent arithmetic, version checks and both execution modes.
 * RU: Проверить отдельно арифметику, версии и оба режима исполнения. */
int main()
{
    if (!numeric() || !admission())
    {
        std::fprintf(stderr, "Matrix3D arithmetic %d admission %d\n", numeric(), admission());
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
        std::printf("PASS SWF 10 Matrix3D, 32 traces, 8 faults/mode, numeric references, GC, admission%s\n",
            fvm_jit_available() ? ", native JIT" : ", interpreter");
    }
    return ok ? 0 : 1;
}
