/* Copyright (c) 2026 bhgv
 * EN: Exercise the primitive FRE frame independently of the lease dispatcher.
 * A small owner budget makes each logical charge visible at its boundary.
 * RU: Проверить кадр примитивов FRE независимо от диспетчера lease.
 * Малый бюджет владельца позволяет проверить границы каждой затраты.
 */
#include "../src/capi/fre_values_private.hpp"
#include "flashvm/fre.h"
#include <cstdio>
#include <cstring>
#include <new>

namespace
{
const char sample[] = "abc"; /* Four charged bytes including NUL / Четыре байта с нулём. */
const size_t budget = sizeof(FREObject) + sizeof(FVM_Value) + sizeof(sample); /* One string argument / Одна строка. */
const unsigned int max_args = budget / sizeof(FREObject); /* All-null arguments / Только null. */


bool stored = false; /* Exact copy accepted / Копия помещается. */
bool read_back = false; /* Finalizer saw original / Финализатор прочёл исходное. */


/* EN: Spend exactly the frame budget on a string and its persistent copy.
 * A second save must fail without resetting the slot. Return an empty table.
 * RU: Исчерпать бюджет кадра строкой и её сохранением. Повторная запись
 * не должна стереть слот. Вернуть пустую таблицу через count и table. */
void setup_slot(void *, const uint8_t *, FREContext ctx, uint32_t *count, const FRENamedFunction **table)
{
    FREObject value = 0;
    const uint8_t *bytes = reinterpret_cast<const uint8_t *>(sample);
    *count = 0;
    *table = 0;
    stored = FRENewObjectFromUTF8(sizeof(sample), bytes, &value) == FRE_OK &&
        FRESetContextActionScriptData(ctx, value) == FRE_OK &&
        FRESetContextActionScriptData(ctx, value) == FRE_INSUFFICIENT_MEMORY;
}


/* EN: Confirm a fresh budget in the finalizer and preserve the output on
 * a failed second read from ctx. The first token stays usable.
 * RU: Проверить новый бюджет в финализаторе и сохранность результата при
 * отказе второго чтения из ctx. Первый токен остаётся пригодным. */
void finish_slot(FREContext ctx)
{
    FREObject value = 0;
    const uint8_t *bytes = 0;
    uint32_t length = 0;
    read_back = FREGetContextActionScriptData(ctx, &value) == FRE_OK &&
        FREGetContextActionScriptData(ctx, &value) == FRE_INSUFFICIENT_MEMORY &&
        FREGetObjectAsUTF8(value, &length, &bytes) == FRE_OK &&
        length == sizeof(sample) && !std::memcmp(bytes, sample, length);
}


/* EN: Install context callbacks without extension data.
 * RU: Задать обработчики init и finish без данных расширения. */
void slot_extension(void **data, FREContextInitializer *init, FREContextFinalizer *finish)
{
    *data = 0;
    *init = setup_slot;
    *finish = finish_slot;
}


/* EN: On a fresh runtime, allow only one token and two copies of sample.
 * RU: В отдельной VM разрешить лишь один токен и две копии sample. */
bool slot_budget(FVM_Config config)
{
    FVM_Runtime *runtime = 0;
    FVM_Context *owner = 0;
    FVM_FREExtension *extension = 0;
    FVM_FREContext *instance = 0;
    config.memory_limit_bytes = sizeof(FVM_Value) + 2 * sizeof(sample);
    if (fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return false;
    }
    bool ok = fvm_context_create(runtime, &owner) == FVM_OK &&
        fvm_fre_extension_open(owner, slot_extension, 0, &extension) == FVM_OK &&
        fvm_fre_context_create(extension, 0, &instance) == FVM_OK;
    if (instance)
    {
        ok = fvm_fre_context_dispose(instance) == FVM_OK && ok;
    }
    if (extension)
    {
        ok = fvm_fre_extension_close(extension) == FVM_OK && ok;
    }
    if (owner)
    {
        fvm_context_destroy(owner);
    }
    fvm_runtime_destroy(runtime);
    return ok && stored && read_back;
}


/* EN: Keep the owner available for a reentry probe, and count actual entries.
 * RU: Хранить владельца для проверки повторного входа и считать входы. */
struct Probe
{
    FVM_Context *owner; /* Borrowed owner / Заимствованный владелец. */
    unsigned calls;     /* Probe entries / Входы в пробу. */
    bool valid;         /* Checks inside callbacks / Проверки в обработчиках. */
    bool allocation;    /* Choose exception kind / Выбор исключения. */
};


/* EN: Count calls through data and return the first of argc handles in argv.
 * The context is unused. This distinguishes admission from preflight failure.
 * RU: Считать вызовы через data и вернуть первый из argc токенов argv.
 * Контекст не нужен. Счётчик отличает вход от ошибки предварительной проверки. */
FREObject echo(FREContext, void *data, uint32_t argc, FREObject argv[])
{
    Probe *probe = static_cast<Probe *>(data);
    ++probe->calls;
    return argc ? argv[0] : 0;
}


/* EN: Spend the remaining bytes on one string after a single null argument.
 * With ctx, probe reentry and verify the outer token remains usable. data
 * tracks unexpected echo calls. Return the string despite rejected operations.
 * RU: Потратить остаток после одного null на одну строку. С ctx проверить
 * запрет повторного входа и доступность исходного токена. data считает
 * лишние вызовы echo. Вернуть строку после отклонённых операций. */
FREObject exact(FREContext ctx, void *data, uint32_t argc, FREObject argv[])
{
    Probe *probe = static_cast<Probe *>(data);
    const uint8_t *text = reinterpret_cast<const uint8_t *>(sample);
    const uint8_t longer[] = "abcd";
    FREObject result = 0;
    FVM_Value inner;
    fvm_value_number(&inner, 71);
    if (argc != 1 || argv[0] ||
        FRENewObjectFromUTF8(sizeof(longer), longer, &result) != FRE_INSUFFICIENT_MEMORY ||
        result || FRENewObjectFromUTF8(sizeof(sample), text, &result) != FRE_OK)
    {
        probe->valid = false;
        return 0;
    }
    FREObject preserved = result;
    FREObjectType type;
    if (FRENewObjectFromDouble(2, &result) != FRE_INSUFFICIENT_MEMORY || result != preserved ||
        FRENewObjectFromBool(1, &result) != FRE_INSUFFICIENT_MEMORY || result != preserved ||
        fvm_fre_invoke(probe->owner, ctx, echo, data, 0, 0, &inner) != FVM_INVALID_ARGUMENT ||
        inner.type != FVM_VALUE_NUMBER || inner.number != 71 ||
        FREGetObjectType(preserved, &type) != FRE_OK || type != FRE_TYPE_STRING)
    {
        probe->valid = false;
    }
    return result;
}


/* EN: Allocate a temporary string before throwing the exception selected by
 * data. The owner must discard the frame on both paths. No arguments needed.
 * RU: Создать временную строку перед исключением вида, заданного в data.
 * Владелец должен очистить кадр в обоих случаях. Аргументы не нужны. */
FREObject throwing(FREContext, void *data, uint32_t, FREObject[])
{
    Probe *probe = static_cast<Probe *>(data);
    FREObject object = 0;
    if (FRENewObjectFromUTF8(sizeof(sample), reinterpret_cast<const uint8_t *>(sample),
        &object) != FRE_OK)
    {
        probe->valid = false;
        return 0;
    }
    if (probe->allocation)
    {
        throw std::bad_alloc();
    }
    throw 1;
}


/* EN: Admit exactly max_args nulls and one exact-budget string on owner
 * with token ctx. Oversize inputs must preserve output and skip the callback.
 * RU: Допустить ровно max_args null и строку на границе бюджета у owner с
 * токеном ctx. Превышение сохраняет выход и не вызывает обработчик. */
bool inputs(FVM_Context *owner, FREContext ctx)
{
    Probe probe = {owner, 0, true, false};
    FVM_Value args[max_args + 1];
    FVM_Value out;
    for (unsigned i = 0; i <= max_args; ++i)
    {
        fvm_value_undefined(args + i);
        args[i].type = FVM_VALUE_NULL;
    }
    if (fvm_fre_invoke(owner, ctx, echo, &probe, max_args, args, &out) != FVM_OK ||
        probe.calls != 1 || out.type != FVM_VALUE_NULL)
    {
        return false;
    }
    fvm_value_number(&out, 73);
    if (fvm_fre_invoke(owner, ctx, echo, &probe, max_args + 1, args, &out) != FVM_OUT_OF_MEMORY ||
        probe.calls != 1 || out.type != FVM_VALUE_NUMBER || out.number != 73 ||
        fvm_value_string_bytes(args, "abcd", 4) != FVM_OK ||
        fvm_fre_invoke(owner, ctx, echo, &probe, 1, args, &out) != FVM_OUT_OF_MEMORY ||
        probe.calls != 1 || out.type != FVM_VALUE_NUMBER || out.number != 73)
    {
        return false;
    }
    return fvm_value_string_bytes(args, sample, sizeof(sample) - 1) == FVM_OK &&
        fvm_fre_invoke(owner, ctx, echo, &probe, 1, args, &out) == FVM_OK &&
        probe.calls == 2 && out.type == FVM_VALUE_STRING &&
        fvm_value_string_size(&out) == sizeof(sample) - 1 &&
        !std::memcmp(out.string, sample, sizeof(sample) - 1);
}


/* EN: Invoke both exception paths with owner and ctx. Expect unchanged output,
 * no active frame after unwinding and fresh capacity on the next entry.
 * RU: Проверить оба исключения на owner и ctx. После выхода результат прежний,
 * кадр снят, следующий вызов снова получает полный бюджет. */
bool recovery(FVM_Context *owner, FREContext ctx)
{
    Probe probe = {owner, 0, true, false};
    FVM_Value arg;
    fvm_value_undefined(&arg);
    arg.type = FVM_VALUE_NULL;
    for (unsigned i = 0; i < 2; ++i)
    {
        probe.allocation = i != 0;
        const FVM_Result expected = probe.allocation ? FVM_OUT_OF_MEMORY : FVM_ERROR;
        FVM_Value out;
        fvm_value_number(&out, 75);
        FREObjectType type;
        if (fvm_fre_invoke(owner, ctx, throwing, &probe, 0, 0, &out) != expected ||
            !probe.valid || out.type != FVM_VALUE_NUMBER || out.number != 75 ||
            FREGetObjectType(0, &type) != FRE_WRONG_THREAD ||
            fvm_fre_invoke(owner, ctx, exact, &probe, 1, &arg, &out) != FVM_OK ||
            !probe.valid || probe.calls || out.type != FVM_VALUE_STRING ||
            fvm_value_string_size(&out) != sizeof(sample) - 1 ||
            std::memcmp(out.string, sample, sizeof(sample) - 1))
        {
            return false;
        }
    }
    return true;
}
}


