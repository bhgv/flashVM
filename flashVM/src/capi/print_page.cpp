/* Copyright (c) 2026 bhgv
 * [GC:] EN: Freeze one PrintJob page into VM-independent path and style copies.
 * RU: Скопировать пути и стили страницы PrintJob независимо от состояния VM.
 */
#include "flashvm/print_page.h"
#include "../avm2/loader.hpp"
#include "../avm2/loader_state.hpp"
#include "../avm2/slot_records.hpp"
#include "../avm2/core_members.hpp"
#include "../standard/geometry_support.hpp"
#include "../standard/movieclip_constants.h"
#include "../core/numeric_constants.h"
#include <cmath>
#include <new>


/* EN: One owned command sequence and its paint. A zero width denotes a fill.
 * RU: Одна последовательность команд и её стиль. Нулевая ширина означает заливку. */
struct FVM_PrintPaint
{
    FVM_Path *path;        /* Owned by the page / Принадлежит странице. */
    FVM_RasterColor color; /* RGBA components / Компоненты RGBA. */
    double width;          /* Stroke in points / Штрих в пунктах. */
    int even_odd;          /* Fill rule / Правило заливки. */
};


/* EN: Own all native path handles until explicit release or failed capture.
 * RU: Владеть нативными путями до освобождения или ошибки захвата. */
struct FVM_PrintPage
{
    fvm_detail::vector<FVM_PrintPaint> paints; /* Stable paint order / Порядок вывода. */
    FVM_PrintPageInfo info;                    /* Staged geometry and costs / Геометрия и объём. */


    /* EN: Initialize an empty page without VM references.
     * RU: Создать пустую страницу без ссылок на VM. */
    FVM_PrintPage() : info()
    {
        info.struct_size = sizeof(info);
    }


    /* EN: Release every adopted path, including a partially built page.
     * RU: Освободить принятые пути даже для незавершённой страницы. */
    ~FVM_PrintPage()
    {
        for (size_t i = 0; i < paints.size(); ++i)
        {
            fvm_path_destroy(paints[i].path);
        }
    }

  private:
    FVM_PrintPage(const FVM_PrintPage &);
    FVM_PrintPage &operator=(const FVM_PrintPage &);
};

