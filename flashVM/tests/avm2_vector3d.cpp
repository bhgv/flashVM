/* Copyright (c) 2026 bhgv
 * EN: Exercise flash.geom.Vector3D with actual SWF 10 bytecode in both execution modes.
 * RU: Проверить flash.geom.Vector3D настоящим байткодом SWF 10 в обоих режимах.
 */
#include "avm2_fixture.hpp"
#include "flashvm/exception.h"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/jit.h"
#include "../src/avm2/domain_resource.hpp"
#include "../src/avm2/loader.hpp"
#include "../src/avm2/vector3d.hpp"
#include "../src/core/runtime.hpp"
#include <cstdio>
#include <cmath>

namespace
{
using namespace avm2_test;


/* EN: Keep the independent ABC fixture readable by naming constant-pool indices.
 * RU: Обозначить индексы пула констант для читаемости независимого тестового ABC. */
enum Name
{
    Log = 1, Vector, X, Y, Z, W, Length, Squared, AxisX, AxisY, AxisZ, Clone, Add, Subtract,
    Cross, Dot, Increment, Decrement, Equals, Near, Normalize, Scale, Negate, Project,
    Distance, Angle, Text, ClassName, Holder, Unknown, Late, Utils, Three
};


/* EN: Assemble an initializer with a typed global, fixed names and a runtime key.
 * RU: Собрать инициализатор с типизированным слотом и статическими и поздними именами. */
Bytes image(const unsigned char *instructions, size_t count, unsigned char version = 10)
{
    const unsigned char header[] = {16, 0, 46, 0, 0, 0, 0};
    Bytes abc(header, header + sizeof(header));
    const char *names[] = {"trace", "Vector3D", "x", "y", "z", "w", "length", "lengthSquared",
        "X_AXIS", "Y_AXIS", "Z_AXIS", "clone", "add", "subtract", "crossProduct", "dotProduct",
        "incrementBy", "decrementBy", "equals", "nearEquals", "normalize", "scaleBy", "negate",
        "project", "distance", "angleBetween", "toString", "getQualifiedClassName", "holder",
        "unknown", "flash.geom", "flash.utils", "3"};
    u30(abc, sizeof(names) / sizeof(*names) + 1);
    for (size_t i = 0; i < sizeof(names) / sizeof(*names); ++i)
    {
        string(abc, names[i]);
    }
    const unsigned char spaces[] = {4, 0x16, 0, 0x16, Late, 0x16, Utils, 2, 1, 1};
    abc.insert(abc.end(), spaces, spaces + sizeof(spaces));
    u30(abc, Late + 1);
    for (unsigned int i = 1; i < Late; ++i)
    {
        const unsigned char space = i == Vector ? 2 : i == ClassName ? 3 : 1;
        const unsigned char qname[] = {7, space, static_cast<unsigned char>(i)};
        abc.insert(abc.end(), qname, qname + sizeof(qname));
    }
    const unsigned char script[] = {
        0x1b, 1, /* Public MultinameL. */
        1, 0, 0, 0, 0, /* One method. */
        0, 0, 1, 0, 1, /* One script with one trait. */
        Holder, 0, 1, Vector, 0, /* holder:Vector3D. */
        1
    };
    abc.insert(abc.end(), script, script + sizeof(script));
    const unsigned char prefix[] = {0xd0, 0x30};
    Bytes code(prefix, prefix + sizeof(prefix));
    code.insert(code.end(), instructions, instructions + count);
    code.push_back(0x47);
    body(abc, 0, 8, 4, 0, 1, &code[0], code.size());
    return movie(abc, 0, false, version);
}


/* EN: Require a native invocation when JIT is available, without fallback.
 * RU: Требовать нативного запуска при наличии JIT без перехода к интерпретатору. */
bool engine(FVM_Context *context, FVM_ExecutionMode mode)
{
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    return fvm_execution_get_stats(context, &stats) == FVM_OK && !stats.fallbacks &&
        (mode == FVM_EXECUTION_JIT && fvm_jit_available() ?
            stats.native_entries == 1U + context->execution_mode.abc_register_regions && !stats.interpreter_entries :
            stats.interpreter_entries == 1 && !stats.native_entries);
}


/* [GC:] EN: Keep an axis reachable only through its movie class and compare after collection.
 * RU: Проверить после сборки мусора ось, удерживаемую только классом фильма. */
bool retained(FVM_Context *context, FVM_Object *root)
{
    using namespace fvm_avm2;
    FVM_AVM2Movie *movie = fvm_avm2_domain_plan(fvm_avm2_bound_domain(root->resource_result.object));
    FVM_Value token, key, before, after;
    fvm_value_string(&key, "X_AXIS");
    if (!movie || builtin_class(*movie, NativeVector3D, token) != FVM_OK ||
        read_vector3d_axis(*token.object, key, before) != FVM_OK || fvm_gc_collect(context, 0) != FVM_OK ||
        read_vector3d_axis(*token.object, key, after) != FVM_OK || before.object != after.object)
    {
        return false;
    }
    const Vector3DData axis = {1, 0, 0, 0};
    return vector3d_value(context, after) && vector3d_snapshot(*after.object).equals(axis, true);
}


/* EN: Use non-axis operands, signed fractional coordinates and an independent angle.
 * RU: Проверить неосевые векторы, дробные координаты со знаком и эталонный угол. */
bool arithmetic()
{
    using fvm_avm2::Vector3DData;
    Vector3DData a = {2, -3, 6, 9};
    const Vector3DData b = {-4, 2, 4, -3};
    const Vector3DData cross = {-24, -32, -8, 1};
    const Vector3DData difference = {6, -5, 2, 0};
    const Vector3DData sum = {-2, -1, 10, 0};
    const Vector3DData normalized = {2.0 / 7, -3.0 / 7, 6.0 / 7, 9};
    Vector3DData projected = {0.25, -0.75, 1.5, -0.5};
    projected.project();
    const Vector3DData expected = {-0.5, 1.5, -3, -0.5};
    return a.length() == 7 && b.length() == 6 && a.dot(b) == 10 && a.cross(b).equals(cross, true) &&
        a.add(b).equals(sum, true) && a.subtract(b).equals(difference, true) &&
        std::fabs(a.angle(b) - 1.3303921100256373) < 1e-12 && projected.equals(expected, true) &&
        a.normalize() == 7 && a.w == normalized.w && a.near_equals(normalized, 1e-12, false);
}


/* EN: Check both kinds of construction, class identity and operations with nonzero w.
 * RU: Проверить оба способа создания, класс и операции с ненулевым w. */
bool playback(FVM_Runtime *runtime, FVM_ExecutionMode mode)
{
    const unsigned char code[] = {
        0x5d, Log, 0x60, Holder, 0x20, 0xac, 0x4f, Log, 1,
        0x5d, Vector, 0x2c, Three, 0x24, 4, 0x24, 0, 0x24, 2, 0x4a, Vector, 4, 0xd5,
        0x5d, Holder, 0xd1, 0x68, Holder,
        0x5d, Log, 0x60, Holder, 0xb2, Vector, 0x4f, Log, 1,
        0x5d, Log, 0x5d, ClassName, 0xd1, 0x46, ClassName, 1, 0x4f, Log, 1,
        0x5d, Log, 0x60, Vector, 0x66, Length, 0x4f, Log, 1,
        0x5d, Log, 0xd1, 0x66, Length, 0x4f, Log, 1,
        0x5d, Log, 0xd1, 0x66, Squared, 0x4f, Log, 1,
        0x5d, Log, 0xd1, 0x46, Text, 0, 0x4f, Log, 1,
        0xd1, 0x46, Clone, 0, 0xd6,
        0x5d, Log, 0xd1, 0xd2, 0xac, 0x4f, Log, 1,
        0x5d, Log, 0xd2, 0x66, W, 0x4f, Log, 1,
        0xd2, 0x2c, W, 0x24, 3, 0x61, Late,
        0x5d, Log, 0xd1, 0xd2, 0x46, Equals, 1, 0x4f, Log, 1,
        0x5d, Log, 0xd1, 0xd2, 0x26, 0x46, Equals, 2, 0x4f, Log, 1,
        0x5d, Log, 0xd1, 0xd2, 0x24, 1, 0x26, 0x46, Near, 3, 0x4f, Log, 1,
        /* Compare both orders against the reference Player trace for allFour.
         * https://github.com/ruffle-rs/ruffle/blob/4e689c6c17dbf62273f611a5fa8bb7d3c00650a3/tests/tests/swfs/avm2/vector3d/output.txt#L212-L224 */
        0x5d, Log, 0xd1, 0xd2, 0x24, 3, 0x26, 0x46, Near, 3, 0x4f, Log, 1,
        0x5d, Log, 0xd2, 0xd1, 0x24, 3, 0x26, 0x46, Near, 3, 0x4f, Log, 1,
        0x5d, Log, 0xd2, 0xd1, 0x24, 0, 0x46, Near, 2, 0x4f, Log, 1,
        0x5d, Log, 0xd1, 0xd2, 0x46, Dot, 1, 0x4f, Log, 1,
        0xd1, 0xd2, 0x46, Add, 1, 0xd7,
        0x5d, Log, 0xd3, 0x66, X, 0x4f, Log, 1,
        0x5d, Log, 0xd3, 0x66, W, 0x4f, Log, 1,
        0x5d, Log, 0xd3, 0xd1, 0x46, Subtract, 1, 0x66, Y, 0x4f, Log, 1,
        0xd2, 0xd1, 0x4f, Increment, 1,
        0x5d, Log, 0xd2, 0x66, Length, 0x4f, Log, 1,
        0xd2, 0xd1, 0x4f, Decrement, 1,
        0x5d, Log, 0xd2, 0x2c, W, 0x66, Late, 0x4f, Log, 1,
        0xd2, 0x24, 1, 0x61, Z,
        0xd2, 0x24, 3, 0x4f, Scale, 1,
        0xd2, 0x4f, Negate, 0,
        0xd2, 0x4f, Project, 0,
        0x5d, Log, 0xd2, 0x70, 0x4f, Log, 1,
        0x5d, Log, 0xd2, 0x66, W, 0x4f, Log, 1,
        0x5d, Log, 0xd1, 0x46, Normalize, 0, 0x4f, Log, 1,
        0x5d, Log, 0xd1, 0x66, Length, 0x4f, Log, 1,
        0x5d, Log, 0xd1, 0x66, W, 0x4f, Log, 1,
        0x60, Vector, 0x42, 0, 0xd5,
        0x5d, Log, 0xd1, 0x46, Normalize, 0, 0x4f, Log, 1,
        0x5d, Log, 0xd1, 0x66, W, 0x4f, Log, 1,
        0x60, Vector, 0x66, AxisX, 0xd5, 0x60, Vector, 0x66, AxisY, 0xd6,
        0x5d, Log, 0x60, Vector, 0x2c, AxisX, 0x66, Late, 0xd1, 0xac, 0x4f, Log, 1,
        0xd1, 0xd2, 0x46, Cross, 1, 0xd7,
        0x5d, Log, 0xd3, 0x60, Vector, 0x66, AxisZ, 0x46, Equals, 1, 0x4f, Log, 1,
        0x5d, Log, 0xd3, 0x66, W, 0x4f, Log, 1,
        0x5d, Log, 0x60, Vector, 0xd1, 0xd2, 0x46, Angle, 2, 0x24, 1, 0xaf, 0x4f, Log, 1,
        0x5d, Log, 0x60, Vector, 0xd1, 0xd1, 0x46, Distance, 2, 0x4f, Log, 1,
        0x5d, Log, 0xd1, 0x66, Dot, 0x20, 0xd2, 0x41, 1, 0x4f, Log, 1,
        0x5d, Log, 0x60, Vector, 0x66, Distance, 0x66, Length, 0x4f, Log, 1,
        0x5d, Log, 0x2c, Normalize, 0xd1, 0xb4, 0x4f, Log, 1,
        0x5d, Log, 0x60, Vector, 0x20, 0xd1, 0x41, 1, 0xd1, 0xac, 0x4f, Log, 1,
        0x5d, Log, 0xd1, 0x60, Vector, 0xb1, 0x4f, Log, 1,
        0x5d, Log, 0xd1, 0x86, Vector, 0xd1, 0xac, 0x4f, Log, 1,
        0x60, Vector, 0x24, 3, 0x24, 4, 0x42, 2, 0xd7,
        0x5d, Log, 0x60, Vector, 0x66, Distance, 0x20, 0xd3, 0x60, Vector, 0x42, 0, 0x41, 2, 0x4f, Log, 1,
        0x5d, Log, 0x60, Vector, 0xd3, 0x60, Vector, 0x42, 0, 0x46, Angle, 2, 0x4f, Log, 1,
        0xd3, 0x4f, Project, 0,
        0x5d, Log, 0xd3, 0x66, X, 0x4f, Log, 1,
        0x5d, Log, 0xd3, 0x66, Z, 0x4f, Log, 1
    };
    const char *expected[] = {"true", "true", "flash.geom::Vector3D", "4", "5", "25", "Vector3D(3, 4, 0)",
        "false", "2", "true", "false", "false", "false", "true", "false", "25", "6", "0", "4", "10", "3", "Vector3D(-3, -4, -1)",
        "3", "5", "1", "2", "0", "0", "true", "true", "1", "true", "0", "0", "2", "true",
        "true", "true", "true", "5", "NaN", "Infinity", "NaN"};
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
        std::fprintf(stderr, "Vector3D playback mode %d status %d, %lu traces\n",
            mode, status, static_cast<unsigned long>(output.lines.size()));
        for (size_t i = 0; i < output.lines.size(); ++i)
        {
            std::fprintf(stderr, "%lu: %s\n", static_cast<unsigned long>(i), output.lines[i].c_str());
        }
    }
    fvm_context_destroy(context);
    return ok;
}


