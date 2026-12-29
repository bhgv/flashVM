/* Copyright (c) 2026 bhgv
 * [GC:] EN: Exercise portable vector printing from a generated AS3 Sprite.
 * RU: Проверить переносимую векторную печать из созданного в AS3 Sprite.
 */
#include "avm2_fixture.hpp"
#include "flashvm/print_page.h"
#include "flashvm/execution_mode.h"
#include "flashvm/jit.h"
#include "flashvm/gc.h"
#include "../src/avm2/loader_state.hpp"
#include "../src/standard/base_state.hpp"
#include "../src/standard/array_generic.hpp"
#include <cstdio>

namespace
{
using namespace avm2_test;
using namespace fvm_movieclip_storage;
#define CHECK(test) do { if (!(test)) { std::fprintf(stderr, "print line %d: %s\n", __LINE__, #test); return false; } } while (0)


/* EN: Build a versioned movie drawing a blue Sprite, adding a cropped page,
 * clearing the Sprite, adding a blank page and sending both. Stop for cancel.
 * RU: В фильме version нарисовать синий Sprite, снять область, очистить Sprite,
 * добавить пустую страницу и отправить обе. При cancel завершить после start. */
Bytes film(unsigned char version, bool cancel)
{
    const char *names[] = {"PrintJob","Sprite","Rectangle","PrintJobOptions","start","graphics",
        "beginFill","drawRect","endFill","addPage","clear","send","flash.printing","flash.display","flash.geom"};
    const unsigned char prefix[] = {16,0,46,0,0,0,0,16};
    Bytes abc(prefix, prefix + sizeof(prefix));
    for (size_t i = 0; i < sizeof(names) / sizeof(*names); ++i)
    {
        string(abc, names[i]);
    }
    const unsigned char ns[] = {5,0x16,0,0x16,13,0x16,14,0x16,15,0,13};
    abc.insert(abc.end(), ns, ns + sizeof(ns));
    for (unsigned char i = 1; i <= 12; ++i)
    {
        abc.push_back(7);
        abc.push_back(i == 1 || i == 4 ? 2 : i == 2 ? 3 : i == 3 ? 4 : 1);
        abc.push_back(i);
    }
    const unsigned char methods[] = {1,0,0,0,0,0,0,1,0,0,1};
    abc.insert(abc.end(), methods, methods + sizeof(methods));
    const unsigned char start[] = {0xd0,0x30,0x60,1,0x42,0,0xd5,0xd1,0x4f,5,0};
    Bytes code(start, start + sizeof(start));
    const unsigned char pages[] = {
        0x60,2,0x42,0,0xd6,0xd2,0x66,6,0xd7,
        0xd3,0x24,77,0x4f,7,1,
        0xd3,0x24,13,0x24,24,0x24,32,0x24,34,0x4f,8,4,0xd3,0x4f,9,0,
        0xd1,0xd2,0x60,3,0x24,3,0x24,4,0x24,50,0x24,60,0x42,4,
        0x60,4,0x27,0x42,1,0x4f,10,3,
        0xd3,0x4f,11,0,0xd1,0xd2,0x4f,10,1,0xd1,0x4f,12,0
    };
    if (!cancel)
    {
        code.insert(code.end(), pages, pages + sizeof(pages));
    }
    code.push_back(0x47);
    body(abc, 0, 7, 4, 0, 1, &code[0], code.size());
    return movie(abc, 0, false, version);
}


/* EN: Own both snapshots independently of script and VM lifetimes.
 * RU: Владеть двумя снимками независимо от времени жизни скрипта и VM. */
struct Host
{
    FVM_PrintPage *pages[2];    /* Native copies / Нативные копии. */
    FVM_PrintPageInfo info[2];  /* Corresponding geometry / Геометрия. */
    size_t captured;            /* Successful captures / Успешные снимки. */
    unsigned int starts;        /* Printer prompts / Запросы принтера. */
    unsigned int sends;         /* Committed jobs / Переданные задания. */
    bool cancel;                /* Simulated cancellation / Имитация отмены. */
};


/* EN: Return a mock printer's selected settings as the native callback result.
 * RU: Вернуть выбранные настройки тестового принтера через нативный результат. */
FVM_Result printer(FVM_Context *context, FVM_Value *out)
{
    FVM_Object *settings = 0;
    FVM_Result result = fvm_array_create_like(context, 0, 5, &settings, true);
    if (result == FVM_OK)
    {
        const double sizes[] = {841, 595, 800, 560};
        for (size_t i = 0; i < 4 && result == FVM_OK; ++i)
        {
            result = fvm_array_legacy_store_element(context, settings, i, number(sizes[i]));
        }
        FVM_Value orientation;
        fvm_value_string(&orientation, "portrait");
        if (result == FVM_OK)
        {
            result = fvm_array_legacy_store_element(context, settings, 4, orientation);
        }
        *out = object(settings);
    }
    return result;
}


/* [GC:] EN: Handle one operation on context, retaining only native page
 * snapshots in userdata. Report page IDs through out and validate send args.
 * RU: Обработать операцию в context, сохранить только снимки в userdata.
 * Вернуть номера страниц через out и проверить аргументы отправки. */
FVM_Result service(FVM_Context *context, FVM_Player9Operation operation, size_t count,
    const FVM_Value *args, FVM_Value *out, void *userdata)
{
    Host &host = *static_cast<Host *>(userdata);
    if (operation == FVM_PLAYER9_PRINT_START)
    {
        ++host.starts;
        if (host.cancel)
        {
            fvm_value_boolean(out, 0);
            return FVM_OK;
        }
        return printer(context, out);
    }
    if (operation == FVM_PLAYER9_PRINT_PAGE && count == 5 && host.captured < 2)
    {
        const size_t index = host.captured;
        FVM_PrintPageInfo &info = host.info[index];
        info.struct_size = sizeof(info);
        FVM_Value changed[5] = {args[0], args[1], args[2], args[3], number(1)};
        if (fvm_print_page_capture(context, count, changed, &info, &host.pages[index]) != FVM_UNSUPPORTED ||
            fvm_print_page_capture(context, 4, args, &info, &host.pages[index]) != FVM_INVALID_ARGUMENT ||
            host.pages[index] || info.paints)
        {
            return FVM_ERROR;
        }
        const FVM_Result result = fvm_print_page_capture(context, count, args, &info, &host.pages[index]);
        if (result == FVM_OK)
        {
            *out = number(++host.captured);
        }
        return result;
    }
    if (operation == FVM_PLAYER9_PRINT_SEND && count == 2 && host.captured == 2 &&
        fvm_avm2::load_slot(args[1].object, 0).number == 1 && fvm_avm2::load_slot(args[1].object, 1).number == 2)
    {
        ++host.sends;
        return FVM_OK;
    }
    return FVM_ERROR;
}


/* EN: Check the transformed filled path after teardown. Count callbacks using
 * userdata. Reject wrong coordinates, color or a stroke.
 * RU: Проверить заливку после уничтожения VM. Считать вызовы в userdata.
 * Отклонить неверные координаты, цвет или обводку. */
FVM_Result visit(void *userdata, const FVM_Path *path, FVM_RasterColor color, double width, int)
{
    ++*static_cast<size_t *>(userdata);
    FVM_PathBounds bounds;
    return fvm_path_bounds(path, &bounds) == FVM_OK && !width && color.b == 77 && color.a == 255 &&
        bounds.x_min == 10 && bounds.y_min == 20 && bounds.x_max == 42 && bounds.y_max == 54 ?
        FVM_OK : FVM_ERROR;
}


/* EN: Interrupt a replay to check retry. / RU: Прервать вывод для проверки повтора. */
FVM_Result stop(void *, const FVM_Path *, FVM_RasterColor, double, int)
{
    return FVM_UNSUPPORTED;
}


/* [GC:] EN: Drive version with mode in a fresh context and validate cancellation
 * or replay. Host storage outlives context on both normal and error paths.
 * RU: Выполнить version в режиме mode в новом контексте. Проверить отмену
 * или вывод. Данные хоста живут дольше контекста при любом исходе. */
bool run(FVM_Runtime *runtime, unsigned char version, FVM_ExecutionMode mode, bool cancel)
{
    FVM_Context *context = 0;
    Host host = {};
    host.cancel = cancel;
    const Bytes image = film(version, cancel);
    Trace trace;
    CHECK(fvm_context_create(runtime, &context) == FVM_OK);
    CHECK(fvm_execution_set_mode(context, mode, 0) == FVM_OK);
    CHECK(fvm_player9_set_callback(context, service, &host) == FVM_OK);
    const FVM_Result result = first_frame(image, trace, context);
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    CHECK(fvm_execution_get_stats(context, &stats) == FVM_OK);
    CHECK(fvm_gc_collect(context, 0) == FVM_OK);
    fvm_context_destroy(context);
    size_t visits = 0;
    const bool captured = cancel ? !host.captured && !host.sends :
        host.captured == 2 && host.sends == 1 && host.info[0].paper_height == 841 &&
        host.info[0].paper_width == 595 && !host.info[0].landscape && host.info[0].paints == 1 &&
        host.info[0].commands >= 4 && host.info[0].clip_width == 50 && host.info[0].clip_height == 60 &&
        host.info[1].clip_width == 560 && host.info[1].clip_height == 800 && host.info[1].paints == 0 &&
        fvm_print_page_replay(host.pages[0], stop, 0) == FVM_UNSUPPORTED &&
        fvm_print_page_replay(host.pages[0], visit, &visits) == FVM_OK &&
        fvm_print_page_replay(host.pages[1], visit, &visits) == FVM_OK && visits == 1;
    fvm_print_page_destroy(host.pages[0]);
    fvm_print_page_destroy(host.pages[1]);
    if (result != FVM_OK || !captured)
    {
        std::fprintf(stderr, "SWF %u status %d starts %u pages %lu paints %lu sends %u\n", version, result,
            host.starts, (unsigned long)host.captured, (unsigned long)host.info[0].paints, host.sends);
    }
    CHECK(result == FVM_OK && host.starts == 1 && captured);
    CHECK(mode == FVM_EXECUTION_JIT && fvm_jit_available() ?
        stats.native_entries && !stats.fallbacks : stats.interpreter_entries && !stats.native_entries);
    return true;
}
}


/* EN: Verify legacy and modern PrintJob with both execution engines.
 * RU: Проверить старый и новый PrintJob в обоих движках. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return 1;
    }
    bool ok = true;
    for (unsigned char version = 9; version <= 43 && ok; ++version)
    {
        for (unsigned int i = 0; i < 4 && ok; ++i)
        {
            ok = run(runtime, version, i < 2 ? FVM_EXECUTION_INTERPRETER : FVM_EXECUTION_JIT, i % 2 == 0);
        }
    }
    fvm_runtime_destroy(runtime);
    std::printf("PrintJob 140 guest cases %s (JIT %d)\n", ok ? "PASS" : "FAIL", fvm_jit_available());
    return ok ? 0 : 1;
}
