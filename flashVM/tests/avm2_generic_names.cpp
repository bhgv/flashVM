/* Copyright (c) 2026 bhgv
 * EN: Exercise bounded TypeName records before runtime generic type binding.
 * RU: Проверить ограниченные записи TypeName до связывания типов исполнения.
 */
#include "avm2_fixture.hpp"
#include "../src/avm2/abc.hpp"
#include "../src/avm2/constants.hpp"
#include "flashvm/execution_mode.h"
#include "flashvm/jit.h"
#include <cstdio>

namespace
{
using namespace avm2_test;


/* EN: Append the AVM2 wire representation of a one-argument TypeName to names.
 * RU: Добавить байтовое представление TypeName с одним аргументом в names. */
void generic(Bytes &names, unsigned long base, unsigned long argument)
{
    names.push_back(0x1d);
    u30(names, base);
    names.push_back(1);
    u30(names, argument);
}


/* EN: Build a complete ABC with three ordinary names and count extra names.
 * The initializer only traces 42; the generic entries need not be executed.
 * RU: Собрать ABC с тремя обычными именами и count дополнительных имён.
 * Инициализатор выводит 42; параметризованные записи не исполняются. */
Bytes initializer(const Bytes &names, unsigned long count)
{
    const unsigned char header[] = {16, 0, 46, 0, 0, 0, 0, 5};
    Bytes abc(header, header + sizeof(header));
    string(abc, "Vector");
    string(abc, "__AS3__.vec");
    string(abc, "int");
    string(abc, "trace");
    const unsigned char spaces[] = {3, 0x16, 0, 0x16, 2, 0};
    abc.insert(abc.end(), spaces, spaces + sizeof(spaces));
    u30(abc, 4 + count);
    const unsigned char ordinary[] = {7, 2, 1, 7, 1, 3, 7, 1, 4};
    abc.insert(abc.end(), ordinary, ordinary + sizeof(ordinary));
    abc.insert(abc.end(), names.begin(), names.end());
    const unsigned char script[] = {1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1};
    abc.insert(abc.end(), script, script + sizeof(script));
    const unsigned char code[] = {0xd0, 0x30, 0x5d, 3, 0x24, 42, 0x4f, 3, 1, 0x47};
    body(abc, 0, 2, 1, 0, 1, code, sizeof(code));
    return abc;
}


/* EN: Inspect a real SWF with the given container version.
 * RU: Проверить реальный SWF заданной версии контейнера. */
FVM_Result inspect(const Bytes &abc, unsigned char version)
{
    const Bytes swf = movie(abc, 0, false, version);
    FVM_SWFInfo info;
    info.struct_size = sizeof(info);
    return fvm_swf_inspect(&swf[0], swf.size(), &info);
}


/* EN: Decode retained references, not only the raw skipped record length.
 * RU: Проверить сохранённые ссылки, а не только длину пропущенной записи. */
bool retained(const Bytes &abc, const unsigned long *arguments, size_t count)
{
    FVM_ABCLayout layout;
    fvm_avm2::Constants constants;
    size_t limit = 8U * 1024U * 1024U;
    if (fvm_abc_read(&abc[0], abc.size(), layout) != FVM_OK ||
        fvm_avm2::read_constants(&abc[0], abc.size(), layout, limit, constants) != FVM_OK ||
        constants.names.values.size() != count + 4)
    {
        return false;
    }
    for (size_t i = 0; i < count; ++i)
    {
        const fvm_avm2::Name &name = constants.names.values[i + 4];
        if (name.generic_base != 1 || name.generic_argument != arguments[i] ||
            name.builtin_type || name.public_member || name.late_member)
        {
            return false;
        }
    }
    fvm_avm2::Type type = fvm_avm2::AnyType;
    return fvm_avm2::validate_generic_names(constants.names, 0) == FVM_OUT_OF_MEMORY &&
        fvm_avm2::type_at(constants.names, 4, type) == FVM_UNSUPPORTED;
}


/* EN: Execute a valid image in both modes and require native JIT when available.
 * RU: Исполнить правильный образ в обоих режимах, требуя нативного JIT при наличии. */
bool playback(FVM_Runtime *runtime, const Bytes &abc, FVM_ExecutionMode mode)
{
    const Bytes image = movie(abc, 0, false, 10);
    FVM_Context *context = 0;
    Trace trace;
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    const bool ready = fvm_context_create(runtime, &context) == FVM_OK &&
        fvm_execution_set_mode(context, mode, 0) == FVM_OK;
    const FVM_Result result = ready ? first_frame(image, trace, context) : FVM_ERROR;
    const bool ok = result == FVM_OK && trace.lines.size() == 1 && trace.lines[0] == "42" &&
        fvm_execution_get_stats(context, &stats) == FVM_OK && !stats.fallbacks &&
        (mode == FVM_EXECUTION_JIT && fvm_jit_available() ?
            stats.native_entries == 1 && !stats.interpreter_entries :
            stats.interpreter_entries == 1 && !stats.native_entries);
    if (!ok)
    {
        std::fprintf(stderr, "Generic-name playback mode %d status %d\n", mode, result);
    }
    fvm_context_destroy(context);
    return ok;
}


/* EN: Check malformed arity, ranges, cycles and a parameterized base.
 * RU: Проверить ошибочную арность, границы, циклы и параметризованную базу. */
bool rejected()
{
    const unsigned char bad_arity_zero[] = {0x1d, 1, 0};
    const unsigned char bad_arity_two[] = {0x1d, 1, 2, 2, 3};
    const unsigned char bad_base_zero[] = {0x1d, 0, 1, 2};
    const unsigned char bad_base_range[] = {0x1d, 5, 1, 2};
    const unsigned char bad_arg_range[] = {0x1d, 1, 1, 5};
    const unsigned char self[] = {0x1d, 1, 1, 4};
    const unsigned char cycle[] = {0x1d, 1, 1, 5, 0x1d, 1, 1, 4};
    const unsigned char nested_base[] = {0x1d, 5, 1, 2, 0x1d, 1, 1, 2};
    const Bytes names[] = {
        Bytes(bad_arity_zero, bad_arity_zero + sizeof(bad_arity_zero)),
        Bytes(bad_arity_two, bad_arity_two + sizeof(bad_arity_two)),
        Bytes(bad_base_zero, bad_base_zero + sizeof(bad_base_zero)),
        Bytes(bad_base_range, bad_base_range + sizeof(bad_base_range)),
        Bytes(bad_arg_range, bad_arg_range + sizeof(bad_arg_range)),
        Bytes(self, self + sizeof(self)),
        Bytes(cycle, cycle + sizeof(cycle)),
        Bytes(nested_base, nested_base + sizeof(nested_base))
    };
    for (size_t i = 0; i < sizeof(names) / sizeof(*names); ++i)
    {
        const Bytes abc = initializer(names[i], i >= 6 ? 2 : 1);
        const FVM_Result result = inspect(abc, 10);
        if (result != FVM_INVALID_ARGUMENT)
        {
            std::fprintf(stderr, "Malformed TypeName %lu result %d\n", static_cast<unsigned long>(i), result);
            return false;
        }
        if (i < 5)
        {
            FVM_ABCLayout layout;
            layout.methods = 12345U;
            if (fvm_abc_read(&abc[0], abc.size(), layout) != FVM_INVALID_ARGUMENT ||
                layout.methods != 12345U)
            {
                return false;
            }
        }
    }
    return true;
}


/* EN: Exercise a long forward chain and then a cycle at its end, without
 * making the host C++ call stack proportional to the ABC graph depth.
 * RU: Проверить длинную цепочку вперёд и затем цикл в конце без роста стека C++. */
bool deep_chain()
{
    const unsigned long count = 6000;
    Bytes names;
    for (unsigned long i = 4; i < count + 3; ++i)
    {
        generic(names, 1, i + 1);
    }
    Bytes cyclic(names);
    generic(names, 1, 2);
    generic(cyclic, 1, 4);
    return inspect(initializer(names, count), 10) == FVM_OK &&
        inspect(initializer(cyclic, count), 10) == FVM_INVALID_ARGUMENT;
}
}