/* EN: Give the frame a fixed test budget on a fresh VM. Release VM resources
 * on each path and report which group failed with a nonzero exit.
 * RU: Установить бюджет кадра в новой VM. На любом пути освободить ресурсы
 * VM и при ошибке сообщить группу с ненулевым кодом выхода. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *owner = 0;
    if (fvm_config_init(&config) != FVM_OK)
    {
        std::fputs("FRE test configuration failed\n", stderr);
        return 1;
    }
    config.memory_limit_bytes = static_cast<unsigned long>(budget);
    if (fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        std::fputs("FRE test runtime failed\n", stderr);
        return 1;
    }
    const FREContext ctx = reinterpret_cast<FREContext>(fvm_fre_next_token());
    const bool ready = ctx && fvm_context_create(runtime, &owner) == FVM_OK;
    const bool admitted = ready && inputs(owner, ctx);
    const bool recovered = ready && recovery(owner, ctx);
    if (owner)
    {
        fvm_context_destroy(owner);
    }
    fvm_runtime_destroy(runtime);
    if (!slot_budget(config))
    {
        std::fputs("FRE script slot budget failed\n", stderr);
        return 1;
    }
    if (!ready || !admitted || !recovered)
    {
        std::fprintf(stderr, "FRE budget setup=%d inputs=%d recovery=%d\n",
            ready, admitted, recovered);
        return 1;
    }
    return 0;
}