/* EN: Check the exact AS3 error propagated through the common execution path.
 * RU: Проверить точную ошибку AS3 на общем пути исполнения. */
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
        std::fprintf(stderr, "Vector3D expected error %d mode %d status %d\n", expected, mode, status);
    }
    fvm_context_destroy(context);
    return ok;
}


/* EN: Reject writes to constants, invalid argument counts, null and non-vector operands.
 * RU: Отклонить запись констант, неверное число аргументов, null и посторонние типы. */
bool faults(FVM_Runtime *runtime, FVM_ExecutionMode mode)
{
    const unsigned char axis[] = {0x60, Vector, 0x20, 0x61, AxisX};
    const unsigned char length[] = {0x60, Vector, 0x42, 0, 0x24, 9, 0x61, Length};
    const unsigned char extra[] = {0x60, Vector, 0x42, 0, 0x2c, Unknown, 0x24, 1, 0x61, Late};
    const unsigned char arity[] = {0x60, Vector, 0x4f, Distance, 0};
    const unsigned char args[] = {0x60, Vector, 0x20, 0x20, 0x20, 0x20, 0x20, 0x42, 5, 0x29};
    const unsigned char empty[] = {0x60, Vector, 0x42, 0, 0x20, 0x4f, Dot, 1};
    const unsigned char type[] = {0x60, Vector, 0x42, 0, 0x24, 1, 0x4f, Add, 1};
    return fault(runtime, mode, axis, sizeof(axis), 1074) &&
        fault(runtime, mode, length, sizeof(length), 1074) &&
        fault(runtime, mode, extra, sizeof(extra), 1056) &&
        fault(runtime, mode, arity, sizeof(arity), 1063) &&
        fault(runtime, mode, args, sizeof(args), 1063) &&
        fault(runtime, mode, empty, sizeof(empty), 1009) &&
        fault(runtime, mode, type, sizeof(type), 1034);
}
}


/* EN: Validate version admission and both interpreter and native execution.
 * RU: Проверить допуск версии и исполнение интерпретатором и JIT. */
int main()
{
    const unsigned char code[] = {0x60, Vector, 0x29};
    const Bytes old = image(code, sizeof(code), 9);
    FVM_SWFInfo info;
    info.struct_size = sizeof(info);
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (!arithmetic() || fvm_swf_inspect(&old[0], old.size(), &info) != FVM_UNSUPPORTED ||
        fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return 1;
    }
    const bool ok = playback(runtime, FVM_EXECUTION_INTERPRETER) && faults(runtime, FVM_EXECUTION_INTERPRETER) &&
        playback(runtime, FVM_EXECUTION_JIT) && faults(runtime, FVM_EXECUTION_JIT);
    fvm_runtime_destroy(runtime);
    if (ok)
    {
        std::printf("PASS SWF 10 Vector3D, 43 traces, 7 faults/mode, GC, admission%s\n",
            fvm_jit_available() ? ", native JIT" : ", interpreter");
    }
    return ok ? 0 : 1;
}