/* EN: Test syntax, graph structure, the SWF 10 gate and both execution modes.
 * RU: Проверить синтаксис, граф, рубеж SWF 10 и оба режима исполнения. */
int main()
{
    const unsigned long arguments[] = {2, 0, 8, 6, 4};
    Bytes names;
    for (size_t i = 0; i < sizeof(arguments) / sizeof(*arguments); ++i)
    {
        generic(names, 1, arguments[i]);
    }
    const Bytes abc = initializer(names, sizeof(arguments) / sizeof(*arguments));
    if (!retained(abc, arguments, sizeof(arguments) / sizeof(*arguments)) ||
        inspect(abc, 10) != FVM_OK || inspect(abc, 9) != FVM_UNSUPPORTED ||
        !rejected() || !deep_chain())
    {
        std::fprintf(stderr, "Structural TypeName fixture failed\n");
        return 1;
    }
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return 1;
    }
    const bool ok = playback(runtime, abc, FVM_EXECUTION_INTERPRETER) &&
        playback(runtime, abc, FVM_EXECUTION_JIT);
    fvm_runtime_destroy(runtime);
    if (!ok)
    {
        return 1;
    }
    std::printf("PASS 5 retained TypeNames, 8 malformed records, 6000-node chains, SWF 9/10 gate%s\n",
        fvm_jit_available() ? ", native JIT playback" : ", interpreter playback");
    return 0;
}
