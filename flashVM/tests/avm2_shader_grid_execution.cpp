/* Copyright (c) 2026 bhgv
 * [GC:] EN: Prepare and resume detached ShaderGrid after managed sources die.
 * RU: Подготовить и продолжить ShaderGrid после освобождения управляемых источников.
 */
#include "flashvm/flashvm.h"
#include "avm2_shared_native_fixture.hpp"
#include "flashvm/gc.h"
#include "../src/avm2/shader_grid.hpp"
#include "../src/avm2/shader_value.hpp"
#include "../src/core/object_root_scope.hpp"
#include "../src/core/execution_work_scope.hpp"
#include <cstdio>
#include <cstring>


namespace
{
using namespace fvm_avm2;


/* EN: Report failed native lifecycle test.
 * RU: Сообщить об ошибке проверки нативного жизненного цикла. */
bool check(bool good, const char *label)
{
    if (!good)
    {
        std::fprintf(stderr, "ShaderGrid execution: %s\n", label);
    }
    return good;
}


/* EN: Emit a typed PBJ register and its zero-terminated name.
 * RU: Записать типизированный регистр PBJ и имя с нулевым окончанием. */
void parameter(Bytes &wire, unsigned int qualifier, unsigned int type,
    unsigned int reg, unsigned int mask, const char *name)
{
    wire.push_back(FVM_PBJ_OP_PARAMETER);
    wire.push_back(static_cast<unsigned char>(qualifier));
    wire.push_back(static_cast<unsigned char>(type));
    wire.push_back(static_cast<unsigned char>(reg));
    wire.push_back(0);
    wire.push_back(static_cast<unsigned char>(mask));
    for (; *name; ++name)
    {
        wire.push_back(static_cast<unsigned char>(*name));
    }
    wire.push_back(0);
}


/* EN: Build a one-channel sampler from original source records.
 * RU: Построить одноканальный семплер из исходных команд. */
void build_program(Bytes &wire)
{
    wire.push_back(FVM_PBJ_OP_VERSION);
    wire.push_back(1);
    wire.push_back(0);
    wire.push_back(0);
    wire.push_back(0);
    parameter(wire, 1, FVM_PBJ_TYPE_FLOAT2, 0, 12, "_OutCoord");
    parameter(wire, 2, FVM_PBJ_TYPE_FLOAT, 1, 8, "out");
    wire.push_back(FVM_PBJ_OP_TEXTURE);
    wire.push_back(7);
    wire.push_back(1);
    wire.push_back('t');
    wire.push_back(0);
    wire.push_back(FVM_PBJ_OP_SAMPLE_NEAREST);
    wire.push_back(1);
    wire.push_back(0);
    wire.push_back(0x81);
    wire.push_back(0);
    wire.push_back(0);
    wire.push_back(0x10);
    wire.push_back(7);
}


/* EN: Access a native descriptor property in a rooted receiver.
 * RU: Прочитать нативное свойство удержанного приёмника. */
FVM_Result read(FVM_Context *context, const FVM_Value &owner,
    GlobalNative id, const char *name, FVM_Value &out)
{
    FVM_Value key;
    fvm_value_string(&key, name);
    return read_shader_value(context, owner, id, key, out);
}


/* EN: Set a rooted ShaderInput property by its public spelling.
 * RU: Установить публичное свойство удержанного ShaderInput. */
FVM_Result write(FVM_Context *context, const FVM_Value &owner,
    const char *name, const FVM_Value &value)
{
    FVM_Value key;
    fvm_value_string(&key, name);
    return write_shader_value(context, owner, NativeShaderInput, key, value);
}


/* [GC:] EN: Prepare execution while each source is rooted; then alter the
 * source bytes and destroy all temporary roots on return. No managed value
 * is passed to the resumed execution.
 * RU: Подготовить исполнение при удержании источников; затем изменить
 * сырые данные и освободить временные корни. Возобновлённое исполнение
 * не получает управляемых значений. */
bool prepare(FVM_Context *context, ShaderGridExecution &execution)
{
    FVM_Value code, shader, data, image, source, two;
    if (new_byte_array(context, 3, code) != FVM_OK)
    {
        return false;
    }
    FVM_ObjectRootScope code_root(context, code.object);
    build_program(byte_array(context, code)->data);
    if (!avm2_test::share_native_fixture(*byte_array(context,code),byte_array_limit(context)) ||
        construct_shader_value(context, NativeShader, 1, &code, shader) != FVM_OK)
    {
        return false;
    }
    FVM_ObjectRootScope shader_root(context, shader.object);
    {
        ByteArrayWriteAccess access(*byte_array(context,code));
        std::memset(access.data().begin(),0,access.data().size());
    }
    if (read(context, shader, NativeShader, "data", data) != FVM_OK ||
        read(context, data, NativeShaderData, "t", image) != FVM_OK ||
        new_byte_array(context, 3, source) != FVM_OK)
    {
        return false;
    }
    FVM_ObjectRootScope source_root(context, source.object);
    ByteArray &raw = *byte_array(context, source);
    raw.little = true;
    raw.data.resize(4 * sizeof(float));
    const float cells[] = {1, 2, 3, 4};
    for (size_t i = 0; i < 4; ++i)
    {
        uint32_t bits = 0;
        std::memcpy(&bits, cells + i, sizeof(bits));
        write_byte_word(raw.data.begin() + i * 4, 4, true, bits);
    }
    if (!avm2_test::share_native_fixture(raw,byte_array_limit(context)))
    {
        return false;
    }
    fvm_value_number(&two, 2);
    if (write(context, image, "width", two) != FVM_OK ||
        write(context, image, "height", two) != FVM_OK ||
        write(context, image, "input", source) != FVM_OK)
    {
        return false;
    }
    FVM_ExecutionWorkScope work(context);
    ShaderGrid loader;
    FVM_PbjFloatGrid grid;
    grid.width = grid.height = 2;
    grid.coordinate = FVM_PBJ_GRID_NO_COORDINATE;
    grid.origin_x = grid.origin_y = 0.5;
    grid.step_x = grid.step_y = 0;
    if (!check(loader.open(context, shader, work) == FVM_OK, "open") ||
        !check(loader.prepare(work, grid, 0, 0, execution, 0, 1, 1) == FVM_OK, "prepare"))
    {
        return false;
    }
    {
        ByteArrayWriteAccess access(raw);
        std::memset(access.data().begin(),0,access.data().size());
    }
    return true;
}


/* [GC:] EN: Collect sources between slices and transfer detached staging once.
 * RU: Собрать источники между порциями и передать отдельный результат один раз. */
bool exercise(FVM_Context *context)
{
    ShaderGridExecution execution;
    fvm_detail::vector<float> output(1);
    output[0] = 77;
    if (!check(prepare(context, execution), "prepare from managed source") ||
        !check(execution.remaining() == 4, "initial remaining samples") ||
        !check(execution.take(output) == FVM_INVALID_ARGUMENT && output.size() == 1 &&
            output[0] == 77, "no early publication"))
    {
        return false;
    }
    unsigned long reclaimed = 0;
    if (!check(fvm_gc_collect(context, &reclaimed) == FVM_OK && reclaimed != 0,
        "collect original managed sources"))
    {
        return false;
    }
    {
        FVM_ExecutionWorkScope work(context);
        if (!check(execution.advance(work, 2) == FVM_OK, "first slice") ||
            !check(execution.remaining() == 2, "remaining after first slice") ||
            !check(execution.take(output) == FVM_INVALID_ARGUMENT && output[0] == 77,
                "partial staging hidden"))
        {
            return false;
        }
    }
    if (!check(fvm_gc_collect(context, 0) == FVM_OK, "collect between slices"))
    {
        return false;
    }
    {
        FVM_ExecutionWorkScope work(context);
        if (!check(execution.advance(work, 9) == FVM_OK && execution.remaining() == 0,
            "clamp last slice"))
        {
            return false;
        }
    }
    return check(execution.take(output) == FVM_OK && output.size() == 4 &&
        output[0] == 1 && output[1] == 3 && output[2] == 2 && output[3] == 4,
        "detached transposed snapshot survives replacement and GC") &&
        check(execution.take(output) == FVM_INVALID_ARGUMENT && output.size() == 4,
        "single publication");
}

}


/* EN: Run the native lifecycle with an independent VM owner.
 * RU: Проверить нативный жизненный цикл в независимом владельце VM. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return 1;
    }
    const bool ok = fvm_context_create(runtime, &context) == FVM_OK && exercise(context);
    if (context)
    {
        fvm_context_destroy(context);
    }
    fvm_runtime_destroy(runtime);
    if (ok)
    {
        std::puts("ShaderGrid detached texture snapshot survives GC and resumed slices");
    }
    return ok ? 0 : 1;
}