namespace
{
using namespace fvm_avm2;


/* EN: Copy path with its color, width and even-odd rule into the in-progress
 * page in userdata. Enforce both budgets before allocating path storage.
 * RU: Скопировать path с цветом, шириной и правилом заполнения в страницу
 * userdata. Проверить оба ограничения до выделения памяти под путь. */
FVM_Result capture(void *userdata, const FVM_Path *path, FVM_RasterColor color, double width, int even_odd)
{
    FVM_PrintPage &page = *static_cast<FVM_PrintPage *>(userdata);
    const size_t count = fvm_path_count(path);
    if (page.paints.size() >= FVM_PRINT_MAX_PAINTS || count > FVM_PRINT_MAX_COMMANDS - page.info.commands)
    {
        return FVM_UNSUPPORTED;
    }
    const FVM_PrintPaint paint = {0, color, width, even_odd};
    page.paints.push_back(paint);
    FVM_Path *&owned = page.paints.back().path;
    FVM_Result result = fvm_path_create(&owned);
    if (result == FVM_OK)
    {
        result = fvm_path_append(owned, path, 0);
    }
    if (result == FVM_OK)
    {
        page.info.commands += count;
        ++page.info.paints;
    }
    return result;
}


/* EN: Interpret the host settings array in its documented height-first order.
 * Validate finite integral sizes and orientation before touching the drawing.
 * RU: Разобрать массив настроек хоста в порядке высота–ширина. Проверить
 * целые размеры и ориентацию до обхода графики. */
FVM_Result paper(const FVM_Object *settings, FVM_PrintPageInfo &info)
{
    if (settings->resource_kind != FVM_RESOURCE_ARRAY)
    {
        return FVM_INVALID_ARGUMENT;
    }
    unsigned int *fields[] = {&info.paper_height, &info.paper_width, &info.page_height, &info.page_width};
    const size_t count = sizeof(fields) / sizeof(fields[0]);
    for (size_t i = 0; i < count; ++i)
    {
        const FVM_Value value = load_slot(settings, static_cast<unsigned long>(i));
        if (value.type != FVM_VALUE_NUMBER || !(value.number > 0 && value.number <= FVM_INT32_MAX_NUMBER) ||
            std::floor(value.number) != value.number)
        {
            return FVM_INVALID_ARGUMENT;
        }
        *fields[i] = static_cast<unsigned int>(value.number);
    }
    const FVM_Value orientation = load_slot(settings, count);
    info.landscape = core_name(orientation, "landscape");
    if ((!info.landscape && !core_name(orientation, "portrait")) ||
        info.page_width > info.paper_width || info.page_height > info.paper_height)
    {
        return FVM_INVALID_ARGUMENT;
    }
    info.clip_width = info.page_width;
    info.clip_height = info.page_height;
    return FVM_OK;
}


/* [GC:] EN: Validate the rooted addPage arguments on context, compute the
 * translated viewport and let the existing display traversal populate page.
 * RU: Проверить удерживаемые аргументы addPage в context, вычислить смещение
 * области печати и передать заполнение page штатному обходу сцены. */
FVM_Result prepare(FVM_Context *context, const FVM_Value *args, FVM_PrintPage &page)
{
    if (!loader_instance(context, SpriteType, args[1]) || args[4].type != FVM_VALUE_NUMBER)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (args[4].number != 0)
    {
        return FVM_UNSUPPORTED;
    }
    FVM_Result result = paper(args[0].object, page.info);
    if (result != FVM_OK)
    {
        return result;
    }
    if (args[3].type != FVM_VALUE_NULL)
    {
        if (record_value_id(context, args[3]) != NativePrintJobOptions)
        {
            return FVM_INVALID_ARGUMENT;
        }
        FVM_Value field, bitmap;
        fvm_value_string(&field, "printAsBitmap");
        result = read_record(context, args[3], field, bitmap);
        if (result != FVM_OK || bitmap.type != FVM_VALUE_BOOLEAN)
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (bitmap.boolean)
        {
            return FVM_UNSUPPORTED;
        }
    }
    FVM_Affine view = {1, 0, 0, 1, 0, 0};
    if (args[2].type != FVM_VALUE_NULL)
    {
        if (!loader_instance(context, RectangleType, args[2]))
        {
            return FVM_INVALID_ARGUMENT;
        }
        const char *fields[] = {"x", "y", "width", "height"};
        double rect[4];
        result = fvm_geometry_detail::numbers(context, args[2].object, fields, 4, rect);
        if (result != FVM_OK)
        {
            return result;
        }
        for (size_t i = 0; i < 4; ++i)
        {
            if (!(std::fabs(rect[i]) <= FVM_MOVIECLIP_MAX_DRAW_COORDINATE))
            {
                return FVM_INVALID_ARGUMENT;
            }
        }
        if (rect[2] <= 0 || rect[3] <= 0)
        {
            return FVM_INVALID_ARGUMENT;
        }
        view.x0 = -rect[0];
        view.y0 = -rect[1];
        if (rect[2] < page.info.clip_width)
        {
            page.info.clip_width = rect[2];
        }
        if (rect[3] < page.info.clip_height)
        {
            page.info.clip_height = rect[3];
        }
    }
    return fvm_movieclip_capture_paths(context, args[1].object, &view, capture, &page);
}
}


/* [GC:] EN/RU: See flashvm/print_page.h. / См. flashvm/print_page.h. */
extern "C" FVM_Result fvm_print_page_capture(FVM_Context *context, size_t count, const FVM_Value *args,
    FVM_PrintPageInfo *info, FVM_PrintPage **out)
{
    if (!context || !context->player9_callback_active || context->destroying || context->gc_collecting ||
        context->gc_releasing || count != 5 || !args || !info || info->struct_size != sizeof(*info) || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    for (size_t i = 0; i < 4; ++i)
    {
        if (i >= 2 && args[i].type == FVM_VALUE_NULL)
        {
            continue;
        }
        if (args[i].type != FVM_VALUE_OBJECT || !args[i].object || args[i].object->owner != context)
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    FVM_PrintPage *page = 0;
    FVM_Result result = FVM_ERROR;
    try
    {
        page = new FVM_PrintPage;
        result = prepare(context, args, *page);
    }
    catch (const std::bad_alloc &)
    {
        result = FVM_OUT_OF_MEMORY;
    }
    if (result == FVM_OK)
    {
        *info = page->info;
        *out = page;
    }
    else
    {
        delete page;
    }
    return result;
}


/* EN/RU: See flashvm/print_page.h. / См. flashvm/print_page.h. */
extern "C" FVM_Result fvm_print_page_replay(const FVM_PrintPage *page, FVM_MoviePathSink sink, void *userdata)
{
    if (!page || !sink)
    {
        return FVM_INVALID_ARGUMENT;
    }
    for (size_t i = 0; i < page->paints.size(); ++i)
    {
        const FVM_PrintPaint &paint = page->paints[i];
        const FVM_Result result = sink(userdata, paint.path, paint.color, paint.width, paint.even_odd);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return FVM_OK;
}


/* EN/RU: See flashvm/print_page.h. / См. flashvm/print_page.h. */
extern "C" void fvm_print_page_destroy(FVM_PrintPage *page)
{
    delete page;
}
